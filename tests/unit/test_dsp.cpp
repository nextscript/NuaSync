#include "graph/bus_mixer.h"
#include <gtest/gtest.h>
#include <numbers>
#include <thread>
using namespace ns;

static std::vector<float> sine(double f, double amp, size_t n, size_t start = 0) {
    std::vector<float> v(n * 2);
    for (size_t i = 0; i < n; ++i) { v[2 * i] = float(amp * std::sin(2 * std::numbers::pi * f * double(start + i) / kRate)); v[2 * i + 1] = v[2 * i] * 0.5f; }
    return v;
}
// Amplitude of one frequency (Goertzel-like correlation), channel c
static double amp(const std::vector<float>& v, double f, size_t from, int c = 0) {
    double re = 0, im = 0; const size_t n = v.size() / 2;
    for (size_t i = from; i < n; ++i) { const double w = 2 * std::numbers::pi * f * double(i) / kRate; re += v[2 * i + c] * std::cos(w); im += v[2 * i + c] * std::sin(w); }
    return 2 * std::sqrt(re * re + im * im) / double(n - from);
}

TEST(SpscRing, WrapPartialAndOverflow) {
    SpscRing r(8); ASSERT_EQ(r.capacity(), 8u);
    float in[2 * 6]; for (int i = 0; i < 12; ++i) in[i] = float(i);
    float out[2 * 8];
    EXPECT_EQ(r.write(in, 6), 6u); EXPECT_EQ(r.read(out, 5), 5u);
    EXPECT_EQ(r.write(in, 6), 6u); EXPECT_EQ(r.read(out, 8), 7u);
    EXPECT_EQ(out[0], 10.0f); EXPECT_EQ(out[2], 0.0f); EXPECT_EQ(out[13], 11.0f);
    EXPECT_EQ(r.write(in, 6), 6u); EXPECT_EQ(r.write(in, 6), 2u); EXPECT_EQ(r.overflowFrames(), 4u);
}
TEST(SpscRing, ThreadedOrder) {
    SpscRing r(256); constexpr size_t N = 400000;
    std::thread t([&] { float f[2]; for (size_t i = 0; i < N;) { f[0] = f[1] = float(i & 0xFFFFF); if (r.readable() < r.capacity()) { r.write(f, 1); ++i; } else std::this_thread::yield(); } });
    float f[2]; size_t bad = 0;
    for (size_t i = 0; i < N;) { if (r.read(f, 1)) { bad += f[0] != float(i & 0xFFFFF); ++i; } else std::this_thread::yield(); }
    t.join(); EXPECT_EQ(bad, 0u);
}
TEST(Resampler, KeepsFrequencyGainAndChannels) {
    // 44.1 kHz material (ratio 0.91875) becomes 48 kHz with the same frequency.
    Resampler rs(44100.0 / 48000); SpscRing ring(1 << 17);
    std::vector<float> in(2 * 50000);
    for (size_t i = 0; i < 50000; ++i) { in[2 * i] = float(0.5 * std::sin(2 * std::numbers::pi * 440 * double(i) / 44100)); in[2 * i + 1] = in[2 * i] * 0.5f; }
    ring.write(in.data(), 50000);
    std::vector<float> out(2 * 48000);
    for (size_t i = 0; i < 48000; i += 480) ASSERT_EQ(rs.pull(ring, &out[2 * i], 480, 44100.0 / 48000), 480u);
    EXPECT_NEAR(amp(out, 440, 4800, 0), 0.5, 0.002); EXPECT_NEAR(amp(out, 440, 4800, 1), 0.25, 0.001);
    EXPECT_LT(amp(out, 660, 4800), 0.001);
}
TEST(Resampler, HighFrequencyDownsampleDoesNotAlias) {
    Resampler rs(2.0); SpscRing ring(1 << 17);
    std::vector<float> in(2 * 96000);
    for (size_t i = 0; i < 96000; ++i) in[2 * i] = in[2 * i + 1] = float(0.5 * std::sin(2 * std::numbers::pi * 35000 * double(i) / 96000));
    ring.write(in.data(), 96000);
    std::vector<float> out(2 * 40000); for (size_t i = 0; i < 40000; i += 400) ASSERT_EQ(rs.pull(ring, &out[2 * i], 400, 2.0), 400u);
    double e = 0; for (size_t i = 1000; i < 40000; ++i) e = std::max(e, double(std::fabs(out[2 * i])));
    EXPECT_LT(e, 0.005);
}
TEST(MixInput, CompensatesClockDrift) {
    // Producer runs 300 ppm fast for five simulated minutes: no underrun, no dropped frame, stable latency.
    MixInput in; double due = 0; size_t written = 0; std::vector<float> out(960);
    double worst = 0;
    for (int b = 0; b < 30000; ++b) {
        due += 480 * 1.0003; const size_t n = size_t(due) - written;
        const auto s = sine(440, 0.5, n, written); in.ring.write(s.data(), n); written += n;
        in.pull(out.data(), 480);
        if (b > 6000) worst = std::max(worst, std::fabs(double(in.ring.readable()) - 336));
    }
    EXPECT_EQ(in.underruns(), 0u); EXPECT_EQ(in.skippedFrames(), 0u);
    EXPECT_NEAR(in.ratio(), 1.0003, 0.00005); EXPECT_LT(worst, 120);         // held at the 7 ms reserve
}
TEST(MixInput, RemovesStartupSurplusWithoutClick) {
    // Both sides in 10 ms steps: the surplus packet disappears within a second and without a jump in the signal.
    MixInput in; std::vector<float> out(960); float last = 0, step = 0;
    for (int b = 0; b < 400; ++b) {
        const auto s = sine(440, 0.5, 480, size_t(b) * 480); in.ring.write(s.data(), 480); in.pull(out.data(), 480);
        for (int i = 0; i < 480; ++i) { step = std::max(step, std::fabs(out[2 * i] - last)); last = out[2 * i]; }
    }
    EXPECT_EQ(in.underruns(), 0u); EXPECT_LT(in.ring.readable(), 480u); EXPECT_LT(step, 0.035f);     // the sine itself: 0.029
}
TEST(MixInput, LearnsMoreReserveForIrregularSource) {
    // A source that is 15 ms late every second: a few dropouts at first, none after learning.
    MixInput in; std::vector<float> out(480); size_t written = 0; unsigned before = 0;
    for (int b = 0; b < 24000; ++b) {                      // 5 ms steps, 2 minutes
        const size_t due = size_t(b + 1) * 240, late = b % 200 > 190 && b % 200 < 194 ? 720 : 0, want = due > late ? (due - late) / 480 * 480 : 0;
        if (want > written) { const auto s = sine(440, 0.5, want - written, written); in.ring.write(s.data(), want - written); written = want; }
        in.pull(out.data(), 240); if (b == 12000) before = in.underruns();
    }
    EXPECT_LE(before, 10u); EXPECT_EQ(in.underruns(), before);
}
TEST(MixInput, UnderrunGivesSilenceAndRecovers) {
    MixInput in; std::vector<float> out(960); const auto s = sine(440, 0.5, 4800);
    in.ring.write(s.data(), 1440); in.pull(out.data(), 480);
    for (int i = 0; i < 5; ++i) in.pull(out.data(), 480);
    EXPECT_EQ(in.underruns(), 1u); for (float f : out) EXPECT_EQ(f, 0.0f);
    in.ring.write(s.data(), 1440); in.pull(out.data(), 480); in.ring.write(s.data(), 480); in.pull(out.data(), 480);
    EXPECT_GT(std::fabs(out[100]) + std::fabs(out[160]), 0.0f);
}
static std::vector<float> runBus(BusMixer& bus, std::vector<std::pair<std::shared_ptr<MixInput>, double>> srcs, int blocks, double a) {
    std::vector<float> all;
    for (int b = 0; b < blocks; ++b) {
        for (auto& [in, f] : srcs) { const auto s = sine(f, a, 480, size_t(b) * 480); in->ring.write(s.data(), 480); }
        float o[960]; bus.process(o, 480); all.insert(all.end(), o, o + 960);
    }
    return all;
}
TEST(BusMixer, OnlyAssignedSourcesAreAudible) {          // R01, R02, M01 on mixer level
    auto a = std::make_shared<MixInput>(), b = std::make_shared<MixInput>(), c = std::make_shared<MixInput>();
    BusMixer k1, k2; k1.inputs.publish({a, b}); k2.inputs.publish({c});
    const auto o1 = runBus(k1, {{a, 440}, {b, 660}}, 1200, 0.2), o2 = runBus(k2, {{c, 880}}, 1200, 0.2);
    EXPECT_NEAR(amp(o1, 440, 571200), 0.2, 0.002); EXPECT_NEAR(amp(o1, 660, 571200), 0.2, 0.002); EXPECT_LT(amp(o1, 880, 571200), 0.0005);
    EXPECT_NEAR(amp(o2, 880, 571200), 0.2, 0.002); EXPECT_LT(amp(o2, 440, 571200), 0.0005);
}
TEST(BusMixer, MuteAndGainAffectOnlyTheirOwnStage) {     // M02, M03
    auto a = std::make_shared<MixInput>(), b = std::make_shared<MixInput>(); BusMixer bus; bus.inputs.publish({a, b});
    a->gain.setTarget(0); b->gain.setTarget(0.5f);
    const auto o = runBus(bus, {{a, 440}, {b, 660}}, 1200, 0.2);
    EXPECT_LT(amp(o, 440, 571200), 1e-4); EXPECT_NEAR(amp(o, 660, 571200), 0.1, 0.001);
}
TEST(BusMixer, ClippingProtectionAndNaN) {               // A04
    std::vector<std::pair<std::shared_ptr<MixInput>, double>> src; RcuList<MixInput>::Vec v;
    for (int i = 0; i < 8; ++i) { v.push_back(std::make_shared<MixInput>()); src.push_back({v.back(), 300.0 + 70 * i}); }
    BusMixer bus; bus.inputs.publish(v);
    for (float f : runBus(bus, src, 200, 0.9)) { ASSERT_TRUE(std::isfinite(f)); ASSERT_LE(std::fabs(f), 0.99f); }
    Limiter l; float x[4] = {NAN, INFINITY, 0.25f, -0.25f}; l.apply(x, 2);
    EXPECT_EQ(x[0], 0.0f); EXPECT_EQ(x[1], 0.0f); EXPECT_EQ(x[2], 0.25f);
}
TEST(GainRamp, NoStepLargerThanRamp) {
    GainRamp g; std::vector<float> x(2 * 960, 1.0f); g.setTarget(0); g.apply(x.data(), 960);
    float last = 1.0f; for (size_t i = 0; i < 960; ++i) { EXPECT_LE(last - x[2 * i], 0.0022f); last = x[2 * i]; } EXPECT_EQ(last, 0.0f);
}
TEST(RcuList, PublishWhileReading) {
    RcuList<int> l; std::atomic<bool> stop{false}; std::atomic<long> bad{0};
    std::thread t([&] { while (!stop) { RcuList<int>::Guard g(l); for (auto& p : *g) if (*p < 0) ++bad; } });
    for (int i = 0; i < 300; ++i) l.publish({std::make_shared<int>(i), std::make_shared<int>(i + 1)});
    stop = true; t.join(); EXPECT_EQ(bad, 0);
}

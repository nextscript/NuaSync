// Tests exactly the FIFO and clock code that is compiled into the kernel driver.
#include "cable_ring.h"
#include <gtest/gtest.h>
#include <cstdint>
#include <random>
#include <vector>
using namespace nuasync;

struct Ring { std::vector<uint8_t> mem; CableRing r; Ring(u32 cap, u32 target) : mem(cap * 8 + 16, 0xEE) { EXPECT_TRUE(r.Init(mem.data(), cap, 8, target)); }
    bool guard() const { for (size_t i = mem.size() - 16; i < mem.size(); ++i) if (mem[i] != 0xEE) return false; return true; } };
static std::vector<uint64_t> seq(uint64_t s, size_t n) { std::vector<uint64_t> v(n); for (size_t i = 0; i < n; ++i) v[i] = s + i; return v; }
#define U8(v) reinterpret_cast<uint8_t*>((v).data())

TEST(CableRing, RejectsInvalidGeometry) {
    CableRing r; uint8_t b[64];
    EXPECT_FALSE(r.Init(nullptr, 4, 8, 1)); EXPECT_FALSE(r.Init(b, 0, 8, 1)); EXPECT_FALSE(r.Init(b, 4, 8, 4)); EXPECT_FALSE(r.Init(b, 0x40000000, 8, 1));
}
TEST(CableRing, BitExactAcrossManyWraps) {
    Ring k(1000, 100); k.r.SetRendering(true); k.r.SetCapturing(true);
    std::mt19937 rng(1); uint64_t w = 1, expect = 0; size_t bad = 0;
    for (int i = 0; i < 20000; ++i) {
        const u32 n = 1 + rng() % 90; auto in = seq(w, n); w += n; k.r.Write(U8(in), n);
        std::vector<uint64_t> out(n); k.r.Read(U8(out), n);
        for (uint64_t x : out) { if (!x) continue; if (expect && x != expect) ++bad; expect = x + 1; }
    }
    EXPECT_EQ(bad, 0u); EXPECT_EQ(k.r.Stats().OverflowFrames, 0u); EXPECT_TRUE(k.guard());
}
TEST(CableRing, OverflowDropsOldestAndStaysInBounds) {
    Ring k(256, 32); k.r.SetRendering(true); k.r.SetCapturing(true);
    auto in = seq(1, 5000); k.r.Write(U8(in), 200); k.r.Write(U8(in) + 200 * 8, 100); EXPECT_GT(k.r.Stats().OverflowFrames, 0u);
    std::vector<uint64_t> out(300); k.r.Read(U8(out), 100); EXPECT_EQ(out[99], 300u);           // newest data survives
    k.r.Write(U8(in), 5000); k.r.Read(U8(out), 256); EXPECT_EQ(out[255], 5000u); EXPECT_TRUE(k.guard());
}
TEST(CableRing, UnderrunIsSilenceAndCounted) {
    Ring k(256, 32); k.r.SetRendering(true); k.r.SetCapturing(true); auto in = seq(1, 64); std::vector<uint64_t> out(100, 7);
    k.r.Write(U8(in), 16); k.r.Read(U8(out), 8); EXPECT_EQ(out[0], 0u);                          // still priming
    k.r.Write(U8(in), 48); k.r.Read(U8(out), 100); EXPECT_EQ(out[63], 48u); EXPECT_EQ(out[64], 0u); EXPECT_EQ(k.r.Stats().UnderrunFrames, 36u);
}
TEST(CableRing, NothingStoredWithoutCaptureAndNoStaleAudio) {
    Ring k(256, 32); k.r.SetRendering(true); auto in = seq(1, 200); k.r.Write(U8(in), 200); EXPECT_EQ(k.r.Fill(), 0u);
    k.r.SetCapturing(true); k.r.Write(U8(in), 100); k.r.SetCapturing(false); k.r.SetCapturing(true); EXPECT_EQ(k.r.Fill(), 0u);
}
TEST(CableRing, ProtectedContentBecomesSilence) {
    Ring k(256, 32); k.r.SetRendering(true); k.r.SetCapturing(true); auto in = seq(1, 100); std::vector<uint64_t> out(100, 7);
    k.r.SetProtected(true); k.r.Write(U8(in), 100); k.r.Read(U8(out), 100); for (auto x : out) EXPECT_EQ(x, 0u);
}
TEST(CableRing, TwoCablesNeverMix) {
    Ring a(256, 32), b(256, 32); a.r.SetRendering(true); a.r.SetCapturing(true); b.r.SetCapturing(true);
    auto in = seq(1, 100); std::vector<uint64_t> out(100, 7); a.r.Write(U8(in), 100); b.r.Read(U8(out), 100); for (auto x : out) EXPECT_EQ(x, 0u);
}
TEST(CableRing, JitteredTimersWithSharedClock) {
    // 1 ms timers that fire up to 4 ms late, as in a loaded system: no underrun over 60 s.
    Ring k(16384, 480); k.r.SetRendering(true); k.r.SetCapturing(true); std::mt19937 rng(3);
    const u64 f = 10000000; u64 wd = 0, rd = 0, tw = 0, tr = 0; std::vector<uint8_t> buf(16384 * 8, 1);
    for (u64 ms = 1; ms < 60000; ++ms) {
        if (ms >= tw) { u64 t = TicksToFrames(ms * 10000, f, 48000); k.r.Write(buf.data(), u32(t - wd)); wd = t; tw = ms + 1 + rng() % 5; }
        if (ms >= tr) { u64 t = TicksToFrames(ms * 10000, f, 48000); std::vector<uint8_t> o((t - rd) * 8); k.r.Read(o.data(), u32(t - rd)); rd = t; tr = ms + 1 + rng() % 5; }
    }
    EXPECT_EQ(k.r.Stats().UnderrunFrames, 0u); EXPECT_EQ(k.r.Stats().OverflowFrames, 0u);
}
TEST(CableClock, ExactAndOverflowSafe) {
    EXPECT_EQ(TicksToFrames(10000000, 10000000, 48000), 48000u); EXPECT_EQ(TicksToFrames(0, 0, 48000), 0u);
    const u64 year = 365ull * 86400; for (u64 f : {10000000ull, 3579545ull, 3000000000ull}) EXPECT_EQ(TicksToFrames(year * f + f / 2, f, 48000), year * 48000 + (f % 2 ? 23999 : 24000));
    for (u64 n : {1ull, 479ull, 480ull, 48001ull, 123456789ull}) EXPECT_EQ(TicksToFrames(FramesToTicks(n, 10000000, 48000), 10000000, 48000), n);
}

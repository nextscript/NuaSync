#pragma once
#include "dsp/processors.h"
#include "dsp/resampler.h"
#include "rcu_list.h"

namespace ns {

// One connection source -> bus: SPSC ring plus drift compensation between two device clocks.
class MixInput {
public:
    MixInput() : ring(16384) {}

    SpscRing ring;        // written by the capture thread
    GainRamp gain;
    Meter meter;

    // Realtime: writes exactly `frames` frames.
    void pull(float* out, size_t frames) {
        size_t fill = ring.readable(), cut = 0;
        if (!primed_) {
            const size_t level = reserve_ + kPacket + frames;        // one packet extra until the real rhythm is known
            if (fill < level) { std::memset(out, 0, frames * 2 * sizeof(float)); return; }
            ring.skip(fill - level); fill = level;
            rs_.reset(); primed_ = true; integral_ = 0; current_ = 1.0; fade_ = 0.0f; settle_ = 4; resetWindow();
        } else if (fill > reserve_ + kPacket + frames + kMaxExcess) {           // consumer was stalled
            const size_t drop = fill - reserve_ - kPacket - frames;
            ring.skip(drop); fill -= drop; skipped_.fetch_add(drop, std::memory_order_relaxed); fade_ = 0.0f; settle_ = 4; resetWindow();
        }
        // The lowest fill level within half a second is the real reserve, whatever packet sizes both sides use.
        // It is held at reserve_: any more would only be delay, any less risks dropouts.
        low_ = std::min(low_, fill > frames ? fill - frames : 0); window_ += frames;
        if (window_ >= kWindow) {
            if (settle_ > 0 && low_ > reserve_ + 96) {               // shortly after the start: remove the surplus at once
                cut = low_ - reserve_ - 48;                         // done below, between a fade-out and a fade-in
            } else {
                const double err = (double(low_) - double(reserve_)) / kRate, dt = double(window_) / kRate;
                integral_ = std::clamp(integral_ + err * dt * 0.0025, -0.003, 0.003);
                current_ = 1.0 + std::clamp(err * 0.1 + integral_, -0.005, 0.005);
            }
            if (settle_ > 0) --settle_;
            resetWindow();
        }
        ratio_.store(current_, std::memory_order_relaxed);
        reserveInfo_.store(reserve_, std::memory_order_relaxed);

        const size_t n = rs_.pull(ring, out, frames, current_);
        if (n < frames) {
            std::memset(out + n * 2, 0, (frames - n) * 2 * sizeof(float));
            reserve_ = std::min(reserve_ + 96, kMaxReserve);         // learn: this source needs more
            primed_ = false; underruns_.fetch_add(1, std::memory_order_relaxed);
        }
        if (fade_ < 1.0f)
            for (size_t i = 0; i < n && fade_ < 1.0f; ++i) { out[2 * i] *= fade_; out[2 * i + 1] *= fade_; fade_ += 1.0f / 240.0f; }
        if (cut && primed_) {
            const size_t k = std::min<size_t>(n, 240);
            for (size_t i = 0; i < k; ++i) { const float g = float(k - 1 - i) / float(k); out[2 * (n - k + i)] *= g; out[2 * (n - k + i) + 1] *= g; }
            ring.skip(std::min(cut, ring.readable())); fade_ = 0.0f;
        }
        gain.apply(out, frames);
        meter.feed(out, frames);
    }
    unsigned underruns() const { return underruns_.load(std::memory_order_relaxed); }
    size_t skippedFrames() const { return skipped_.load(std::memory_order_relaxed); }
    size_t reserve() const { return reserveInfo_.load(std::memory_order_relaxed); }
    double ratio() const { return ratio_.load(std::memory_order_relaxed); }

private:
    static constexpr size_t kPacket = 480;         // WASAPI delivers 10 ms packets
    static constexpr size_t kWindow = 24000;       // 0.5 s
    static constexpr size_t kMaxReserve = 1200;    // 25 ms
    void resetWindow() { low_ = SIZE_MAX; window_ = 0; }
    static constexpr size_t kMaxExcess = 2880;    // 60 ms
    size_t reserve_ = 336, low_ = SIZE_MAX, window_ = 0;      // frames; 7 ms to start with
    int settle_ = 0;
    double current_ = 1.0;
    Resampler rs_;
    bool primed_ = false;
    double integral_ = 0;
    float fade_ = 0.0f;
    std::atomic<size_t> reserveInfo_{0};
    std::atomic<unsigned> underruns_{0};
    std::atomic<size_t> skipped_{0};
    std::atomic<double> ratio_{1.0};
};

// Sums all inputs, applies bus gain and clipping protection.
class BusMixer {
public:
    RcuList<MixInput> inputs;
    GainRamp gain;
    Meter meter;

    void process(float* out, size_t frames) {
        while (frames) {
            const size_t n = std::min<size_t>(frames, Resampler::kMaxBlock);
            std::memset(out, 0, n * 2 * sizeof(float));
            {
                RcuList<MixInput>::Guard list(inputs);
                for (const auto& in : *list) {
                    in->pull(tmp_, n);
                    for (size_t i = 0; i < n * 2; ++i) out[i] += tmp_[i];
                }
            }
            gain.apply(out, n);
            limiter_.apply(out, n);
            meter.feed(out, n);
            out += n * 2; frames -= n;
        }
    }
private:
    Limiter limiter_;
    float tmp_[Resampler::kMaxBlock * 2];
};
} // namespace ns

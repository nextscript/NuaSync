#pragma once
#include "spsc_ring.h"
#include <algorithm>
#include <cmath>

namespace ns {

inline float dbToLinear(double db) { return db <= -60.0 ? 0.0f : static_cast<float>(std::pow(10.0, db / 20.0)); }

// Linear gain ramp (10 ms full scale) so that gain and mute changes never click.
class GainRamp {
public:
    void setTarget(float t) { target_.store(t, std::memory_order_relaxed); }
    void snap() { cur_ = target_.load(std::memory_order_relaxed); }
    void apply(float* x, size_t frames) {
        const float t = target_.load(std::memory_order_relaxed);
        if (cur_ == t) {
            if (t == 1.0f) return;
            for (size_t i = 0; i < frames * kChannels; ++i) x[i] *= t;
            return;
        }
        constexpr float step = 1.0f / (0.010f * kRate);
        for (size_t i = 0; i < frames; ++i) {
            cur_ = cur_ < t ? std::min(t, cur_ + step) : std::max(t, cur_ - step);
            x[2 * i] *= cur_; x[2 * i + 1] *= cur_;
        }
    }
private:
    std::atomic<float> target_{1.0f};
    float cur_ = 1.0f;
};

// Peak limiter: instant attack, 100 ms release. Leaves signals below the ceiling bit-exact and
// replaces NaN/Inf by silence. It never raises the level.
class Limiter {
public:
    void apply(float* x, size_t frames) {
        for (size_t i = 0; i < frames; ++i) {
            float l = x[2 * i], r = x[2 * i + 1];
            if (!std::isfinite(l)) l = 0.0f;
            if (!std::isfinite(r)) r = 0.0f;
            const float peak = std::max(std::fabs(l), std::fabs(r));
            if (gain_ < 1.0f) gain_ = std::min(1.0f, gain_ + (1.0f - gain_) * kRelease + 1e-7f);
            if (peak * gain_ > kCeiling) gain_ = kCeiling / peak;
            x[2 * i] = l * gain_; x[2 * i + 1] = r * gain_;
        }
    }
    static constexpr float kCeiling = 0.989f;   // about -0.1 dBFS
private:
    static constexpr float kRelease = 1.0f / (0.100f * kRate);
    float gain_ = 1.0f;
};

// Peak is held until the reader fetches it; RMS is smoothed per block.
class Meter {
public:
    void feed(const float* x, size_t frames) {
        if (!frames) return;
        float p[2] = {0, 0}; double s[2] = {0, 0};
        for (size_t i = 0; i < frames; ++i)
            for (int c = 0; c < 2; ++c) { const float v = std::fabs(x[2 * i + c]); p[c] = std::max(p[c], v); s[c] += double(v) * v; }
        for (int c = 0; c < 2; ++c) {
            if (p[c] > peak_[c].load(std::memory_order_relaxed)) peak_[c].store(p[c], std::memory_order_relaxed);
            rms_[c].store(static_cast<float>(std::sqrt(s[c] / double(frames))), std::memory_order_relaxed);
        }
    }
    float takePeak(int c) { return peak_[c].exchange(0.0f, std::memory_order_relaxed); }
    float rms(int c) const { return rms_[c].load(std::memory_order_relaxed); }
private:
    std::atomic<float> peak_[2]{0.0f, 0.0f}, rms_[2]{0.0f, 0.0f};
};
} // namespace ns

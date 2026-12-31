#include "resampler.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ns {
Resampler::Resampler(double nominalRatio)
    : coeff_((kPhases + 1) * kTaps), buf_(size_t(kMaxBlock * std::max(1.0, nominalRatio) * 1.02 + kTaps + 8) * kChannels) {
    const double pi = std::numbers::pi;
    const double fc = 0.94 * std::min(1.0, 1.0 / nominalRatio);   // relative to input Nyquist
    for (int p = 0; p <= kPhases; ++p) {
        double sum = 0;
        for (int t = 0; t < kTaps; ++t) {
            const double x = t - (kTaps / 2 - 1) - double(p) / kPhases;
            const double u = x / (kTaps / 2.0);
            // Blackman-Harris window
            const double w = std::fabs(u) >= 1 ? 0 : 0.35875 + 0.48829 * std::cos(pi * u) + 0.14128 * std::cos(2 * pi * u) + 0.01168 * std::cos(3 * pi * u);
            const double s = x == 0 ? fc : std::sin(pi * fc * x) / (pi * x);
            coeff_[p * kTaps + t] = float(s * w); sum += s * w;
        }
        for (int t = 0; t < kTaps; ++t) coeff_[p * kTaps + t] = float(coeff_[p * kTaps + t] / sum);   // unity DC gain
    }
    reset();
}

void Resampler::reset() {
    std::fill(buf_.begin(), buf_.end(), 0.0f);
    have_ = kTaps / 2 - 1;    // silent history, so that the first input frame is centred
    pos_ = 0.0;
}

size_t Resampler::pull(SpscRing& in, float* out, size_t frames, double ratio) {
    frames = std::min<size_t>(frames, kMaxBlock);
    if (!frames) return 0;
    const size_t cap = buf_.size() / kChannels;
    const size_t need = std::min(cap, size_t(pos_ + double(frames - 1) * ratio) + kTaps);
    if (have_ < need) have_ += in.read(&buf_[have_ * kChannels], need - have_);

    size_t n = 0;
    double pos = pos_;
    for (; n < frames; ++n) {
        const size_t i = size_t(pos);
        if (i + kTaps > have_) break;
        const double ph = (pos - double(i)) * kPhases;
        const int p = int(ph);
        const float f = float(ph - p);
        const float* a = &coeff_[p * kTaps];
        const float* b = a + kTaps;
        const float* x = &buf_[i * kChannels];
        float l = 0, r = 0;
        for (int t = 0; t < kTaps; ++t) {
            const float c = a[t] + f * (b[t] - a[t]);
            l += c * x[2 * t]; r += c * x[2 * t + 1];
        }
        out[2 * n] = l; out[2 * n + 1] = r;
        pos += ratio;
    }
    const size_t used = std::min(size_t(pos), have_);
    std::memmove(buf_.data(), &buf_[used * kChannels], (have_ - used) * kChannels * sizeof(float));
    have_ -= used;
    pos_ = pos - double(used);
    return n;
}
} // namespace ns

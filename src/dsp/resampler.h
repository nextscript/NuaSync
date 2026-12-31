#pragma once
#include "spsc_ring.h"
#include <vector>

namespace ns {
// Windowed-sinc polyphase resampler with continuously variable ratio (input/output frames).
// Pulls its input from an SpscRing; all memory is allocated in the constructor.
class Resampler {
public:
    static constexpr int kTaps = 32, kPhases = 256, kMaxBlock = 1024;
    explicit Resampler(double nominalRatio = 1.0);
    // Produces `frames` (<= kMaxBlock) frames or, if the ring runs dry, fewer. Returns the number produced.
    size_t pull(SpscRing& in, float* out, size_t frames, double ratio);
    void reset();
private:
    std::vector<float> coeff_;   // (kPhases + 1) * kTaps
    std::vector<float> buf_;
    size_t have_ = 0;
    double pos_ = 0.0;
};
} // namespace ns

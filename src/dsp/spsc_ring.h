#pragma once
#include <atomic>
#include <cstddef>
#include <cstring>
#include <memory>

namespace ns {
constexpr int kRate = 48000;
constexpr int kChannels = 2;

// Lock-free single-producer/single-consumer ring for interleaved stereo float frames.
class SpscRing {
public:
    explicit SpscRing(size_t minFrames) {
        size_t c = 1;
        while (c < minFrames) c <<= 1;
        cap_ = c; mask_ = c - 1;
        data_ = std::make_unique<float[]>(c * kChannels);
    }
    size_t capacity() const { return cap_; }
    size_t readable() const { return w_.load(std::memory_order_acquire) - r_.load(std::memory_order_acquire); }

    // Producer. src == nullptr writes silence. Frames that do not fit are dropped and counted.
    size_t write(const float* src, size_t frames) {
        const size_t w = w_.load(std::memory_order_relaxed);
        const size_t free = cap_ - (w - r_.load(std::memory_order_acquire));
        const size_t n = frames < free ? frames : free;
        for (size_t done = 0; done < n;) {
            const size_t p = (w + done) & mask_;
            const size_t run = n - done < cap_ - p ? n - done : cap_ - p;
            if (src) std::memcpy(&data_[p * kChannels], src + done * kChannels, run * kChannels * sizeof(float));
            else     std::memset(&data_[p * kChannels], 0, run * kChannels * sizeof(float));
            done += run;
        }
        w_.store(w + n, std::memory_order_release);
        if (n < frames) overflow_.fetch_add(frames - n, std::memory_order_relaxed);
        return n;
    }
    // Consumer.
    size_t read(float* dst, size_t frames) {
        const size_t r = r_.load(std::memory_order_relaxed);
        const size_t have = w_.load(std::memory_order_acquire) - r;
        const size_t n = frames < have ? frames : have;
        for (size_t done = 0; done < n;) {
            const size_t p = (r + done) & mask_;
            const size_t run = n - done < cap_ - p ? n - done : cap_ - p;
            std::memcpy(dst + done * kChannels, &data_[p * kChannels], run * kChannels * sizeof(float));
            done += run;
        }
        r_.store(r + n, std::memory_order_release);
        return n;
    }
    size_t skip(size_t frames) {   // consumer
        const size_t r = r_.load(std::memory_order_relaxed);
        const size_t have = w_.load(std::memory_order_acquire) - r;
        const size_t n = frames < have ? frames : have;
        r_.store(r + n, std::memory_order_release);
        return n;
    }
    size_t overflowFrames() const { return overflow_.load(std::memory_order_relaxed); }

private:
    size_t cap_ = 0, mask_ = 0;
    std::unique_ptr<float[]> data_;
    alignas(64) std::atomic<size_t> w_{0};
    alignas(64) std::atomic<size_t> r_{0};
    alignas(64) std::atomic<size_t> overflow_{0};
};
} // namespace ns

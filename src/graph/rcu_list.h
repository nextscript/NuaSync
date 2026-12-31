#pragma once
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

namespace ns {
// List that is read by exactly one realtime thread and replaced by one control thread.
// The realtime side never locks, allocates or frees.
template <class T> class RcuList {
public:
    using Vec = std::vector<std::shared_ptr<T>>;
    RcuList() : cur_(new Vec) {}
    ~RcuList() { delete cur_.load(); }
    RcuList(const RcuList&) = delete;
    RcuList& operator=(const RcuList&) = delete;

    class Guard {
    public:
        explicit Guard(RcuList& l) : l_(l) { l_.busy_.store(true, std::memory_order_seq_cst); v_ = l_.cur_.load(std::memory_order_seq_cst); }
        ~Guard() { l_.busy_.store(false, std::memory_order_release); }
        const Vec& operator*() const { return *v_; }
    private:
        RcuList& l_; const Vec* v_;
    };
    // Control thread. Returns after the realtime thread can no longer see the old list.
    void publish(Vec next) {
        const Vec* old = cur_.exchange(new Vec(std::move(next)), std::memory_order_seq_cst);
        while (busy_.load(std::memory_order_seq_cst)) std::this_thread::sleep_for(std::chrono::microseconds(200));
        delete old;
    }
    const Vec& controlView() const { return *cur_.load(); }
private:
    std::atomic<const Vec*> cur_;
    std::atomic<bool> busy_{false};
};
} // namespace ns

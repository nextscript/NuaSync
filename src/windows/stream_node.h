#pragma once
#include "com_util.h"
#include <atomic>
#include <avrt.h>
#include <thread>

namespace ns {
enum class NodeState { Stopped, Starting, Running, Waiting };   // Waiting: device missing/failed, retrying with backoff

// Worker thread that keeps one WASAPI stream open and reopens it after device changes.
class StreamNode {
public:
    virtual ~StreamNode() = default;
    void start() { if (!thread_.joinable()) { ResetEvent(stop_.get()); thread_ = std::thread([this] { loop(); }); } }
    void stop() { if (thread_.joinable()) { SetEvent(stop_.get()); thread_.join(); } state_ = NodeState::Stopped; }
    NodeState state() const { return state_; }
    HRESULT lastError() const { return hr_; }
    unsigned reopens() const { return reopens_; }
protected:
    // Runs the stream until stop or error. Must set state_ = Running once audio flows.
    virtual HRESULT run() = 0;
    bool stopping() const { return WaitForSingleObject(stop_.get(), 0) == WAIT_OBJECT_0; }
    Handle stop_{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    std::atomic<NodeState> state_{NodeState::Stopped};
private:
    void loop() {
        ComInit com;
        DWORD task = 0; const HANDLE mm = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
        DWORD backoff = 250;
        while (!stopping()) {
            state_ = NodeState::Starting;
            const HRESULT hr = run();
            if (stopping()) break;
            if (hr == S_FALSE) continue;                 // reopen at once with other settings
            if (state_ == NodeState::Running) backoff = 250;
            hr_ = hr; state_ = NodeState::Waiting; ++reopens_;
            WaitForSingleObject(stop_.get(), backoff);
            backoff = backoff < 4000 ? backoff * 2 : 4000;
        }
        if (mm) AvRevertMmThreadCharacteristics(mm);
    }
    std::thread thread_;
    std::atomic<HRESULT> hr_{S_OK};
    std::atomic<unsigned> reopens_{0};
};
} // namespace ns

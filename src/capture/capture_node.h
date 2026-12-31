#pragma once
#include "graph/bus_mixer.h"
#include "windows/stream_node.h"
#include <audioclient.h>

namespace ns {
// Captures either one process tree (WASAPI process loopback) or one capture endpoint and
// distributes the audio to any number of mixer inputs.
class CaptureNode : public StreamNode {
public:
    static HRESULT activateProcess(DWORD pid, ComPtr<IAudioClient>& out);
    static std::shared_ptr<CaptureNode> process(DWORD pid) { auto n = std::make_shared<CaptureNode>(); n->pid_ = pid; return n; }
    static std::shared_ptr<CaptureNode> endpoint(const QString& id) { auto n = std::make_shared<CaptureNode>(); n->device_ = id; return n; }
    ~CaptureNode() override { stop(); }

    RcuList<MixInput> outputs;
    Meter meter;
    unsigned long long frames() const { return frames_; }
    double ageMs() const { return ageMs_; }      // capture time stamp -> read by the engine, smoothed
    unsigned discontinuities() const { return discontinuities_; }

    // Really activates and initialises a process loopback client; S_OK means the feature works here.
    static HRESULT probeProcessLoopback();
protected:
    HRESULT run() override;
private:
    DWORD pid_ = 0;
    QString device_;
    std::atomic<unsigned long long> frames_{0};
    std::atomic<double> ageMs_{0};
    std::atomic<unsigned> discontinuities_{0};
};
WAVEFORMATEXTENSIBLE internalFormat();      // 48 kHz stereo float32
} // namespace ns

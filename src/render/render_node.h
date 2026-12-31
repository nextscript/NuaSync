#pragma once
#include "graph/bus_mixer.h"
#include "windows/stream_node.h"

namespace ns {
// Renders one bus to one playback endpoint (virtual cable, master or physical monitor device).
class RenderNode : public StreamNode {
public:
    explicit RenderNode(QString device) : device_(std::move(device)) {}
    ~RenderNode() override { stop(); }
    BusMixer bus;
    const QString& device() const { return device_; }
    double delayMs() const { return delayMs_; }  // written by the engine -> played by the device, smoothed
    int periodFrames() const { return period_; }
    int levelFrames() const { return levelInfo_; }
    unsigned glitches() const { return glitches_; }
protected:
    HRESULT run() override;
private:
    QString device_;
    unsigned minPeriod_ = 0;                 // raised when a short engine period caused dropouts; stream thread only
    unsigned level_ = 0;                     // learned buffer level, survives a reopen; stream thread only
    std::atomic<double> delayMs_{0};
    std::atomic<int> period_{0}, levelInfo_{0};
    std::atomic<unsigned> glitches_{0};      // device buffer ran empty
};
} // namespace ns

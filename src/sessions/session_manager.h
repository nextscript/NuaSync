#pragma once
#include "devices/device_manager.h"
#include <audioclient.h>
#include <audiopolicy.h>
#include <endpointvolume.h>

namespace ns {
struct Session {
    QString endpointId, instanceId; DWORD pid = 0; bool active = false, systemSounds = false, multiProcess = false;
    ComPtr<IAudioMeterInformation> meter; ComPtr<ISimpleAudioVolume> volume;
    void peak(float out[2]) const;
};
class SessionManager {
public:
    explicit SessionManager(std::function<void()> onChange);
    ~SessionManager();
    void refresh(const DeviceManager& devices);
    const QList<Session>& sessions() const { return list_; }
private:
    struct Notify;
    struct Watch { ComPtr<IAudioSessionManager2> mgr; };
    std::function<void()> cb_;
    ComPtr<Notify> notify_;
    QHash<QString, Watch> watches_;
    QList<Session> list_;
};
} // namespace ns

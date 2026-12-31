#pragma once
#include <QString>
#include <windows.h>

namespace ns {
// EXPERIMENTAL adapter for the private Windows interface behind "App volume and device preferences".
// Not a documented API. Off by default, isolated here, every result is verified through audio sessions.
// Interface layout: EarTrumpet (MIT), see THIRD_PARTY_NOTICES.md.
class PolicyConfig {
public:
    PolicyConfig(); ~PolicyConfig();
    PolicyConfig(const PolicyConfig&) = delete; PolicyConfig& operator=(const PolicyConfig&) = delete;
    bool available() const { return factory_ != nullptr; }
    HRESULT setRenderEndpoint(DWORD pid, const QString& endpointId);          // empty id: Windows default
    HRESULT renderEndpoint(DWORD pid, QString& endpointId) const;
private:
    struct Factory; Factory* factory_ = nullptr;
};
} // namespace ns

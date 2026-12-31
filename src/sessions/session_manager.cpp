#include "session_manager.h"
#include <QSet>
#include <wrl/implements.h>

// Documented return value of IAudioSessionControl2::GetProcessId; missing in some SDK versions.
#ifndef AUDCLNT_S_NO_SINGLE_PROCESS
#define AUDCLNT_S_NO_SINGLE_PROCESS AUDCLNT_SUCCESS(0x00d)
#endif

namespace ns {
struct SessionManager::Notify : Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IAudioSessionNotification> {
    std::function<void()> cb;
    STDMETHODIMP OnSessionCreated(IAudioSessionControl*) override { cb(); return S_OK; }
};
void Session::peak(float o[2]) const {
    o[0] = o[1] = 0; UINT n = 0; float p[16]{};
    if (!meter || FAILED(meter->GetMeteringChannelCount(&n)) || !n || n > 16 || FAILED(meter->GetChannelsPeakValues(n, p))) return;
    o[0] = p[0]; o[1] = n > 1 ? p[1] : p[0];
}
SessionManager::SessionManager(std::function<void()> cb) { notify_ = Microsoft::WRL::Make<Notify>(); notify_->cb = std::move(cb); }
SessionManager::~SessionManager() { for (auto& w : watches_) w.mgr->UnregisterSessionNotification(notify_.Get()); }

void SessionManager::refresh(const DeviceManager& dm) {
    list_.clear(); QSet<QString> alive;
    for (const auto& e : dm.endpoints()) {
        if (e.capture) continue;
        alive << e.id;
        auto it = watches_.find(e.id);
        if (it == watches_.end()) {
            const auto d = dm.device(e.id); Watch w;
            if (!d || FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &w.mgr))) continue;
            w.mgr->RegisterSessionNotification(notify_.Get());
            it = watches_.insert(e.id, w);
        }
        ComPtr<IAudioSessionEnumerator> en; int n = 0;
        if (FAILED(it->mgr->GetSessionEnumerator(&en)) || FAILED(en->GetCount(&n))) { it->mgr->UnregisterSessionNotification(notify_.Get()); watches_.erase(it); continue; }
        for (int i = 0; i < n; ++i) {
            ComPtr<IAudioSessionControl> c; ComPtr<IAudioSessionControl2> c2; AudioSessionState st{};
            if (FAILED(en->GetSession(i, &c)) || FAILED(c.As(&c2)) || FAILED(c->GetState(&st)) || st == AudioSessionStateExpired) continue;
            Session s; s.endpointId = e.id; s.active = st == AudioSessionStateActive; s.systemSounds = c2->IsSystemSoundsSession() == S_OK;
            const HRESULT hr = c2->GetProcessId(&s.pid); s.multiProcess = hr == AUDCLNT_S_NO_SINGLE_PROCESS;
            CoMem<wchar_t> id; if (SUCCEEDED(c2->GetSessionInstanceIdentifier(&id))) s.instanceId = QString::fromWCharArray(id.p);
            c.As(&s.meter); c.As(&s.volume);
            list_ << s;
        }
    }
    for (auto it = watches_.begin(); it != watches_.end();) { if (alive.contains(it.key())) ++it; else { it->mgr->UnregisterSessionNotification(notify_.Get()); it = watches_.erase(it); } }
}
} // namespace ns

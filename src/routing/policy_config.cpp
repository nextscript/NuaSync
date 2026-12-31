#include "policy_config.h"
#include <inspectable.h>
#include <mmdeviceapi.h>
#include <roapi.h>
#include <winstring.h>

namespace ns {
struct PolicyConfig::Factory : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE r0() = 0; virtual HRESULT STDMETHODCALLTYPE r1() = 0; virtual HRESULT STDMETHODCALLTYPE r2() = 0;
    virtual HRESULT STDMETHODCALLTYPE r3() = 0; virtual HRESULT STDMETHODCALLTYPE r4() = 0; virtual HRESULT STDMETHODCALLTYPE r5() = 0;
    virtual HRESULT STDMETHODCALLTYPE r6() = 0; virtual HRESULT STDMETHODCALLTYPE r7() = 0; virtual HRESULT STDMETHODCALLTYPE r8() = 0;
    virtual HRESULT STDMETHODCALLTYPE r9() = 0; virtual HRESULT STDMETHODCALLTYPE r10() = 0; virtual HRESULT STDMETHODCALLTYPE r11() = 0;
    virtual HRESULT STDMETHODCALLTYPE r12() = 0; virtual HRESULT STDMETHODCALLTYPE r13() = 0; virtual HRESULT STDMETHODCALLTYPE r14() = 0;
    virtual HRESULT STDMETHODCALLTYPE r15() = 0; virtual HRESULT STDMETHODCALLTYPE r16() = 0; virtual HRESULT STDMETHODCALLTYPE r17() = 0;
    virtual HRESULT STDMETHODCALLTYPE r18() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPersistedDefaultAudioEndpoint(UINT pid, EDataFlow flow, ERole role, HSTRING id) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPersistedDefaultAudioEndpoint(UINT pid, EDataFlow flow, ERole role, HSTRING* id) = 0;
};
static const QString kPre = QStringLiteral("\\\\?\\SWD#MMDEVAPI#"), kPost = QStringLiteral("#{e6327cad-dcec-4949-ae8a-991e976a79d2}");

PolicyConfig::PolicyConfig() {
    // Exact interface ids only: an unknown Windows version answers E_NOINTERFACE and the feature stays off.
    static const IID ids[] = {{0xab3d4648, 0xe242, 0x459f, {0xb0, 0x2f, 0x54, 0x1c, 0x70, 0x30, 0x63, 0x24}}, {0x2a59116d, 0x6c4f, 0x45e0, {0xa7, 0x4f, 0x70, 0x7e, 0x3f, 0xef, 0x92, 0x58}}};
    HSTRING cls = nullptr; const wchar_t name[] = L"Windows.Media.Internal.AudioPolicyConfig";
    if (FAILED(WindowsCreateString(name, UINT32(std::size(name) - 1), &cls))) return;
    for (const auto& id : ids) if (SUCCEEDED(RoGetActivationFactory(cls, id, reinterpret_cast<void**>(&factory_)))) break; else factory_ = nullptr;
    WindowsDeleteString(cls);
}
PolicyConfig::~PolicyConfig() { if (factory_) factory_->Release(); }

HRESULT PolicyConfig::setRenderEndpoint(DWORD pid, const QString& id) {
    if (!factory_) return E_NOTIMPL;
    HSTRING h = nullptr; HRESULT hr = S_OK;
    if (!id.isEmpty()) { const QString s = kPre + id + kPost; hr = WindowsCreateString(reinterpret_cast<LPCWSTR>(s.utf16()), UINT32(s.size()), &h); if (FAILED(hr)) return hr; }
    for (ERole r : {eMultimedia, eConsole}) if (FAILED(hr = factory_->SetPersistedDefaultAudioEndpoint(pid, eRender, r, h))) break;
    WindowsDeleteString(h); return hr;
}
HRESULT PolicyConfig::renderEndpoint(DWORD pid, QString& id) const {
    id.clear(); if (!factory_) return E_NOTIMPL;
    HSTRING h = nullptr; const HRESULT hr = factory_->GetPersistedDefaultAudioEndpoint(pid, eRender, eMultimedia, &h); if (FAILED(hr)) return hr;
    UINT32 n = 0; const wchar_t* p = WindowsGetStringRawBuffer(h, &n); id = QString::fromWCharArray(p, n); WindowsDeleteString(h);
    if (id.startsWith(kPre, Qt::CaseInsensitive)) id.remove(0, kPre.size());
    if (id.endsWith(kPost, Qt::CaseInsensitive)) id.chop(kPost.size());
    return hr;
}
} // namespace ns

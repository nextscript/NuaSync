#include "device_manager.h"
#include <cfgmgr32.h>
#include <initguid.h>
#include <devpkey.h>
#include <devicetopology.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/implements.h>

namespace ns {
struct DeviceManager::Notify : Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IMMNotificationClient> {
    std::function<void()> cb;
    STDMETHODIMP OnDeviceStateChanged(LPCWSTR, DWORD) override { cb(); return S_OK; }
    STDMETHODIMP OnDeviceAdded(LPCWSTR) override { cb(); return S_OK; }
    STDMETHODIMP OnDeviceRemoved(LPCWSTR) override { cb(); return S_OK; }
    STDMETHODIMP OnDefaultDeviceChanged(EDataFlow, ERole, LPCWSTR) override { cb(); return S_OK; }
    STDMETHODIMP OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY k) override { if (k == PKEY_Device_FriendlyName) cb(); return S_OK; }
};

DeviceManager::DeviceManager(std::function<void()> cb) {
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en_));
    notify_ = Microsoft::WRL::Make<Notify>(); notify_->cb = std::move(cb);
    if (en_) en_->RegisterEndpointNotificationCallback(notify_.Get());
}
DeviceManager::~DeviceManager() { if (en_) en_->UnregisterEndpointNotificationCallback(notify_.Get()); }

// Documented path from an endpoint to its PnP device: device topology -> filter interface -> instance id.
static QString pnpInstance(IMMDevice* dev) {
    ComPtr<IDeviceTopology> topo; ComPtr<IConnector> con; CoMem<wchar_t> id;
    if (FAILED(dev->Activate(__uuidof(IDeviceTopology), CLSCTX_ALL, nullptr, &topo)) || FAILED(topo->GetConnector(0, &con)) || FAILED(con->GetDeviceIdConnectedTo(&id))) return {};
    QString path = QString::fromWCharArray(id.p);
    const int at = int(path.indexOf("\\\\?\\")); if (at < 0) return {};
    path = path.mid(at);
    wchar_t inst[MAX_DEVICE_ID_LEN]{}; ULONG cb = sizeof inst; DEVPROPTYPE type = 0;
    if (CM_Get_Device_Interface_PropertyW(reinterpret_cast<LPCWSTR>(path.utf16()), &DEVPKEY_Device_InstanceId, &type, reinterpret_cast<PBYTE>(inst), &cb, 0) != CR_SUCCESS) return {};
    return QString::fromWCharArray(inst);
}

void DeviceManager::refresh() {
    list_.clear(); meters_.clear();
    if (!en_) return;
    for (EDataFlow flow : {eRender, eCapture}) {
        QString def; { ComPtr<IMMDevice> d; CoMem<wchar_t> s; if (SUCCEEDED(en_->GetDefaultAudioEndpoint(flow, eMultimedia, &d)) && SUCCEEDED(d->GetId(&s))) def = QString::fromWCharArray(s.p); }
        ComPtr<IMMDeviceCollection> col; UINT n = 0;
        if (FAILED(en_->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &col))) continue;
        col->GetCount(&n);
        for (UINT i = 0; i < n; ++i) {
            ComPtr<IMMDevice> d; CoMem<wchar_t> s; ComPtr<IPropertyStore> ps;
            if (FAILED(col->Item(i, &d)) || FAILED(d->GetId(&s)) || FAILED(d->OpenPropertyStore(STGM_READ, &ps))) continue;
            Endpoint e; e.id = QString::fromWCharArray(s.p); e.capture = flow == eCapture; e.isDefault = e.id == def;
            PropVar v; if (SUCCEEDED(ps->GetValue(PKEY_Device_FriendlyName, &v))) e.name = v.str();
            if (!instanceCache_.contains(e.id)) instanceCache_[e.id] = pnpInstance(d.Get());
            e.instanceId = instanceCache_[e.id];
            list_ << e;
        }
    }
}
ComPtr<IMMDevice> DeviceManager::device(const QString& id) const {
    ComPtr<IMMDevice> d; if (en_) en_->GetDevice(reinterpret_cast<LPCWSTR>(id.utf16()), &d); return d;
}
void DeviceManager::peak(const QString& id, float out[2]) {
    out[0] = out[1] = 0; auto& u = meters_[id];
    if (!u) { const auto d = device(id); ComPtr<IAudioMeterInformation> m; if (!d || FAILED(d->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, &m))) return; u = m; }
    ComPtr<IAudioMeterInformation> m; UINT n = 0; if (FAILED(u.As(&m)) || FAILED(m->GetMeteringChannelCount(&n)) || !n || n > 16) return;
    float p[16]{}; if (FAILED(m->GetChannelsPeakValues(n, p))) return;
    out[0] = p[0]; out[1] = n > 1 ? p[1] : p[0];
}
} // namespace ns

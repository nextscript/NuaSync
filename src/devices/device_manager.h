#pragma once
#include "windows/com_util.h"
#include <QHash>
#include <QList>
#include <functional>
#include <mmdeviceapi.h>

namespace ns {
struct Endpoint { QString id, name; bool capture = false, isDefault = false; QString instanceId, formFactor; };

class DeviceManager {
public:
    explicit DeviceManager(std::function<void()> onChange);    // called from a COM thread
    ~DeviceManager();
    void refresh();
    const QList<Endpoint>& endpoints() const { return list_; }
    const Endpoint* find(const QString& id) const { for (auto& e : list_) if (e.id == id) return &e; return nullptr; }
    const Endpoint* defaultRender() const { for (auto& e : list_) if (!e.capture && e.isDefault) return &e; return nullptr; }
    ComPtr<IMMDevice> device(const QString& id) const;
    void peak(const QString& id, float out[2]);
private:
    struct Notify;
    ComPtr<IMMDeviceEnumerator> en_;
    ComPtr<Notify> notify_;
    QList<Endpoint> list_;
    QHash<QString, QString> instanceCache_;
    QHash<QString, ComPtr<IUnknown>> meters_;
};
} // namespace ns

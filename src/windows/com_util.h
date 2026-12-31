#pragma once
#include <windows.h>
#include <objbase.h>
#include <propidl.h>
#include <wrl/client.h>
#include <QString>
#include <utility>

namespace ns {
using Microsoft::WRL::ComPtr;

struct ComInit { HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED); ~ComInit() { if (SUCCEEDED(hr)) CoUninitialize(); } };

class Handle {
public:
    Handle() = default;
    explicit Handle(HANDLE h) : h_(h == INVALID_HANDLE_VALUE ? nullptr : h) {}
    Handle(Handle&& o) noexcept : h_(std::exchange(o.h_, nullptr)) {}
    Handle& operator=(Handle&& o) noexcept { if (this != &o) { if (h_) CloseHandle(h_); h_ = std::exchange(o.h_, nullptr); } return *this; }
    ~Handle() { if (h_) CloseHandle(h_); }
    HANDLE get() const { return h_; }
    explicit operator bool() const { return h_ != nullptr; }
private:
    HANDLE h_ = nullptr;
};

template <class T> struct CoMem {
    T* p = nullptr;
    CoMem() = default; CoMem(const CoMem&) = delete; CoMem& operator=(const CoMem&) = delete;
    ~CoMem() { CoTaskMemFree(p); }
    T** operator&() { return &p; }
};
struct PropVar : PROPVARIANT { PropVar() { PropVariantInit(this); } ~PropVar() { PropVariantClear(this); }
    QString str() const { return vt == VT_LPWSTR && pwszVal ? QString::fromWCharArray(pwszVal) : QString(); } };

inline QString hrText(HRESULT hr) { return QStringLiteral("0x%1").arg(quint32(hr), 8, 16, QLatin1Char('0')); }
} // namespace ns

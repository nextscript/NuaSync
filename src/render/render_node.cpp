#include "render_node.h"
#include "capture/capture_node.h"
#include <mmdeviceapi.h>

namespace ns {
HRESULT RenderNode::run() {
    ComPtr<IMMDeviceEnumerator> en; ComPtr<IMMDevice> dev; ComPtr<IAudioClient> client; ComPtr<IAudioRenderClient> ren; HRESULT hr;
    if (FAILED(hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))) return hr;
    if (FAILED(hr = en->GetDevice(reinterpret_cast<LPCWSTR>(device_.utf16()), &dev))) return hr;
    if (FAILED(hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client))) return hr;
    const auto f = internalFormat();
    // Shortest engine period the driver offers (documented low-latency path). Needs the device's own mix format;
    // everything else uses the default period with Windows' converter. NOPERSIST is not allowed on this path.
    UINT32 period = 0; bool low = false; WAVEFORMATEX* mix = nullptr; ComPtr<IAudioClient3> fast;
    if (SUCCEEDED(client->GetMixFormat(&mix)) && SUCCEEDED(client.As(&fast)) && mix->nSamplesPerSec == UINT32(kRate) && mix->nChannels == kChannels && mix->wBitsPerSample == 32
        && (mix->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (mix->wFormatTag == WAVE_FORMAT_EXTENSIBLE && reinterpret_cast<WAVEFORMATEXTENSIBLE*>(mix)->SubFormat == f.SubFormat))) {
        UINT32 def = 0, unit = 0, lo = 0, hi = 0;
        if (SUCCEEDED(fast->GetSharedModeEnginePeriod(mix, &def, &unit, &lo, &hi)) && unit && lo < def && std::max(lo, minPeriod_) < def) {
            period = std::min(def, (std::max({lo, 128u, minPeriod_}) + unit - 1) / unit * unit);
            low = SUCCEEDED(fast->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK, period, mix, nullptr));
            if (!low) { fast.Reset(); client.Reset(); if (FAILED(hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client))) { CoTaskMemFree(mix); return hr; } }
        }
    }
    CoTaskMemFree(mix);
    if (!low) {
        constexpr DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | AUDCLNT_STREAMFLAGS_NOPERSIST;
        if (FAILED(hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 600000, 0, &f.Format, nullptr))) return hr;
        REFERENCE_TIME t = 100000; client->GetDevicePeriod(&t, nullptr); period = UINT32(t * kRate / 10000000);
    }
    Handle ev(CreateEventW(nullptr, FALSE, FALSE, nullptr)); UINT32 size = 0;
    if (FAILED(hr = client->SetEventHandle(ev.get())) || FAILED(hr = client->GetBufferSize(&size)) || FAILED(hr = client->GetService(IID_PPV_ARGS(&ren)))) return hr;
    // One engine period plus a small reserve for scheduling jitter. Some virtual devices read in larger blocks;
    // only for those the level grows (see below).
    constexpr UINT32 kReserve = 144;       // 3 ms
    UINT32 level = std::min<UINT32>(size, std::max(period + kReserve, level_));
    BYTE* b = nullptr;
    if (FAILED(hr = ren->GetBuffer(level, &b)) || FAILED(hr = ren->ReleaseBuffer(level, AUDCLNT_BUFFERFLAGS_SILENT)) || FAILED(hr = client->Start())) return hr;
    ComPtr<IAudioClock> clock; UINT64 clockFreq = 0; client->GetService(IID_PPV_ARGS(&clock)); if (clock) clock->GetFrequency(&clockFreq);
    UINT64 written = level;
    period_ = int(period); levelInfo_ = int(level);
    state_ = NodeState::Running;

    const HANDLE waits[] = {stop_.get(), ev.get()}; bool first = true; int lowGlitches = 0;
    while (WaitForMultipleObjects(2, waits, FALSE, 500) != WAIT_OBJECT_0) {
        UINT32 pad = 0;
        if (FAILED(hr = client->GetCurrentPadding(&pad))) return hr;
        if (!pad && !first) { ++glitches_; level_ = level = std::min<UINT32>({size, level + std::max(period / 4, 48u), 2400u}); levelInfo_ = int(level);
            // The short period only allows a small buffer. If that is not enough on this PC, go back to a longer one.
            if (low && ++lowGlitches >= 3) { minPeriod_ = period * 2; level_ = 0; client->Stop(); return S_FALSE; } }
        first = false;
        if (pad >= level) continue;
        const UINT32 n = level - pad;
        if (FAILED(hr = ren->GetBuffer(n, &b))) return hr;
        bus.process(reinterpret_cast<float*>(b), n);
        if (FAILED(hr = ren->ReleaseBuffer(n, 0))) return hr;
        written += n;
        if (UINT64 pos = 0; clockFreq && SUCCEEDED(clock->GetPosition(&pos, nullptr)))
            delayMs_ = delayMs_ + (double(written) * 1000.0 / kRate - double(pos) * 1000.0 / double(clockFreq) - delayMs_) * 0.05;
    }
    client->Stop();
    return S_OK;
}
} // namespace ns

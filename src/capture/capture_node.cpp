#include "capture_node.h"
#include <audioclientactivationparams.h>
#include <ksmedia.h>
#include <mmdeviceapi.h>
#include <wrl/implements.h>

namespace ns {
WAVEFORMATEXTENSIBLE internalFormat() {
    WAVEFORMATEXTENSIBLE f{};
    f.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE; f.Format.nChannels = kChannels; f.Format.nSamplesPerSec = kRate; f.Format.wBitsPerSample = 32;
    f.Format.nBlockAlign = kChannels * 4; f.Format.nAvgBytesPerSec = kRate * f.Format.nBlockAlign; f.Format.cbSize = sizeof(f) - sizeof(WAVEFORMATEX);
    f.Samples.wValidBitsPerSample = 32; f.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT; f.SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
    return f;
}

namespace {
using namespace Microsoft::WRL;
// Owns everything the callback touches; it stays alive through its reference count even if the
// waiting thread gives up.
struct Activation : RuntimeClass<RuntimeClassFlags<ClassicCom>, FtmBase, IActivateAudioInterfaceCompletionHandler> {
    Handle done{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    HRESULT result = E_PENDING;
    ComPtr<IAudioClient> client;
    STDMETHODIMP ActivateCompleted(IActivateAudioInterfaceAsyncOperation* op) override {
        ComPtr<IUnknown> u; HRESULT ar = E_FAIL; HRESULT hr = op->GetActivateResult(&ar, &u);
        if (SUCCEEDED(hr)) hr = ar;
        if (SUCCEEDED(hr)) hr = u.As(&client);
        result = hr; SetEvent(done.get());
        return S_OK;
    }
};
} // namespace

HRESULT CaptureNode::activateProcess(DWORD pid, ComPtr<IAudioClient>& out) {
    AUDIOCLIENT_ACTIVATION_PARAMS p{};
    p.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    p.ProcessLoopbackParams.TargetProcessId = pid;
    p.ProcessLoopbackParams.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
    PROPVARIANT v{}; v.vt = VT_BLOB; v.blob.cbSize = sizeof p; v.blob.pBlobData = reinterpret_cast<BYTE*>(&p);
    auto h = Make<Activation>(); if (!h) return E_OUTOFMEMORY;
    ComPtr<IActivateAudioInterfaceAsyncOperation> op;
    HRESULT hr = ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &v, h.Get(), &op);
    if (FAILED(hr)) return hr;
    if (WaitForSingleObject(h->done.get(), 5000) != WAIT_OBJECT_0) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (SUCCEEDED(h->result)) out = h->client;
    return h->result;
}

HRESULT CaptureNode::probeProcessLoopback() {
    ComPtr<IAudioClient> c; HRESULT hr = activateProcess(GetCurrentProcessId(), c);
    if (FAILED(hr)) return hr;
    const auto f = internalFormat();
    return c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 200000, 0, &f.Format, nullptr);
}

HRESULT CaptureNode::run() {
    ComPtr<IAudioClient> client; HRESULT hr; DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK;
    if (pid_) { hr = activateProcess(pid_, client); flags |= AUDCLNT_STREAMFLAGS_LOOPBACK; }
    else {
        ComPtr<IMMDeviceEnumerator> en; ComPtr<IMMDevice> dev;
        hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en));
        if (SUCCEEDED(hr)) hr = en->GetDevice(reinterpret_cast<LPCWSTR>(device_.utf16()), &dev);
        if (SUCCEEDED(hr)) hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client);
        flags |= AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;   // Windows converts from the real mix format
    }
    if (FAILED(hr)) return hr;
    const auto f = internalFormat();
    if (FAILED(hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 1000000, 0, &f.Format, nullptr))) return hr;
    Handle ev(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ComPtr<IAudioCaptureClient> cap;
    if (FAILED(hr = client->SetEventHandle(ev.get())) || FAILED(hr = client->GetService(IID_PPV_ARGS(&cap))) || FAILED(hr = client->Start())) return hr;
    state_ = NodeState::Running;

    LARGE_INTEGER qf; QueryPerformanceFrequency(&qf); const double qpf = double(qf.QuadPart);
    const HANDLE waits[] = {stop_.get(), ev.get()};
    while (WaitForMultipleObjects(2, waits, FALSE, 500) != WAIT_OBJECT_0) {
        UINT32 n = 0;
        while (SUCCEEDED(hr = cap->GetNextPacketSize(&n)) && n) {
            BYTE* data = nullptr; DWORD fl = 0; UINT64 stamp = 0;
            if ((hr = cap->GetBuffer(&data, &n, &fl, nullptr, &stamp)) != S_OK) break;
            const float* x = fl & AUDCLNT_BUFFERFLAGS_SILENT ? nullptr : reinterpret_cast<const float*>(data);
            { RcuList<MixInput>::Guard g(outputs); for (const auto& o : *g) o->ring.write(x, n); }
            if (x) meter.feed(x, n);
            if (fl & AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY) ++discontinuities_;
            if (LARGE_INTEGER q; !(fl & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR) && QueryPerformanceCounter(&q)) {
                const double age = double(q.QuadPart) * 1000.0 / qpf - double(stamp) / 10000.0;
                ageMs_ = ageMs_ + (age - ageMs_) * 0.05;
            }
            frames_ += n;
            cap->ReleaseBuffer(n);
        }
        if (FAILED(hr)) return hr;
    }
    client->Stop();
    return S_OK;
}
} // namespace ns

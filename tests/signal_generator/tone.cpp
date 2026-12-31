// Test tool. tone list | tone play <endpoint name part> <hz> <amplitude> <seconds> | tone measure <endpoint name part> <seconds> <hz>...
// tone noise <endpoint> <amplitude> <seconds> | tone latency <endpoint A> <seconds> <endpoint B>: delay of B against A
// "measure" records a playback endpoint via loopback, or a capture endpoint, and prints the amplitude per frequency.
#include "capture/capture_node.h"
#include "devices/virtual_cables.h"
#include "sessions/session_manager.h"
#include <cstdio>
#include <numbers>
#include <string>
using namespace ns;
// Records two endpoints with device timestamps and finds the delay by cross-correlation of a noise signal.
static int latency(DeviceManager& dm, const char* a, const char* b, double secs) {
    struct Rec { ComPtr<IAudioClient> c; ComPtr<IAudioCaptureClient> k; std::vector<float> x; UINT64 t0 = 0; } r[2]; const char* n[2] = {a, b}; const auto f = internalFormat();
    for (int i = 0; i < 2; ++i) { if (!strncmp(n[i], "pid:", 4)) { if (FAILED(CaptureNode::activateProcess(DWORD(atoi(n[i] + 4)), r[i].c)) || FAILED(r[i].c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 2000000, 0, &f.Format, nullptr))) return 5; r[i].c->GetService(IID_PPV_ARGS(&r[i].k)); r[i].c->Start(); continue; }
        const Endpoint* ep = nullptr; for (auto& e : dm.endpoints()) if (e.name.contains(QString::fromUtf8(n[i])) || e.id == QString::fromUtf8(n[i])) { ep = &e; break; } if (!ep) return 2;
        dm.device(ep->id)->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &r[i].c); if (FAILED(r[i].c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | (ep->capture ? 0 : AUDCLNT_STREAMFLAGS_LOOPBACK), 2000000, 0, &f.Format, nullptr))) return 3; r[i].c->GetService(IID_PPV_ARGS(&r[i].k)); r[i].c->Start(); }
    const ULONGLONG end = GetTickCount64() + ULONGLONG(secs * 1000);
    while (GetTickCount64() < end) { Sleep(5); for (auto& q : r) { UINT32 m = 0; while (SUCCEEDED(q.k->GetNextPacketSize(&m)) && m) { BYTE* p; DWORD g; UINT64 t; if (FAILED(q.k->GetBuffer(&p, &m, &g, nullptr, &t))) break; if (!q.t0) q.t0 = t; for (UINT32 j = 0; j < m; ++j) q.x.push_back(g & 2 ? 0 : reinterpret_cast<float*>(p)[2 * j]); q.k->ReleaseBuffer(m); } } }
    const double off = (double(r[1].t0) - double(r[0].t0)) / 1e7 * kRate;       // start of B relative to A in frames
    const int base = 24000, len = 4800, maxLag = 19200; double best = 0, energyA = 0, energyB = 0; int lag = 0;
    for (int d = 0; d < maxLag; ++d) { const auto s = ptrdiff_t(std::lround(base + d - off)); if (s < 0 || size_t(s + len) > r[1].x.size() || size_t(base + len) > r[0].x.size()) continue; double c = 0; for (int j = 0; j < len; j += 1) c += double(r[0].x[base + j]) * r[1].x[s + j]; if (c > best) { best = c; lag = d; } }
    { const auto s = ptrdiff_t(std::lround(base + lag - off)); for (int j = 0; j < len; ++j) { energyA += double(r[0].x[base + j]) * r[0].x[base + j]; energyB += double(r[1].x[s + j]) * r[1].x[s + j]; } }
    printf("{\"latency_ms\":%.2f,\"correlation\":%.3f}\n", lag * 1000.0 / kRate, energyA * energyB > 0 ? best / std::sqrt(energyA * energyB) : 0); return 0;
}
int main(int argc, char** argv) {
    ComInit com; DeviceManager dm([] {}); dm.refresh(); const std::string op = argc > 1 ? argv[1] : "";
    if (op == "list") {
        SessionManager sm([] {}); sm.refresh(dm);
        for (auto& e : dm.endpoints()) { int act = 0, n = 0; for (auto& s : sm.sessions()) if (s.endpointId == e.id) { ++n; act += s.active; }
            printf("%s\t%s\t%s\tsessions=%d active=%d%s\t%s\n", e.capture ? "CAP" : "REN", e.name.toUtf8().constData(), e.id.toUtf8().constData(), n, act, e.isDefault ? " DEFAULT" : "", e.instanceId.toUtf8().constData()); }
        return 0;
    }
    if (op == "cables") { for (const auto& v : virtualCables(dm.endpoints())) printf("%s -> %s\n", v.render.name.toUtf8().constData(), v.capture.name.toUtf8().constData()); return 0; }
    if (argc < 5) return 1;
    if (op == "caps") {       // engine periods per device (frames)
        for (auto& e : dm.endpoints()) { ComPtr<IAudioClient> c1; HRESULT ha = dm.device(e.id)->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &c1); ComPtr<IAudioClient3> c; if (SUCCEEDED(ha)) ha = c1.As(&c); WAVEFORMATEX* m = nullptr; if (SUCCEEDED(ha)) ha = c->GetMixFormat(&m); if (FAILED(ha)) { printf("%s failed %08lx\n", e.name.toUtf8().constData(), ha); continue; } UINT32 d = 0, f = 0, lo = 0, hi = 0; const HRESULT hr = c->GetSharedModeEnginePeriod(m, &d, &f, &lo, &hi);
            printf("%s %-46s %lu Hz %u ch %u bit  default=%u min=%u hr=%08lx\n", e.capture ? "CAP" : "REN", e.name.left(44).toUtf8().constData(), m->nSamplesPerSec, m->nChannels, m->wBitsPerSample, d, lo, hr);
            // caps <name> x x: also try to open that device with its shortest period (nothing is played)
            if (SUCCEEDED(hr) && lo < d && e.name.contains(QString::fromUtf8(argv[2]))) for (DWORD extra : {0ul, DWORD(AUDCLNT_STREAMFLAGS_NOPERSIST)}) { ComPtr<IAudioClient3> t; dm.device(e.id)->Activate(__uuidof(IAudioClient3), CLSCTX_ALL, nullptr, &t); UINT32 cur = 0, size = 0; WAVEFORMATEX* cf = nullptr; if (!t) continue; const HRESULT hi2 = t->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK | extra, lo, m, nullptr); t->GetCurrentSharedModeEnginePeriod(&cf, &cur); CoTaskMemFree(cf); t->GetBufferSize(&size); printf("    open flags+%lx: %08lx, engine period now %u, buffer %u, step %u\n", extra, hi2, cur, size, f); }
            CoTaskMemFree(m); }
        return 0;
    }
    if (op == "latency") return latency(dm, argv[2], argv[4], atof(argv[3]));
    const Endpoint* ep = nullptr; for (auto& e : dm.endpoints()) if (e.name.contains(QString::fromUtf8(argv[2])) || e.id == QString::fromUtf8(argv[2])) { ep = &e; break; }
    if (!ep) { fprintf(stderr, "endpoint not found\n"); return 2; }
    ComPtr<IAudioClient> c; dm.device(ep->id)->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &c); const auto f = internalFormat();
    const bool noise = op == "noise", play = op == "play" || noise; const double secs = atof(argv[noise ? 4 : play ? 5 : 3]);
    const DWORD fl = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | (!play && !ep->capture ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0);
    if (!c || FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, fl, 2000000, 0, &f.Format, nullptr))) return 3;
    const ULONGLONG end = GetTickCount64() + ULONGLONG(secs * 1000);
    if (play) {
        ComPtr<IAudioRenderClient> r; c->GetService(IID_PPV_ARGS(&r)); UINT32 size = 0; c->GetBufferSize(&size); double ph = 0; const double hz = atof(argv[3]), a = atof(argv[noise ? 3 : 4]); unsigned rnd = 12345; double lp = 0, lp2 = 0; bool on = false;
        while (GetTickCount64() < end) { UINT32 pad = 0; if (FAILED(c->GetCurrentPadding(&pad))) return 4; BYTE* b; const UINT32 n = size - pad;
            if (n && SUCCEEDED(r->GetBuffer(n, &b))) { auto* x = reinterpret_cast<float*>(b); for (UINT32 i = 0; i < n; ++i) { rnd = rnd * 1664525u + 1013904223u; lp += (double(rnd >> 8) / 8388608.0 - 1 - lp) * 0.06; lp2 += (lp - lp2) * 0.06; const float s = float(noise ? 4 * a * lp2 : a * std::sin(ph)); ph = std::fmod(ph + 2 * std::numbers::pi * hz / kRate, 2 * std::numbers::pi); x[2 * i] = s; x[2 * i + 1] = s / 2; } r->ReleaseBuffer(n, 0); }
            if (!on) { c->Start(); on = true; } Sleep(20); }
        c->Stop(); return 0;
    }
    ComPtr<IAudioCaptureClient> k; c->GetService(IID_PPV_ARGS(&k)); c->Start(); std::vector<float> l, r;
    while (GetTickCount64() < end) { Sleep(10); UINT32 n = 0; while (SUCCEEDED(k->GetNextPacketSize(&n)) && n) { BYTE* b; DWORD g; if (FAILED(k->GetBuffer(&b, &n, &g, nullptr, nullptr))) break; for (UINT32 i = 0; i < n; ++i) { l.push_back(g & 2 ? 0 : reinterpret_cast<float*>(b)[2 * i]); r.push_back(g & 2 ? 0 : reinterpret_cast<float*>(b)[2 * i + 1]); } k->ReleaseBuffer(n); } }
    printf("{\"frames\":%zu", l.size());
    for (int i = 4; i < argc; ++i) { const double w = 2 * std::numbers::pi * atof(argv[i]) / kRate; double v[2]; int q = 0;
        // Average over short windows (default 0.1 s). A long window would misread the tiny pitch change of the
        // clock drift compensation as a loss of level; dropouts lower the result with any window length.
        static const size_t W = getenv("TONE_WINDOW") ? size_t(atoi(getenv("TONE_WINDOW"))) : 4800;
        for (auto* x : {&l, &r}) {
            double sum = 0; int cnt = 0; for (size_t s = 0; s + W <= x->size(); s += W, ++cnt) { double re = 0, im = 0; for (size_t j = 0; j < W; ++j) { re += (*x)[s + j] * std::cos(w * double(j)); im += (*x)[s + j] * std::sin(w * double(j)); } sum += 2 * std::sqrt(re * re + im * im) / double(W); } v[q++] = cnt ? sum / cnt : 0; }
        printf(",\"%s\":[%.6f,%.6f]", argv[i], v[0], v[1]); }
    printf("}\n"); return 0;
}

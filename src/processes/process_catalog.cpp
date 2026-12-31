#include "process_catalog.h"
#include "routing/model.h"
#include "windows/com_util.h"
#include <tlhelp32.h>
#include <vector>

namespace ns {
static QString fileDescription(const QString& path) {
    const auto* w = reinterpret_cast<LPCWSTR>(path.utf16()); DWORD h = 0; const DWORD n = GetFileVersionInfoSizeW(w, &h);
    if (!n || n > (1u << 20)) return {};
    std::vector<BYTE> buf(n); if (!GetFileVersionInfoW(w, 0, n, buf.data())) return {};
    struct LC { WORD l, c; }* lc = nullptr; UINT cb = 0;
    if (!VerQueryValueW(buf.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&lc), &cb) || cb < sizeof(LC)) return {};
    const QString key = QStringLiteral("\\StringFileInfo\\%1%2\\FileDescription").arg(lc->l, 4, 16, QLatin1Char('0')).arg(lc->c, 4, 16, QLatin1Char('0'));
    wchar_t* s = nullptr; if (!VerQueryValueW(buf.data(), reinterpret_cast<LPCWSTR>(key.utf16()), reinterpret_cast<void**>(&s), &cb) || !cb) return {};
    return QString::fromWCharArray(s).trimmed().left(80);
}
void ProcessCatalog::refresh() {
    QHash<quint32, ProcInfo> next;
    const Handle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)); PROCESSENTRY32W pe{}; pe.dwSize = sizeof pe;
    DWORD mySession = 0; ProcessIdToSessionId(GetCurrentProcessId(), &mySession);
    if (snap && Process32FirstW(snap.get(), &pe)) do {
        ProcInfo p; p.pid = pe.th32ProcessID; p.parent = pe.th32ParentProcessID; p.exe = QString::fromWCharArray(pe.szExeFile);
        const Handle h(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p.pid));
        if (h) { FILETIME c{}, x{}, k{}, u{}; if (GetProcessTimes(h.get(), &c, &x, &k, &u)) p.start = (quint64(c.dwHighDateTime) << 32) | c.dwLowDateTime; }
        const auto old = procs_.constFind(p.pid);
        if (old != procs_.cend() && old->start == p.start && old->exe == p.exe) { const auto parent = p.parent; p = *old; p.parent = parent; p.window = p.fullscreen = false; }
        else {
            if (h) { std::vector<wchar_t> b(32768); DWORD n = DWORD(b.size()); if (QueryFullProcessImageNameW(h.get(), 0, b.data(), &n)) p.path = QString::fromWCharArray(b.data(), n); }
            DWORD sess = 0; const bool mine = ProcessIdToSessionId(p.pid, &sess) && sess == mySession;
            if (mine) {
                p.appId = p.path.isEmpty() ? QStringLiteral("exe:") + p.exe.toLower() : appIdFromPath(p.path);
                if (!p.path.isEmpty()) { if (!titles_.contains(p.path)) titles_[p.path] = fileDescription(p.path); p.title = titles_[p.path]; }
                if (p.title.isEmpty()) { p.title = p.exe; if (p.title.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive)) p.title.chop(4); }
            }
        }
        next.insert(p.pid, p);
    } while (Process32NextW(snap.get(), &pe));
    EnumWindows([](HWND w, LPARAM lp) -> BOOL {
        auto& m = *reinterpret_cast<QHash<quint32, ProcInfo>*>(lp);
        if (!IsWindowVisible(w) || GetWindow(w, GW_OWNER) || !GetWindowTextLengthW(w)) return TRUE;
        DWORD pid = 0; GetWindowThreadProcessId(w, &pid); const auto it = m.find(pid); if (it == m.end()) return TRUE;
        it->window = true; RECT r{}; MONITORINFO mi{}; mi.cbSize = sizeof mi;
        if (!IsIconic(w) && GetWindowRect(w, &r) && GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi) && EqualRect(&r, &mi.rcMonitor)) it->fullscreen = true;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&next));
    procs_.swap(next);
}
} // namespace ns

#include "route_resolver.h"
#include <QHash>
#include <QSet>

namespace ns {
RouteDecision resolveRoute(const QString& appId, GameVerdict verdict, bool safetyExcluded, const Settings& s) {
    RouteDecision d;
    if (safetyExcluded) { d.origin = RouteOrigin::SafetyExcluded; return d; }
    const Cable* gaming = s.gamingTarget();
    d.blacklisted = gaming && gaming->blacklist.contains(appId);
    if (const Rule* r = s.rule(appId)) {
        if (r->cableId.isEmpty() || s.cable(r->cableId)) { d.cableId = r->cableId; d.origin = RouteOrigin::Manual; return d; }
    }
    if (verdict == GameVerdict::Game && gaming && !d.blacklisted) { d.cableId = gaming->id; d.origin = RouteOrigin::AutoGaming; }
    return d;
}

bool isSafetyExcluded(const QString& exe) {
    static const QSet<QString> names{
        QStringLiteral("nuasync.exe"), QStringLiteral("nuasyncengine.exe"), QStringLiteral("nuasynchelper.exe"),
        QStringLiteral("system"), QStringLiteral("registry"), QStringLiteral("memory compression"), QStringLiteral("smss.exe"),
        QStringLiteral("csrss.exe"), QStringLiteral("wininit.exe"), QStringLiteral("winlogon.exe"), QStringLiteral("services.exe"),
        QStringLiteral("lsass.exe"), QStringLiteral("svchost.exe"), QStringLiteral("audiodg.exe"), QStringLiteral("dwm.exe"),
        QStringLiteral("fontdrvhost.exe"), QStringLiteral("[system process]")};
    return names.contains(exe.toLower());
}

QList<quint32> disjointRoots(const QList<ProcNode>& all, const QList<quint32>& wanted, const QList<quint32>& foreign, QList<quint32>* conflicts) {
    QHash<quint32, const ProcNode*> byPid;
    for (const auto& n : all) byPid.insert(n.pid, &n);
    // A parent id is only meaningful if that process is older than the child (pids are recycled).
    auto parentOf = [&](quint32 pid) -> quint32 {
        const auto* n = byPid.value(pid); if (!n) return 0;
        const auto* p = byPid.value(n->parent);
        return p && p->pid != pid && p->start <= n->start ? p->pid : 0;
    };
    const QSet<quint32> want(wanted.begin(), wanted.end());
    QSet<quint32> bad;
    for (quint32 f : foreign)
        for (quint32 p = f, hop = 0; p && hop < 64; p = parentOf(p), ++hop) if (want.contains(p)) bad.insert(p);
    QList<quint32> roots;
    for (quint32 w : want) {
        if (bad.contains(w) || !byPid.contains(w)) continue;
        bool covered = false;
        for (quint32 p = parentOf(w), hop = 0; p && hop < 64; p = parentOf(p), ++hop) if (want.contains(p) && !bad.contains(p)) { covered = true; break; }
        if (!covered) roots << w;
    }
    std::sort(roots.begin(), roots.end());
    if (conflicts) *conflicts = QList<quint32>(bad.begin(), bad.end());
    return roots;
}
} // namespace ns

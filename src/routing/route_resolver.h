#pragma once
#include "model.h"

namespace ns {
enum class GameVerdict { None, Suggested, Game, Excluded };
enum class RouteOrigin { Default, Manual, AutoGaming, SafetyExcluded };

struct RouteDecision {
    QString cableId;                 // empty: Windows default
    RouteOrigin origin = RouteOrigin::Default;
    bool blacklisted = false;        // auto assignment was prevented by the blacklist
};

// Pure rule evaluation: safety > (blacklist blocks auto) > manual > gaming automatic > default.
RouteDecision resolveRoute(const QString& appId, GameVerdict verdict, bool safetyExcluded, const Settings& s);

// Own processes and Windows system processes must never be captured.
bool isSafetyExcluded(const QString& exeName);

struct ProcNode { quint32 pid = 0, parent = 0; quint64 start = 0; QString appId; };

// Reduces `wanted` to disjoint process-tree roots. A pid whose tree contains a process of
// `foreign` (engine or a differently routed app) cannot be isolated and is returned in `conflicts`.
QList<quint32> disjointRoots(const QList<ProcNode>& all, const QList<quint32>& wanted, const QList<quint32>& foreign, QList<quint32>* conflicts);
} // namespace ns

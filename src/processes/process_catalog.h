#pragma once
#include <QHash>
#include <QString>

namespace ns {
struct ProcInfo { quint32 pid = 0, parent = 0; quint64 start = 0; QString exe, path, appId, title; bool window = false, fullscreen = false; };
class ProcessCatalog {
public:
    void refresh();
    const QHash<quint32, ProcInfo>& all() const { return procs_; }
    // Parent, only if it is older than the child (process ids are recycled).
    const ProcInfo* parentOf(const ProcInfo& p) const { auto it = procs_.constFind(p.parent); return it != procs_.cend() && it->pid != p.pid && it->start <= p.start ? &*it : nullptr; }
private:
    QHash<quint32, ProcInfo> procs_;
    QHash<QString, QString> titles_;      // path -> file description
};
} // namespace ns

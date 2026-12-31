#include "virtual_cables.h"
#include <QCollator>
#include <QRegularExpression>
#include <algorithm>

namespace ns {
// Name without the words that only tell the direction: "VBMatrix Out 2 (VB-Audio ...)" -> "vbmatrix 2"
static QString pairKey(const Endpoint& e) {
    static const QRegularExpression dir("\\b(in|out|input|output|speakers?|microphone|lautsprecher|mikrofon|eingang|ausgang|playback|recording|wiedergabe|aufnahme)\\b", QRegularExpression::UseUnicodePropertiesOption);
    QString n = e.name.toLower(); if (const auto i = n.indexOf(" ("); i > 0) n.truncate(i);
    return e.instanceId.toLower() + '|' + n.remove(dir).simplified();
}

QList<VirtualCable> virtualCables(const QList<Endpoint>& endpoints) {
    QHash<QString, QList<Endpoint>> ren, cap;
    for (const auto& e : endpoints)
        if (e.instanceId.startsWith("ROOT\\", Qt::CaseInsensitive) && !e.name.contains("NVIDIA Broadcast", Qt::CaseInsensitive))   // forwards the microphone, not a cable
            (e.capture ? cap : ren)[pairKey(e)] << e;
    QList<VirtualCable> r;
    for (auto it = ren.cbegin(); it != ren.cend(); ++it) if (it->size() == 1 && cap.value(it.key()).size() == 1) r << VirtualCable{it->first(), cap[it.key()].first()};
    QCollator c; c.setNumericMode(true); c.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(r.begin(), r.end(), [&](const VirtualCable& a, const VirtualCable& b) { return c.compare(a.render.name, b.render.name) < 0; });
    return r;
}
} // namespace ns

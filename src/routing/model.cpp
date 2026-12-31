#include "model.h"
#include <QCoreApplication>
#include <QRegularExpression>
#include <QUuid>

namespace ns {
Settings Settings::defaults() {
    Settings s;
    for (int i = 0; i < 3; ++i) {
        Cable c; c.id = QString::fromLatin1(kDefaultIds[i]); c.name = QString::fromLatin1(kDefaultNames[i]);
        c.isMaster = i == 2; c.enabled = i != 2;
        s.cables << c;
    }
    return s;
}

QJsonObject toJson(const Cable& c) {
    return {{"id", c.id}, {"name", c.name}, {"enabled", c.enabled}, {"isMaster", c.isMaster},
            {"renderId", c.renderId}, {"captureId", c.captureId}, {"gainDb", c.gainDb}, {"mute", c.mute}, {"monitor", c.monitor},
            {"monitorDevice", c.monitorDevice}, {"autoGaming", c.autoGaming}, {"blacklist", QJsonValue::fromVariant(c.blacklist)},
            {"masterSend", c.masterSend}, {"masterSendGainDb", c.masterSendGainDb}};
}
QJsonObject toJson(const Rule& r) {
    return {{"appId", r.appId}, {"displayName", r.displayName}, {"cableId", r.cableId}, {"gainDb", r.gainDb}, {"mute", r.mute}, {"backend", int(r.backend)}};
}

QString appIdFromPath(const QString& path) {
    QString p = path.trimmed().toLower();
    p.replace(QLatin1Char('/'), QLatin1Char('\\'));
    if (p.startsWith(QLatin1String("\\\\?\\"))) p.remove(0, 4);
    static const QRegularExpression pkg(QStringLiteral(R"(^.*\\windowsapps\\([^_\\]+)_[^_\\]*_[^_\\]*_[^_\\]*_([a-z0-9]+)\\(.+)$)"));
    if (const auto m = pkg.match(p); m.hasMatch())
        return QStringLiteral("pkg:%1_%2\\%3").arg(m.captured(1), m.captured(2), m.captured(3));
    static const QRegularExpression ver(QStringLiteral(R"(\\(?:app-|v)?\d+(?:\.\d+){1,3}(?=\\))"));
    p.replace(ver, QStringLiteral("\\*"));
    return p;
}

QString validateCableName(const QString& name, const Settings& s, const QString& ownId) {
    const auto text = [](const char* t) { return QCoreApplication::translate("Cable", t); };
    if (name.trimmed().isEmpty()) return text(QT_TRANSLATE_NOOP("Cable", "Der Name darf nicht leer sein."));
    if (name != name.trimmed()) return text(QT_TRANSLATE_NOOP("Cable", "Der Name darf nicht mit Leerzeichen beginnen oder enden."));
    if (name.size() > 32) return text(QT_TRANSLATE_NOOP("Cable", "Der Name darf höchstens 32 Zeichen lang sein."));
    for (QChar ch : name) if (!ch.isPrint() || QStringLiteral("\\/:*?\"<>|{}").contains(ch)) return text(QT_TRANSLATE_NOOP("Cable", "Der Name enthält unzulässige Zeichen."));
    for (const auto& c : s.cables) if (c.id != ownId && c.name.compare(name, Qt::CaseInsensitive) == 0) return text(QT_TRANSLATE_NOOP("Cable", "Ein Kabel mit diesem Namen existiert bereits."));
    return {};
}
} // namespace ns

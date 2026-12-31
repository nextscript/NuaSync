#include "settings_store.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <cmath>
#include <windows.h>

namespace ns {
namespace {
double num(const QVariant& v, double lo, double hi, double def) {
    bool ok = false; const double d = v.toDouble(&ok);
    return ok && std::isfinite(d) ? std::clamp(d, lo, hi) : def;
}
void write(QSettings& q, const Settings& s) {
    q.setValue("general/schemaVersion", Settings::kSchema);
    q.setValue("general/experimentalDirect", s.experimentalDirect);
    q.setValue("general/backgroundEngine", s.backgroundEngine);
    q.setValue("games/allow", s.gameAllow); q.setValue("games/deny", s.gameDeny);
    QStringList order;
    for (const auto& c : s.cables) {
        order << c.id; q.beginGroup("cable-" + c.id);
        q.setValue("name", c.name); q.setValue("enabled", c.enabled); q.setValue("master", c.isMaster);
        q.setValue("renderId", c.renderId); q.setValue("captureId", c.captureId);
        q.setValue("gainDb", c.gainDb); q.setValue("mute", c.mute); q.setValue("monitor", c.monitor); q.setValue("monitorDevice", c.monitorDevice);
        q.setValue("autoGaming", c.autoGaming); q.setValue("blacklist", c.blacklist);
        q.setValue("masterSend", c.masterSend); q.setValue("masterSendGainDb", c.masterSendGainDb); q.endGroup();
    }
    q.setValue("general/cables", order);
    for (const auto& r : s.rules) {
        q.beginGroup("rule-" + QString::fromLatin1(QCryptographicHash::hash(r.appId.toUtf8(), QCryptographicHash::Sha1).toHex()));
        q.setValue("appId", r.appId); q.setValue("displayName", r.displayName); q.setValue("cableId", r.cableId);
        q.setValue("gainDb", r.gainDb); q.setValue("mute", r.mute); q.setValue("backend", int(r.backend)); q.endGroup();
    }
}
} // namespace

bool SettingsStore::parse(const QString& file, Settings& out, QString* error) {
    auto fail = [&](const QString& m) { if (error) *error = m; return false; };
    if (!QFile::exists(file)) return fail(QStringLiteral("nicht vorhanden"));
    QSettings q(file, QSettings::IniFormat);
    if (q.status() != QSettings::NoError) return fail(QStringLiteral("Format ungültig"));
    bool ok = false; const int schema = q.value("general/schemaVersion").toInt(&ok);
    if (!ok || schema < 1) return fail(QStringLiteral("Schema-Version fehlt"));
    if (schema > Settings::kSchema) return fail(QStringLiteral("Schema-Version %1 ist neuer als dieses Programm").arg(schema));
    Settings s;
    s.experimentalDirect = q.value("general/experimentalDirect").toBool();
    s.backgroundEngine = q.value("general/backgroundEngine").toBool();
    s.gameAllow = q.value("games/allow").toStringList(); s.gameDeny = q.value("games/deny").toStringList();
    QSet<QString> ids; bool master = false, gaming = false;
    for (const QString& id : q.value("general/cables").toStringList()) {
        if (QUuid::fromString(id).isNull() || ids.contains(id)) continue;
        q.beginGroup("cable-" + id);
        Cable c; c.id = id; c.name = q.value("name").toString().trimmed().left(32);
        c.enabled = q.value("enabled", true).toBool(); c.isMaster = q.value("master").toBool();
        c.renderId = q.value("renderId").toString(); c.captureId = q.value("captureId").toString();
        c.gainDb = num(q.value("gainDb"), -60, 0, 0); c.mute = q.value("mute").toBool();
        c.monitor = q.value("monitor").toBool(); c.monitorDevice = q.value("monitorDevice").toString();
        c.autoGaming = q.value("autoGaming").toBool(); c.blacklist = q.value("blacklist").toStringList();
        c.masterSend = q.value("masterSend").toBool(); c.masterSendGainDb = num(q.value("masterSendGainDb"), -60, 12, 0);
        q.endGroup();
        if (!validateCableName(c.name, s).isEmpty()) continue;
        if (c.isMaster) { if (master) continue; master = true; c.autoGaming = c.masterSend = false; }
        if (c.autoGaming) { if (gaming) c.autoGaming = false; gaming = true; }       // exactly one gaming target
        ids << id; s.cables << c;
    }
    if (s.cables.isEmpty()) return fail(QStringLiteral("keine gültigen Kabel"));
    for (const QString& g : q.childGroups()) {
        if (!g.startsWith("rule-")) continue;
        q.beginGroup(g);
        Rule r; r.appId = q.value("appId").toString(); r.displayName = q.value("displayName").toString(); r.cableId = q.value("cableId").toString();
        r.gainDb = num(q.value("gainDb"), -60, 12, 0); r.mute = q.value("mute").toBool(); r.backend = Backend(std::clamp(q.value("backend").toInt(), 0, 2));
        q.endGroup();
        if (r.appId.isEmpty() || (!r.cableId.isEmpty() && !ids.contains(r.cableId)) || s.rule(r.appId)) continue;
        s.rules << r;
    }
    out = s;
    return true;
}

Settings SettingsStore::load(Source* source, QString* message) const {
    Settings s; QString e1, e2;
    if (parse(path_, s, &e1)) { if (source) *source = Source::Main; return s; }
    const bool existed = QFile::exists(path_);
    if (parse(path_ + ".bak", s, &e2)) {
        if (source) *source = Source::Backup;
        if (message) *message = QStringLiteral("Einstellungen beschädigt (%1), letzter gültiger Stand geladen.").arg(e1);
        return s;
    }
    if (source) *source = Source::Defaults;
    if (message && existed) *message = QStringLiteral("Einstellungen beschädigt (%1), Standardwerte geladen.").arg(e1);
    return Settings::defaults();
}

bool SettingsStore::save(const Settings& s, QString* error) const {
    auto fail = [&](const QString& m) { if (error) *error = m; return false; };
    QDir().mkpath(QFileInfo(path_).absolutePath());
    const QString tmp = path_ + ".tmp";
    QFile::remove(tmp);
    { QSettings q(tmp, QSettings::IniFormat); write(q, s); q.sync(); if (q.status() != QSettings::NoError) return fail(QStringLiteral("Schreiben fehlgeschlagen")); }
    Settings check; QString e;
    if (!parse(tmp, check, &e)) return fail(QStringLiteral("Validierung fehlgeschlagen: ") + e);
    const auto w = [](const QString& p) { return QDir::toNativeSeparators(p).toStdWString(); };
    Settings current;
    // Only a valid file may become the backup; a damaged one must not replace the last good state.
    const bool goodMain = parse(path_, current, nullptr);
    const BOOL ok = goodMain ? ReplaceFileW(w(path_).c_str(), w(tmp).c_str(), w(path_ + ".bak").c_str(), 0, nullptr, nullptr)
                             : MoveFileExW(w(tmp).c_str(), w(path_).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    return ok ? true : fail(QStringLiteral("Ersetzen fehlgeschlagen (Fehler %1)").arg(GetLastError()));
}

QString SettingsStore::defaultPath() {
    const QString app = QCoreApplication::applicationDirPath();
    if (QFile::exists(app + "/portable.txt")) return app + "/config/nuasync.ini";
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/NuaSync/nuasync.ini";
}
} // namespace ns

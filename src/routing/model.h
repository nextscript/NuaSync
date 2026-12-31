#pragma once
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace ns {

struct Cable {
    QString id, name;
    bool enabled = true, isMaster = false;
    QString renderId, captureId;              // endpoint pair of an installed virtual cable; empty: not connected
    double gainDb = 0;                        // -60 (= off) .. 0
    bool mute = false;
    bool monitor = false;
    QString monitorDevice;                    // empty: current Windows default device
    bool autoGaming = false;
    QStringList blacklist;                    // app ids
    bool masterSend = false;
    double masterSendGainDb = 0;
};

enum class Backend { Auto, Mirror, Direct };

struct Rule {
    QString appId, displayName;
    QString cableId;                          // empty: explicitly "Windows default"
    double gainDb = 0;
    bool mute = false;
    Backend backend = Backend::Auto;
};

struct Settings {
    static constexpr int kSchema = 1;
    QList<Cable> cables;
    QList<Rule> rules;
    QStringList gameAllow, gameDeny;          // app ids
    bool experimentalDirect = false;          // private Windows policy interface
    bool backgroundEngine = false;

    const Cable* cable(const QString& id) const { for (auto& c : cables) if (c.id == id) return &c; return nullptr; }
    Cable* cable(const QString& id) { for (auto& c : cables) if (c.id == id) return &c; return nullptr; }
    const Cable* master() const { for (auto& c : cables) if (c.isMaster) return &c; return nullptr; }
    const Rule* rule(const QString& app) const { for (auto& r : rules) if (r.appId == app) return &r; return nullptr; }
    Rule* rule(const QString& app) { for (auto& r : rules) if (r.appId == app) return &r; return nullptr; }
    const Cable* gamingTarget() const { for (auto& c : cables) if (c.autoGaming && c.enabled && !c.isMaster) return &c; return nullptr; }

    // Fixed ids: rules stay valid when the settings are reset to defaults.
    static constexpr const char* kDefaultIds[3] = {"6e756173-796e-4301-8000-00000000000a", "6e756173-796e-4301-8000-00000000000b", "6e756173-796e-4301-8000-0000000000ff"};
    static constexpr const char* kDefaultNames[3] = {"Kabel A", "Kabel B", "Master"};
    static Settings defaults();
};

QJsonObject toJson(const Cable&);
QJsonObject toJson(const Rule&);

// Stable identity of an application: normalised path. Version directories and package versions are
// replaced so that a rule survives updates. PIDs are never part of an identity.
QString appIdFromPath(const QString& path);

// Returns an empty string if valid, otherwise a message for the user.
QString validateCableName(const QString& name, const Settings& s, const QString& ownId = {});

} // namespace ns

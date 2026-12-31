#include "game_detector.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>

namespace ns {
namespace {
QString norm(QString p) {
    p = QDir::toNativeSeparators(QDir::cleanPath(QDir::fromNativeSeparators(p.trimmed()))).toLower();
    while (p.endsWith('\\')) p.chop(1);
    return p;
}
QString readText(const QString& f, qint64 max = 4 << 20) { QFile q(f); return q.open(QIODevice::ReadOnly) ? QString::fromUtf8(q.read(max)) : QString(); }
QString vdfValue(const QString& t, const QString& key) {
    const QRegularExpression re("^\\s*\"" + QRegularExpression::escape(key) + "\"\\s+\"((?:[^\"\\\\]|\\\\.)*)\"", QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    return re.match(t).captured(1).replace("\\\\", "\\").replace("\\\"", "\"");
}

class Steam : public IGameLibraryProvider {
public:
    QString name() const override { return "Steam"; }
    QList<GameInstall> scan() override {
        QList<GameInstall> r;
        const QString root = QSettings("HKEY_CURRENT_USER\\Software\\Valve\\Steam", QSettings::NativeFormat).value("SteamPath").toString();
        if (root.isEmpty()) return r;
        QStringList libs = parseSteamLibraryFolders(readText(root + "/steamapps/libraryfolders.vdf"));
        if (libs.isEmpty()) libs << root;
        for (const auto& lib : libs) {
            const QDir d(lib + "/steamapps");
            for (const auto& f : d.entryList({"appmanifest_*.acf"}, QDir::Files)) { GameInstall g; if (parseSteamManifest(readText(d.filePath(f)), lib, g)) r << g; }
        }
        return r;
    }
};
class Epic : public IGameLibraryProvider {
public:
    QString name() const override { return "Epic Games"; }
    QList<GameInstall> scan() override {
        QList<GameInstall> r;
        const QDir d(qEnvironmentVariable("ProgramData") + "/Epic/EpicGamesLauncher/Data/Manifests");
        for (const auto& f : d.entryList({"*.item"}, QDir::Files)) {
            QFile q(d.filePath(f)); GameInstall g;
            if (q.open(QIODevice::ReadOnly) && parseEpicManifest(q.read(4 << 20), g)) r << g;
        }
        return r;
    }
};
// Launchers that register the installation directory (and sometimes the exe) per game in the registry.
class RegistryProvider : public IGameLibraryProvider {
public:
    RegistryProvider(QString n, QString key, QString dir, QString exe, QString title)
        : name_(std::move(n)), key_(std::move(key)), dir_(std::move(dir)), exe_(std::move(exe)), title_(std::move(title)) {}
    QString name() const override { return name_; }
    QList<GameInstall> scan() override {
        QList<GameInstall> r;
        QSettings q(key_, QSettings::NativeFormat);
        for (const auto& id : q.childGroups()) {
            const QString dir = q.value(id + "/" + dir_).toString();
            if (dir.isEmpty()) continue;
            GameInstall g{name_, id, title_.isEmpty() ? id : q.value(id + "/" + title_, id).toString(), norm(dir), {}};
            if (!exe_.isEmpty()) { const QString e = q.value(id + "/" + exe_).toString(); if (!e.isEmpty()) g.exe = norm(QDir::isAbsolutePath(e) ? e : dir + "/" + e); }
            r << g;
        }
        return r;
    }
private:
    QString name_, key_, dir_, exe_, title_;
};
// Battle.net games are ordinary uninstall entries of the publisher.
class BattleNet : public IGameLibraryProvider {
public:
    QString name() const override { return "Battle.net"; }
    QList<GameInstall> scan() override {
        QList<GameInstall> r;
        QSettings q("HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall", QSettings::NativeFormat);
        for (const auto& id : q.childGroups()) {
            if (!q.value(id + "/Publisher").toString().contains("Blizzard Entertainment")) continue;
            const QString dir = q.value(id + "/InstallLocation").toString(), title = q.value(id + "/DisplayName").toString();
            if (!dir.isEmpty() && title != "Battle.net") r << GameInstall{name(), id, title, norm(dir), {}};
        }
        return r;
    }
};
} // namespace

QStringList parseSteamLibraryFolders(const QString& vdf) {
    static const QRegularExpression re("^\\s*\"path\"\\s+\"((?:[^\"\\\\]|\\\\.)*)\"", QRegularExpression::MultilineOption);
    QStringList r;
    for (auto it = re.globalMatch(vdf); it.hasNext();) r << it.next().captured(1).replace("\\\\", "\\");
    return r;
}
bool parseSteamManifest(const QString& acf, const QString& library, GameInstall& g) {
    const QString id = vdfValue(acf, "appid"), dir = vdfValue(acf, "installdir");
    if (id.isEmpty() || dir.isEmpty() || dir.contains("..")) return false;
    if (id == "228980") return false;                           // Steamworks redistributables
    g = {"Steam", id, vdfValue(acf, "name"), norm(library + "/steamapps/common/" + dir), {}};
    return true;
}
bool parseEpicManifest(const QByteArray& json, GameInstall& g) {
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    const QString dir = o["InstallLocation"].toString(), exe = o["LaunchExecutable"].toString();
    if (dir.isEmpty()) return false;
    if (const auto c = o["AppCategories"]; c.isArray() && !c.toVariant().toStringList().contains("games")) return false;
    g = {"Epic Games", o["AppName"].toString(), o["DisplayName"].toString(), norm(dir), exe.isEmpty() ? QString() : norm(dir + "/" + exe)};
    return true;
}

std::vector<std::unique_ptr<IGameLibraryProvider>> systemGameProviders() {
    std::vector<std::unique_ptr<IGameLibraryProvider>> v;
    const QString lm = "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\";
    v.push_back(std::make_unique<Steam>());
    v.push_back(std::make_unique<Epic>());
    v.push_back(std::make_unique<RegistryProvider>("GOG", lm + "GOG.com\\Games", "path", "exe", "gameName"));
    v.push_back(std::make_unique<RegistryProvider>("Ubisoft Connect", lm + "Ubisoft\\Launcher\\Installs", "InstallDir", "", ""));
    v.push_back(std::make_unique<RegistryProvider>("EA", lm + "EA Games", "Install Dir", "", "DisplayName"));
    v.push_back(std::make_unique<BattleNet>());
    return v;
}

bool GameDetector::isLauncherExe(const QString& exe) {
    static const QSet<QString> l{"steam.exe", "steamwebhelper.exe", "epicgameslauncher.exe", "epicwebhelper.exe", "galaxyclient.exe", "eadesktop.exe",
        "ealauncher.exe", "origin.exe", "battle.net.exe", "upc.exe", "ubisoftconnect.exe", "ubisoftgamelauncher.exe", "playnite.desktopapp.exe"};
    return l.contains(exe.toLower());
}
bool GameDetector::isHelperExe(const QString& exe) {
    static const QRegularExpression re(QStringLiteral(
        "^(unins.*|.*setup.*|.*install.*|.*crash.*|.*report.*|vc_?redist.*|dxsetup|dotnet.*|.*updat.*|.*patcher.*|.*launcher.*|"
        ".*easyanticheat.*|start_protected_game|beservice.*|.*_be|.*battleye.*|.*anticheat.*|.*webhelper.*|.*cefprocess.*|.*overlay.*|.*subprocess.*)\\.exe$"),
        QRegularExpression::CaseInsensitiveOption);
    return isLauncherExe(exe) || re.match(exe).hasMatch();
}

GameResult GameDetector::classify(const ProcessFacts& p, const Settings& s) const {
    const QString path = norm(p.path), exe = path.mid(path.lastIndexOf('\\') + 1);
    if (s.gameDeny.contains(p.appId)) return {GameVerdict::Excluded, 0, "Manuell als „kein Spiel“ markiert", {}};
    if (s.gameAllow.contains(p.appId)) return {GameVerdict::Game, 100, "Manuell als Spiel markiert", {}};
    if (path.isEmpty()) return {};

    const GameInstall* hit = nullptr;
    for (const auto& g : installs_)
        if (!g.dir.isEmpty() && path.startsWith(g.dir + '\\') && (!hit || g.dir.size() > hit->dir.size())) hit = &g;
    if (isHelperExe(exe)) return {hit || isLauncherExe(exe) ? GameVerdict::Excluded : GameVerdict::None, 0, hit || isLauncherExe(exe) ? "Launcher/Hilfsprogramm" : "", {}};
    if (!hit) return {};                                        // fullscreen alone never makes a game

    int score = 50; QString why = QString("Installationsordner von %1 (ID %2)").arg(hit->provider, hit->id);
    if (!hit->exe.isEmpty() && hit->exe == path) { score = 95; why = QString("Spieldatei laut %1 (ID %2)").arg(hit->provider, hit->id); }
    else {
        for (const auto& par : p.parentExeNames)
            if (isLauncherExe(par)) { score = 85; why += ", gestartet durch " + par; break; }
        if (p.fullscreen) { score = std::min(100, score + 10); why += ", Vollbild"; }
    }
    return {score >= kAuto ? GameVerdict::Game : score >= kSuggest ? GameVerdict::Suggested : GameVerdict::None, score, why, hit->name};
}
} // namespace ns

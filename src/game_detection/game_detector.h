#pragma once
#include "routing/route_resolver.h"
#include <memory>
#include <vector>

namespace ns {
struct GameInstall {
    QString provider, id, name;
    QString dir;                 // normalised, without trailing separator
    QString exe;                 // normalised full path if the launcher documents it, otherwise empty
};

class IGameLibraryProvider {
public:
    virtual ~IGameLibraryProvider() = default;
    virtual QString name() const = 0;
    virtual QList<GameInstall> scan() = 0;
};

// Parsers are separated from the file system so that fixtures can prove the formats.
QStringList parseSteamLibraryFolders(const QString& vdf);
bool parseSteamManifest(const QString& acf, const QString& library, GameInstall& out);
bool parseEpicManifest(const QByteArray& json, GameInstall& out);

std::vector<std::unique_ptr<IGameLibraryProvider>> systemGameProviders();

struct ProcessFacts {
    QString path;
    QString appId;
    QStringList parentExeNames;  // nearest parent first, lower case
    bool visibleWindow = false, fullscreen = false;
};

struct GameResult { GameVerdict verdict = GameVerdict::None; int score = 0; QString reason, title; };

class GameDetector {
public:
    void setInstalls(QList<GameInstall> l) { installs_ = std::move(l); }
    const QList<GameInstall>& installs() const { return installs_; }
    GameResult classify(const ProcessFacts& p, const Settings& s) const;
    static bool isHelperExe(const QString& exeName);       // launcher, updater, crash reporter, anti-cheat ...
    static bool isLauncherExe(const QString& exeName);
    static constexpr int kAuto = 85, kSuggest = 50;
private:
    QList<GameInstall> installs_;
};
} // namespace ns

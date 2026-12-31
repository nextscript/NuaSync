#include "game_detection/game_detector.h"
#include "settings/settings_store.h"
#include <QFile>
#include <QTemporaryDir>
#include <gtest/gtest.h>
using namespace ns;

static Settings two() { Settings s = Settings::defaults(); for (auto& c : s.cables) c.enabled = true; s.cables[0].name = "Gaming"; s.cables[1].name = "Kommunikation"; return s; }
static QByteArray fx(const char* n) { QFile f(QString(FIXTURES) + "/" + n); EXPECT_TRUE(f.open(QIODevice::ReadOnly)); return f.readAll(); }

TEST(AppId, SurvivesUpdatesAndIgnoresCase) {
    EXPECT_EQ(appIdFromPath("C:/Users/x/AppData/Local/Discord/app-1.0.9013/Discord.exe"), appIdFromPath("c:\\users\\X\\appdata\\local\\discord\\app-1.0.9100\\discord.exe"));
    EXPECT_EQ(appIdFromPath("C:\\Program Files\\WindowsApps\\SpotifyAB.SpotifyMusic_1.2.3.0_x64__zpdnekdrzrea0\\Spotify.exe"), QString("pkg:spotifyab.spotifymusic_zpdnekdrzrea0\\spotify.exe"));
    EXPECT_NE(appIdFromPath("C:\\a\\x.exe"), appIdFromPath("C:\\b\\x.exe"));
}
TEST(Resolver, Precedence) {     // G01-G03, rules 1-5
    Settings s = two(); const QString g = s.cables[0].id, k = s.cables[1].id;
    EXPECT_EQ(resolveRoute("a", GameVerdict::Game, false, s).cableId, QString());
    s.cables[0].autoGaming = true;
    EXPECT_EQ(resolveRoute("a", GameVerdict::Game, false, s).cableId, g);
    EXPECT_EQ(resolveRoute("a", GameVerdict::Suggested, false, s).cableId, QString());
    s.cables[0].blacklist << "a"; auto d = resolveRoute("a", GameVerdict::Game, false, s); EXPECT_TRUE(d.blacklisted); EXPECT_TRUE(d.cableId.isEmpty());
    s.rules << Rule{"a", "A", k}; EXPECT_EQ(resolveRoute("a", GameVerdict::Game, false, s).cableId, k);
    EXPECT_EQ(resolveRoute("a", GameVerdict::Game, true, s).origin, RouteOrigin::SafetyExcluded);
    s.rules[0] = Rule{"b", "B", {}}; d = resolveRoute("b", GameVerdict::Game, false, s); EXPECT_EQ(d.origin, RouteOrigin::Manual); EXPECT_TRUE(d.cableId.isEmpty());
}
TEST(Resolver, DisjointTreesAndRecycledPids) {   // P02, P03
    const QList<ProcNode> p{{10, 1, 100, "chrome"}, {11, 10, 110, "chrome"}, {12, 11, 120, "chrome"}, {20, 1, 100, "steam"}, {21, 20, 130, "game"}, {30, 40, 50, "old"}, {40, 1, 500, "new"}};
    QList<quint32> bad;
    EXPECT_EQ(disjointRoots(p, {10, 11, 12}, {}, &bad), QList<quint32>{10}); EXPECT_TRUE(bad.isEmpty());
    EXPECT_TRUE(disjointRoots(p, {20}, {21}, &bad).isEmpty()); EXPECT_EQ(bad, QList<quint32>{20});       // launcher tree would contain the game
    EXPECT_EQ(disjointRoots(p, {40}, {30}, &bad), QList<quint32>{40});                                    // pid 40 is younger than its "child"
    EXPECT_TRUE(disjointRoots(p, {99}, {}, &bad).isEmpty());
}
TEST(Resolver, OwnAndSystemProcessesAreExcluded) { EXPECT_TRUE(isSafetyExcluded("NuaSyncEngine.exe")); EXPECT_TRUE(isSafetyExcluded("audiodg.exe")); EXPECT_FALSE(isSafetyExcluded("firefox.exe")); }

struct Games : testing::Test {
    GameDetector d; Settings s = Settings::defaults();
    void SetUp() override {
        const auto libs = parseSteamLibraryFolders(fx("steam/libraryfolders.vdf")); ASSERT_EQ(libs, (QStringList{"C:\\Program Files (x86)\\Steam", "G:\\SteamLibrary"}));
        GameInstall a, b; ASSERT_TRUE(parseSteamManifest(fx("steam/appmanifest_1000.acf"), libs[1], a)); ASSERT_TRUE(parseEpicManifest(fx("epic/fixture.item"), b));
        EXPECT_EQ(a.dir, QString("g:\\steamlibrary\\steamapps\\common\\fixture game")); EXPECT_EQ(b.exe, QString("d:\\epic\\fixture\\binaries\\win64\\fixture.exe")); d.setInstalls({a, b});
    }
    GameResult run(const QString& p, QStringList par = {}, bool fs = false) { return d.classify({p, appIdFromPath(p), par, true, fs}, s); }
    const QString steamGame = "G:\\SteamLibrary\\steamapps\\common\\Fixture Game\\game.exe";
};
TEST_F(Games, Scores) {
    EXPECT_EQ(run("D:\\Epic\\Fixture\\Binaries\\Win64\\Fixture.exe").score, 95);
    EXPECT_EQ(run(steamGame, {"steam.exe"}).verdict, GameVerdict::Game); EXPECT_EQ(run(steamGame, {"steam.exe"}).score, 85);
    EXPECT_EQ(run(steamGame).verdict, GameVerdict::Suggested); EXPECT_EQ(run(steamGame, {}, true).score, 60);
}
TEST_F(Games, LauncherUpdaterAndFullscreenBrowserAreNotGames) {     // G04
    EXPECT_EQ(run("C:\\Program Files (x86)\\Steam\\steam.exe").verdict, GameVerdict::Excluded);
    for (const char* e : {"unins000.exe", "CrashReporter.exe", "EasyAntiCheat.exe", "GameLauncher.exe", "vcredist_x64.exe", "start_protected_game.exe"})
        EXPECT_EQ(run("G:\\SteamLibrary\\steamapps\\common\\Fixture Game\\" + QString(e), {"steam.exe"}).verdict, GameVerdict::Excluded) << e;
    EXPECT_EQ(run("C:\\Program Files\\Mozilla Firefox\\firefox.exe", {"explorer.exe"}, true).verdict, GameVerdict::None);
    EXPECT_EQ(run("G:\\SteamLibrary\\steamapps\\common\\Fixture Game 2\\x.exe", {"steam.exe"}).verdict, GameVerdict::None);      // prefix is not the folder
}
TEST_F(Games, ManualMark) {      // G05
    const QString p = "E:\\indie\\cool.exe"; EXPECT_EQ(run(p).verdict, GameVerdict::None); s.gameAllow << appIdFromPath(p); EXPECT_EQ(run(p).score, 100);
    s.gameDeny << appIdFromPath(p); EXPECT_EQ(run(p).verdict, GameVerdict::Excluded);
}
TEST(Steam, RejectsPathTraversal) { GameInstall g; EXPECT_FALSE(parseSteamManifest("\"appid\" \"1\"\n\"installdir\" \"..\\\\..\\\\windows\"", "C:\\", g)); }

struct Store : testing::Test { QTemporaryDir t; QString f = t.filePath("ä b/nuasync.ini"); void put(const QByteArray& b) { QFile q(f); ASSERT_TRUE(q.open(QIODevice::WriteOnly)); q.write(b); } };
TEST_F(Store, RoundTrip) {
    Settings s = two(); s.cables[0].blacklist << "c:\\a, b\\ü;x.exe"; s.cables[0].gainDb = -6.5; s.rules << Rule{"c:\\x\\y.exe", "Ünï", s.cables[1].id, 3, true, Backend::Direct}; s.gameAllow << "g";
    QString e; ASSERT_TRUE(SettingsStore(f).save(s, &e)) << e.toStdString(); const Settings r = SettingsStore(f).load();
    ASSERT_EQ(r.cables.size(), s.cables.size()); for (int i = 0; i < r.cables.size(); ++i) EXPECT_EQ(toJson(r.cables[i]), toJson(s.cables[i]));
    ASSERT_EQ(r.rules.size(), 1); EXPECT_EQ(toJson(r.rules[0]), toJson(s.rules[0])); EXPECT_EQ(r.gameAllow, s.gameAllow);
}
TEST_F(Store, DamagedFileFallsBackToLastGoodState) {   // S01
    SettingsStore st(f); Settings s = two(); ASSERT_TRUE(st.save(s)); s.cables[0].name = "Neu"; ASSERT_TRUE(st.save(s));
    put("\x00\xff garbage"); SettingsStore::Source src; QString m; Settings r = st.load(&src, &m); EXPECT_EQ(src, SettingsStore::Source::Backup); EXPECT_EQ(r.cables[0].name, QString("Gaming")); EXPECT_FALSE(m.isEmpty());
    ASSERT_TRUE(st.save(r)); EXPECT_TRUE(QFile::exists(f + ".bak"));
    put("[general]\nschemaVersion=99\n"); QFile::remove(f + ".bak"); st.load(&src); EXPECT_EQ(src, SettingsStore::Source::Defaults);
}
TEST_F(Store, SanitisesValues) {
    SettingsStore st(f); Settings s = two(); ASSERT_TRUE(st.save(s)); QFile q(f); ASSERT_TRUE(q.open(QIODevice::ReadOnly)); QByteArray b = q.readAll(); q.close();
    b.replace("gainDb=0", "gainDb=9999").replace("autoGaming=false", "autoGaming=true"); put(b); const Settings r = st.load();
    int gaming = 0; for (auto& c : r.cables) { EXPECT_LE(c.gainDb, 0); gaming += c.autoGaming; } EXPECT_EQ(gaming, 1);      // G06
}
TEST(CableName, Validation) {
    const Settings s = two(); EXPECT_TRUE(validateCableName("Musik", s).isEmpty()); for (const QString& n : {QString(), QString("  "), QString(" x"), QString("gaming"), QString("a\\b"), QString(40, 'x')}) EXPECT_FALSE(validateCableName(n, s).isEmpty());
    EXPECT_TRUE(validateCableName("Gaming", s, s.cables[0].id).isEmpty());
}

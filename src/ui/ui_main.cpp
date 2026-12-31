#include "main_window.h"
#include "language.h"
#include "settings/settings_store.h"
#include "theme.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QStyleHints>
#include <functional>
#include <memory>
#include <windows.h>

int main(int argc, char** argv) {
    QApplication app(argc, argv); app.setApplicationName("NuaSync"); app.setApplicationVersion(NUASYNC_VERSION); app.setQuitOnLastWindowClosed(false);
    QCommandLineParser p; p.addHelpOption(); p.addVersionOption(); p.addOption({"tray", "Im Infobereich starten"}); p.addOption({"quit", "Laufendes NuaSync samt Engine beenden (Setup)"}); p.addOption({"config", "Pfad der Einstellungsdatei", "datei"}); p.addOption({"pipe", "Name der Pipe (Tests)", "name"}); p.process(app);
    const QString pipe = p.isSet("pipe") ? p.value("pipe") : ns::ipcServerName(), cfg = p.value("config");
    const QString quitName = "Local\\NuaSync.Quit." + pipe;
    if (p.isSet("quit")) {
        if (const HANDLE q = OpenEventW(EVENT_MODIFY_STATE, FALSE, reinterpret_cast<LPCWSTR>(quitName.utf16()))) { SetEvent(q); CloseHandle(q); }
        ns::IpcClient c; QObject::connect(&c, &ns::IpcClient::connected, [&] { c.send({{"cmd", "shutdown"}}); });
        const QString lock = "Local\\" + pipe; QTimer t; int left = 40;
        QObject::connect(&t, &QTimer::timeout, [&] { const HANDLE m = OpenMutexW(SYNCHRONIZE, FALSE, reinterpret_cast<LPCWSTR>(lock.utf16())); if (m) CloseHandle(m); if (!m || --left <= 0) { app.exit(m ? 1 : 0); return; } c.connectTo(pipe); });
        t.start(150); return app.exec();
    }
    // Second start: bring the running window to the front instead of opening another one.
    const QString show = "Local\\NuaSync.Show." + pipe; const HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, reinterpret_cast<LPCWSTR>(show.utf16())); if (!ev) return 1; if (GetLastError() == ERROR_ALREADY_EXISTS) { AllowSetForegroundWindow(ASFW_ANY); SetEvent(ev); return 0; }
    QSettings prefs(QFileInfo(cfg.isEmpty() ? ns::SettingsStore::defaultPath() : cfg).absolutePath() + "/ui.ini", QSettings::IniFormat);
    ns::ui::installLanguage(ns::ui::currentLanguage(prefs));
    ns::ui::applyTheme(prefs.value("theme", "dark").toString()); QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &app, [&] { if (prefs.value("theme", "dark") == "system") ns::ui::applyTheme("system"); });
    ns::ui::EngineLink link(pipe, cfg); std::unique_ptr<ns::ui::MainWindow> w; std::function<void()> build;
    build = [&] { w = std::make_unique<ns::ui::MainWindow>(&link, &prefs); QObject::connect(w.get(), &ns::ui::MainWindow::languageChanged, &app, [&] { ns::ui::installLanguage(ns::ui::currentLanguage(prefs)); ns::ui::applyTheme(prefs.value("theme", "dark").toString()); w.reset(); build(); w->showSettings(); w->show(); }, Qt::QueuedConnection); };
    build(); if (!p.isSet("tray") || !prefs.value("tray", false).toBool()) w->show(); else w->hide();
    QObject::connect(&link, &ns::ui::EngineLink::stateChanged, &app, [&] { ns::ui::localizeCableNames(&link, &prefs, ns::ui::currentLanguage(prefs)); });
    const HANDLE qe = CreateEventW(nullptr, FALSE, FALSE, reinterpret_cast<LPCWSTR>(quitName.utf16()));
    QTimer poll; poll.setInterval(300); QObject::connect(&poll, &QTimer::timeout, [&] { if (qe && WaitForSingleObject(qe, 0) == WAIT_OBJECT_0) w->quit(); }); QObject::connect(&poll, &QTimer::timeout, [&] { if (WaitForSingleObject(ev, 0) == WAIT_OBJECT_0) w->showUp(); }); poll.start(); link.begin(); return app.exec();
}

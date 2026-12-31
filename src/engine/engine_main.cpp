#include "controller.h"
#include "ipc/ipc.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <cstdio>

int main(int argc, char** argv) {
    ns::ComInit com;
    QCoreApplication app(argc, argv); app.setApplicationName("NuaSyncEngine"); app.setApplicationVersion(NUASYNC_VERSION);
    QCommandLineParser p; p.addHelpOption(); p.addVersionOption();
    p.addOption({"config", "Pfad der Einstellungsdatei", "datei"}); p.addOption({"pipe", "Name der Pipe (Tests)", "name"});
    p.process(app);
    const QString name = p.isSet("pipe") ? p.value("pipe") : ns::ipcServerName();
    // One engine per user session: two engines would feed every cable twice.
    const ns::Handle mutex(CreateMutexW(nullptr, TRUE, reinterpret_cast<LPCWSTR>(("Local\\" + name).utf16())));
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) { fprintf(stderr, "Die Engine laeuft bereits.\n"); return 3; }

    ns::Controller ctl(p.isSet("config") ? p.value("config") : ns::SettingsStore::defaultPath());
    ns::IpcServer srv([&](const QJsonObject& m) { return ctl.handle(m); }); QString e;
    if (!srv.listen(name, &e)) { fprintf(stderr, "Pipe: %s\n", qPrintable(e)); return 2; }
    QTimer meters, orphan; meters.setInterval(45); orphan.setSingleShot(true); orphan.setInterval(15000);
    QObject::connect(&meters, &QTimer::timeout, [&] { srv.broadcast(ctl.meters()); });
    QObject::connect(&ctl, &ns::Controller::changed, [&] { if (srv.clients()) srv.broadcast(ctl.state()); });
    QObject::connect(&ctl, &ns::Controller::quitRequested, &app, &QCoreApplication::quit);
    QObject::connect(&srv, &ns::IpcServer::clientReady, [&] { orphan.stop(); meters.start(); srv.broadcast(ctl.state()); });
    // Without background mode the engine ends when the UI is gone (also after a UI crash).
    QObject::connect(&srv, &ns::IpcServer::lastClientGone, [&] { meters.stop(); if (!ctl.background()) orphan.start(); });
    QObject::connect(&orphan, &QTimer::timeout, &app, [&] { if (!srv.clients() && !ctl.background()) app.quit(); });
    if (!ctl.background()) orphan.start();
    return app.exec();
}

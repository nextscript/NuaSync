#include "engine_link.h"
#include "language.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QWidget>

namespace ns::ui {
EngineLink::EngineLink(QString pipe, QString config, QObject* p) : QObject(p), pipe_(std::move(pipe)), config_(std::move(config)) {
    retry_.setInterval(250); connect(&retry_, &QTimer::timeout, this, &EngineLink::tryConnect);
    connect(&client_, &IpcClient::connected, this, [this] { retry_.stop(); attempts_ = 0; Q_EMIT onlineChanged(true); });
    connect(&client_, &IpcClient::disconnected, this, [this] { if (closing_) return; Q_EMIT onlineChanged(false); attempts_ = 0; retry_.start(); });
    connect(&client_, &IpcClient::message, this, [this](const QJsonObject& m) {
        if (m["type"] == "state") { state_ = m; Q_EMIT stateChanged(); } else if (m["type"] == "meters") Q_EMIT metersChanged(m["a"].toObject(), m["c"].toObject()); });
}
void EngineLink::begin() { retry_.start(); tryConnect(); }
void EngineLink::tryConnect() {
    if (client_.ready() || closing_) return;
    client_.connectTo(pipe_);
    if (++attempts_ % 20 != 2) return;                                          // not running: start it, retry every 5 s
    const qint64 now = QDateTime::currentMSecsSinceEpoch(); starts_.removeIf([&](qint64 t) { return now - t > 60000; });
    if (starts_.size() >= 4) { retry_.stop(); Q_EMIT engineFailed(tr("Die Audio-Engine startet wiederholt nicht. Details unter Diagnose.")); return; }
    starts_ << now; QStringList a; if (pipe_ != ipcServerName()) a << "--pipe" << pipe_; if (!config_.isEmpty()) a << "--config" << config_;
    if (!QProcess::startDetached(QCoreApplication::applicationDirPath() + "/NuaSyncEngine.exe", a)) Q_EMIT engineFailed(tr("NuaSyncEngine.exe konnte nicht gestartet werden."));
}
void EngineLink::shutdownEngine() { closing_ = true; retry_.stop(); if (client_.ready()) client_.send({{"cmd", "shutdown"}}); }
QJsonObject EngineLink::cable(const QString& id) const { for (const auto& v : state_["cables"].toArray()) if (v.toObject()["id"] == id) return v.toObject(); return {}; }
QJsonObject EngineLink::app(const QString& id) const { for (const auto& v : state_["apps"].toArray()) if (v.toObject()["id"] == id) return v.toObject(); return {}; }
QString EngineLink::errorText(const QJsonObject& r) {
    const QString c = r["code"].toString();
    if (c == "disconnected") return tr("Keine Verbindung zur Audio-Engine.");
    if (c == "notRouted") return tr("Die Lautstärke gilt für die Kopie im Kabel. Weise das Programm zuerst einem Kabel zu.");
    if (c == "limit") return tr("Höchstens 16 Kabel sind möglich.");
    if (c == "endpoint") return tr("Bitte einen Wiedergabe- und einen Aufnahme-Endpunkt wählen.");
    if (c == "feedback") return tr("Diese Auswahl würde eine Rückkopplung oder doppelte Nutzung eines Endpunkts verursachen.");
    return engineText(r["error"].toString());
}
void EngineLink::request(QWidget* parent, QJsonObject cmd, std::function<void(const QJsonObject&)> ok) {
    client_.send(std::move(cmd), [p = QPointer<QWidget>(parent), ok](const QJsonObject& r) { if (r["ok"].toBool()) { if (ok) ok(r); } else if (p) QMessageBox::warning(p, "NuaSync", errorText(r)); });
}
} // namespace ns::ui

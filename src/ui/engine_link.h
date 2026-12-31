#pragma once
#include "ipc/ipc.h"
#include <QJsonArray>
#include <QTimer>
namespace ns::ui {
// Connection to NuaSyncEngine.exe: starts it, reconnects after a crash and keeps the last state.
class EngineLink : public QObject {
    Q_OBJECT
public:
    EngineLink(QString pipe, QString config, QObject* parent = nullptr);
    void begin();
    void shutdownEngine();                       // explicit user wish: stops audio
    bool online() const { return client_.ready(); }
    const QJsonObject& state() const { return state_; }
    QJsonObject cable(const QString& id) const;
    QJsonObject app(const QString& id) const;
    void send(QJsonObject cmd, IpcClient::Reply r = {}) { client_.send(std::move(cmd), std::move(r)); }
    // Sends and shows errors in a message box.
    void request(QWidget* parent, QJsonObject cmd, std::function<void(const QJsonObject&)> ok = {});
    static QString errorText(const QJsonObject& reply);
Q_SIGNALS:
    void stateChanged();
    void metersChanged(const QJsonObject& apps, const QJsonObject& cables);
    void onlineChanged(bool);
    void engineFailed(const QString& text);
private:
    void tryConnect();
    IpcClient client_; QString pipe_, config_; QJsonObject state_; QTimer retry_; int attempts_ = 0; bool closing_ = false; QList<qint64> starts_;
};
} // namespace ns::ui

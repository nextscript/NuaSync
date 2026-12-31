#pragma once
#include <QHash>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QObject>
#include <functional>

namespace ns {
constexpr int kIpcVersion = 1;
constexpr quint32 kIpcMaxMessage = 1u << 20;

QString ipcServerName();                                   // per user (SID) and session
QByteArray ipcFrame(const QJsonObject& o);                 // u32 little endian length + UTF-8 JSON

// Incremental frame decoder. Returns false on a protocol violation (oversized or invalid message).
class IpcDecoder {
public:
    bool feed(const QByteArray& data, const std::function<void(const QJsonObject&)>& sink);
private:
    QByteArray buf_;
};

class IpcServer : public QObject {
    Q_OBJECT
public:
    using Handler = std::function<QJsonObject(const QJsonObject&)>;
    IpcServer(Handler h, QObject* parent = nullptr);
    ~IpcServer() override;                  // drops clients silently, no signals during teardown
    bool listen(const QString& name, QString* error);
    void broadcast(const QJsonObject& o);
    int clients() const { return int(ready_); }
Q_SIGNALS:
    void clientReady();
    void lastClientGone();
private:
    struct Client { IpcDecoder dec; bool hello = false; };
    void accept();
    Handler handler_; QLocalServer server_; QHash<QLocalSocket*, Client> map_; int ready_ = 0;
};

class IpcClient : public QObject {
    Q_OBJECT
public:
    using Reply = std::function<void(const QJsonObject&)>;
    explicit IpcClient(QObject* parent = nullptr);
    void connectTo(const QString& name);
    void disconnectFrom() { sock_.abort(); }
    bool ready() const { return hello_; }
    void send(QJsonObject cmd, Reply reply = {});
Q_SIGNALS:
    void connected();
    void disconnected();
    void message(const QJsonObject& o);
private:
    QLocalSocket sock_; IpcDecoder dec_; bool hello_ = false; int next_ = 1; QHash<int, Reply> pending_;
};
} // namespace ns

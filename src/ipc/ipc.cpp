#include "ipc.h"
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QtEndian>
#include <windows.h>
#include <sddl.h>

namespace ns {
QString ipcServerName() {
    HANDLE t = nullptr; QByteArray key; BYTE b[256]; DWORD n = 0, sess = 0;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) {
        if (GetTokenInformation(t, TokenUser, b, sizeof b, &n)) { LPWSTR s = nullptr; if (ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(b)->User.Sid, &s)) { key = QString::fromWCharArray(s).toUtf8(); LocalFree(s); } }
        CloseHandle(t);
    }
    ProcessIdToSessionId(GetCurrentProcessId(), &sess); key += '/' + QByteArray::number(uint(sess));
    return QStringLiteral("NuaSync.Engine.v%1.").arg(kIpcVersion) + QString::fromLatin1(QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex().left(16));
}
QByteArray ipcFrame(const QJsonObject& o) {
    const QByteArray j = QJsonDocument(o).toJson(QJsonDocument::Compact); QByteArray r(4, Qt::Uninitialized); qToLittleEndian(quint32(j.size()), r.data()); return r + j;
}
bool IpcDecoder::feed(const QByteArray& d, const std::function<void(const QJsonObject&)>& sink) {
    buf_ += d;
    while (buf_.size() >= 4) {
        const quint32 n = qFromLittleEndian<quint32>(buf_.constData());
        if (n < 2 || n > kIpcMaxMessage) return false;
        if (quint32(buf_.size() - 4) < n) break;
        QJsonParseError e; const auto doc = QJsonDocument::fromJson(buf_.mid(4, n), &e); buf_.remove(0, 4 + n);
        if (e.error != QJsonParseError::NoError || !doc.isObject()) return false;
        sink(doc.object());
    }
    return true;
}

IpcServer::IpcServer(Handler h, QObject* p) : QObject(p), handler_(std::move(h)) { connect(&server_, &QLocalServer::newConnection, this, &IpcServer::accept); }
IpcServer::~IpcServer() { for (auto* s : map_.keys()) { s->disconnect(this); s->flush(); s->abort(); } server_.close(); }
bool IpcServer::listen(const QString& name, QString* error) {
    server_.setSocketOptions(QLocalServer::UserAccessOption);           // DACL: current user only
    server_.setMaxPendingConnections(4);
    if (server_.listen(name)) return true;
    if (error) *error = server_.errorString(); return false;
}
void IpcServer::accept() {
    while (auto* s = server_.nextPendingConnection()) {
        // Same user is enforced by the pipe ACL; remote clients (network pipes) are rejected here.
        ULONG pid = 0; wchar_t host[64]{};
        const bool remote = GetNamedPipeClientComputerNameW(HANDLE(s->socketDescriptor()), host, sizeof host);
        if (map_.size() >= 4 || remote || !GetNamedPipeClientProcessId(HANDLE(s->socketDescriptor()), &pid)) { s->abort(); s->deleteLater(); continue; }
        map_.insert(s, {}); s->setReadBufferSize(kIpcMaxMessage + 4);
        connect(s, &QLocalSocket::disconnected, this, [this, s] { const bool h = map_.take(s).hello; s->deleteLater(); if (h && --ready_ == 0) Q_EMIT lastClientGone(); });
        auto read = [this, s] {
            auto it = map_.find(s); if (it == map_.end()) return;
            bool drop = false, fresh = false;
            const bool ok = it->dec.feed(s->readAll(), [&](const QJsonObject& m) {
                if (drop) return;
                if (!it->hello) {
                    if (m["cmd"].toString() != QLatin1String("hello") || m["version"].toInt() != kIpcVersion) { drop = true; return; }
                    it->hello = fresh = true; ++ready_; s->write(ipcFrame({{"type", "reply"}, {"id", m["id"]}, {"ok", true}, {"version", kIpcVersion}})); return;
                }
                QJsonObject r = handler_(m); r["type"] = "reply"; r["id"] = m["id"]; s->write(ipcFrame(r));
            });
            if (!ok || drop) { s->abort(); return; }
            if (fresh) Q_EMIT clientReady();
        };
        connect(s, &QLocalSocket::readyRead, this, read); if (s->bytesAvailable()) read();
    }
}
void IpcServer::broadcast(const QJsonObject& o) {
    if (!ready_) return; const QByteArray f = ipcFrame(o);
    for (auto it = map_.begin(); it != map_.end(); ++it) if (it->hello && it.key()->bytesToWrite() < qint64(kIpcMaxMessage)) it.key()->write(f);   // slow clients skip updates
}

IpcClient::IpcClient(QObject* p) : QObject(p) {
    connect(&sock_, &QLocalSocket::connected, this, [this] { dec_ = {}; hello_ = false; next_ = 1; sock_.write(ipcFrame({{"cmd", "hello"}, {"id", 0}, {"version", kIpcVersion}})); });
    connect(&sock_, &QLocalSocket::disconnected, this, [this] { hello_ = false; const auto p2 = std::exchange(pending_, {}); for (const auto& r : p2) if (r) r({{"ok", false}, {"code", "disconnected"}, {"error", "Verbindung zur Audio-Engine verloren."}}); Q_EMIT disconnected(); });
    connect(&sock_, &QLocalSocket::readyRead, this, [this] {
        if (!dec_.feed(sock_.readAll(), [this](const QJsonObject& m) {
            if (m["type"].toString() != QLatin1String("reply")) { Q_EMIT message(m); return; }
            const int id = m["id"].toInt(); if (id == 0) { hello_ = true; Q_EMIT connected(); return; }
            if (const auto r = pending_.take(id)) r(m);
        })) sock_.abort();
    });
}
void IpcClient::connectTo(const QString& n) { if (sock_.state() == QLocalSocket::UnconnectedState) sock_.connectToServer(n); }
void IpcClient::send(QJsonObject c, Reply r) {
    if (!hello_) { if (r) r({{"ok", false}, {"code", "disconnected"}, {"error", "Keine Verbindung zur Audio-Engine."}}); return; }
    const int id = next_++; c["id"] = id; pending_.insert(id, std::move(r)); sock_.write(ipcFrame(c));
}
} // namespace ns

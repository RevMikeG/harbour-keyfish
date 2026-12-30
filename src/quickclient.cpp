#include "quickclient.h"
#include "quickidentity.h"
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLocalSocket>
#include <QTimer>

QuickClient::QuickClient(QObject *parent) : QObject(parent) {}
QuickClient::~QuickClient() {
    payload_.fill(0);
    buffer_.fill(0);
}
void QuickClient::fail(const QString &message) {
    if (!socket_) return;
    QLocalSocket *socket = socket_;
    socket_ = nullptr;
    disconnect(socket, nullptr, this, nullptr);
    socket->abort(); socket->deleteLater();
    payload_.fill(0); payload_.clear();
    buffer_.fill(0); buffer_.clear();
    emit failed(message);
}
bool QuickClient::request(const QString &path, const QJsonObject &request) {
    if (socket_ || path.isEmpty()) return false;
    payload_ = QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n';
    if (payload_.size() > 16384) { payload_.fill(0); payload_.clear(); return false; }
    auto *socket = new QLocalSocket(this);
    socket_ = socket;
    connect(socket, &QLocalSocket::connected, this, [this, socket]() {
        if (socket_ != socket) return;
        // Never send even a PIN before the manager and unit have been checked.
        if (!keyfishTrustedQuickService(socket)) { fail("Quick access service could not be verified."); return; }
        if (socket->write(payload_) != payload_.size()) { fail("Quick access request failed."); return; }
        payload_.fill(0); payload_.clear();
    });
    connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
        if (socket_ != socket) return;
        buffer_.append(socket->readAll());
        if (buffer_.size() > 16384) { fail("Invalid quick access response."); return; }
        const int newline = buffer_.indexOf('\n');
        if (newline < 0) return;
        if (newline != buffer_.size() - 1) { fail("Invalid quick access response."); return; }
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(buffer_.left(newline), &error);
        buffer_.fill(0); buffer_.clear();
        if (error.error != QJsonParseError::NoError || !doc.isObject()) { fail("Invalid quick access response."); return; }
        socket_ = nullptr;
        disconnect(socket, nullptr, this, nullptr);
        socket->disconnectFromServer(); socket->deleteLater();
        emit finished(doc.object());
    });
    connect(socket, static_cast<void (QLocalSocket::*)(QLocalSocket::LocalSocketError)>(&QLocalSocket::error),
            this, [this, socket](QLocalSocket::LocalSocketError) {
                if (socket_ == socket) fail("Quick access service unavailable.");
            });
    connect(socket, &QLocalSocket::disconnected, this, [this, socket]() {
        if (socket_ == socket) fail("Quick access service disconnected.");
    });
    QTimer::singleShot(15000, socket, [this, socket]() {
        if (socket_ == socket) fail("Quick access request timed out.");
    });
    socket->connectToServer(path);
    return true;
}

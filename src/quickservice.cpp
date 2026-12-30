#include "quickservice.h"
#include "quickaccess.h"
#include "vault.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSharedPointer>
#include <QStandardPaths>
#include <QTimer>
#include <openssl/crypto.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <limits>
#include <sys/file.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace {
const char *const appPath = "/usr/bin/harbour-keyfish";
std::uint64_t bootSeconds() {
    struct timespec t;
    if (clock_gettime(CLOCK_BOOTTIME, &t) != 0 || t.tv_sec < 0)
        return std::numeric_limits<std::uint64_t>::max();
    return static_cast<std::uint64_t>(t.tv_sec);
}
bool trustedPeer(QLocalSocket *socket) {
    struct ucred peer;
    socklen_t len = sizeof(peer);
    if (::getsockopt(int(socket->socketDescriptor()), SOL_SOCKET, SO_PEERCRED, &peer, &len) != 0 ||
        len != sizeof(peer) || peer.uid != getuid() || peer.pid <= 0) return false;
    const QByteArray proc = QByteArray("/proc/") + QByteArray::number(peer.pid) + "/exe";
    struct stat installed, running;
    if (::stat(appPath, &installed) != 0 || ::stat(proc.constData(), &running) != 0) return false;
    if (!S_ISREG(installed.st_mode) || installed.st_uid != 0 || (installed.st_mode & 0022) != 0 ||
        installed.st_dev != running.st_dev || installed.st_ino != running.st_ino) return false;
    char resolved[4096];
    const ssize_t n = ::readlink(proc.constData(), resolved, sizeof(resolved) - 1);
    if (n <= 0 || size_t(n) >= sizeof(resolved) - 1) return false;
    resolved[n] = '\0';
    return std::strcmp(resolved, appPath) == 0;
}
bool verifyVault(const QString &password) {
    QFile file(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/vault.kf");
    if (!file.open(QIODevice::ReadOnly) || file.size() <= 0 || file.size() > 17 * 1024 * 1024) return false;
    QByteArray encrypted = file.readAll();
    if (file.error() != QFileDevice::NoError) return false;
    QByteArray pw = password.toUtf8();
    try {
        std::string plaintext = keyfish::openVault(std::string(encrypted.constData(), size_t(encrypted.size())),
                                                  std::string(pw.constData(), size_t(pw.size())));
        pw.fill(0);
        if (!plaintext.empty()) OPENSSL_cleanse(&plaintext[0], plaintext.size());
        return true;
    } catch (const std::exception &) { pw.fill(0); return false; }
}
void reply(QLocalSocket *socket, const QJsonObject &obj) {
    socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
    socket->disconnectFromServer();
}
class QuickServer : public QObject {
public:
    QuickServer(QLocalServer *server, QObject *parent = nullptr) : QObject(parent), server_(server), gate_(bootSeconds) {
        connect(server_, &QLocalServer::newConnection, this, [this]() {
            while (server_->hasPendingConnections()) accept(server_->nextPendingConnection());
        });
        timer_.setInterval(1000);
        connect(&timer_, &QTimer::timeout, this, [this]() { gate_.enabled(); });
        timer_.start();
    }
private:
    void accept(QLocalSocket *socket) {
        if (!socket) return;
        socket->setParent(this);
        if (!trustedPeer(socket)) { socket->abort(); socket->deleteLater(); return; }
        auto buffer = QSharedPointer<QByteArray>::create();
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        QTimer::singleShot(5000, socket, [socket]() { if (socket->state() != QLocalSocket::UnconnectedState) socket->abort(); });
        connect(socket, &QLocalSocket::readyRead, this, [this, socket, buffer]() {
            buffer->append(socket->readAll());
            if (buffer->size() > 16384) { buffer->fill(0); socket->abort(); return; }
            const int newline = buffer->indexOf('\n');
            if (newline < 0) return;
            if (newline != buffer->size() - 1) { buffer->fill(0); socket->abort(); return; }
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(buffer->left(newline), &error);
            buffer->fill(0); buffer->clear();
            if (error.error != QJsonParseError::NoError || !doc.isObject()) { reply(socket, {{"ok", false}}); return; }
            handle(socket, doc.object());
        });
    }
    void handle(QLocalSocket *socket, const QJsonObject &req) {
        const QString kind = req.value("kind").toString();
        if (kind == "status" && req.size() == 1) {
            reply(socket, {{"ok", true}, {"configured", gate_.configured()}, {"available", gate_.enabled()}}); return;
        }
        if (kind == "disable" && req.size() == 1) {
            gate_.clear(); reply(socket, {{"ok", true}}); return;
        }
        if ((kind == "setup" && req.size() == 3) || (kind == "reauth" && req.size() == 2)) {
            if (!req.value("password").isString() || (kind == "setup" && !req.value("pin").isString())) { reply(socket, {{"ok", false}}); return; }
            const QString password = req.value("password").toString();
            QByteArray passwordBytes = password.toUtf8();
            if (passwordBytes.isEmpty() || passwordBytes.size() > 1024 || !verifyVault(password)) {
                passwordBytes.fill(0); reply(socket, {{"ok", false}}); return;
            }
            std::vector<unsigned char> credential(passwordBytes.begin(), passwordBytes.end());
            passwordBytes.fill(0);
            const bool ok = kind == "setup" ? gate_.enroll(req.value("pin").toString().toStdString(), credential)
                                             : gate_.reactivate(credential);
            if (!credential.empty()) OPENSSL_cleanse(credential.data(), credential.size());
            reply(socket, {{"ok", ok}}); return;
        }
        if (kind == "unlock" && req.size() == 2 && req.value("pin").isString()) {
            std::vector<unsigned char> credential;
            if (!gate_.unlock(req.value("pin").toString().toStdString(), credential)) { reply(socket, {{"ok", false}}); return; }
            const QString password = QString::fromUtf8(reinterpret_cast<const char *>(credential.data()), int(credential.size()));
            if (!credential.empty()) OPENSSL_cleanse(credential.data(), credential.size());
            reply(socket, {{"ok", true}, {"password", password}}); return;
        }
        reply(socket, {{"ok", false}});
    }
    QLocalServer *server_;
    QuickAccess gate_;
    QTimer timer_;
};
}

int keyfishQuickServiceMain(int argc, char **argv) {
    if (getuid() == 0) return 1;
    struct rlimit limit = {0, 0};
    if (setrlimit(RLIMIT_CORE, &limit) != 0 || prctl(PR_SET_DUMPABLE, 0) != 0) return 1;
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName("uk.mikegreen");
    QCoreApplication::setApplicationName("Keyfish");
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty() || !QDir().mkpath(base)) return 1;
    const QByteArray basePath = QFile::encodeName(base);
    struct stat directory;
    if (::lstat(basePath.constData(), &directory) != 0 || !S_ISDIR(directory.st_mode) ||
        directory.st_uid != getuid() || (directory.st_mode & 0077)) return 1;
    const QByteArray lockPath = QFile::encodeName(base + "/quick.lock");
    int fd = ::open(lockPath.constData(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0) return 1;
    struct stat lockStat;
    if (fstat(fd, &lockStat) != 0 || !S_ISREG(lockStat.st_mode) || lockStat.st_uid != getuid() ||
        (lockStat.st_mode & 0077) || flock(fd, LOCK_EX | LOCK_NB) != 0) { ::close(fd); return 1; }
    const QString socketPath = base + "/quick.sock";
    const QByteArray rawSocketPath = QFile::encodeName(socketPath);
    struct stat existing;
    if (lstat(rawSocketPath.constData(), &existing) == 0) {
        if (!S_ISSOCK(existing.st_mode) || existing.st_uid != getuid() || unlink(rawSocketPath.constData()) != 0) { ::close(fd); return 1; }
    } else if (errno != ENOENT) { ::close(fd); return 1; }
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(socketPath)) { ::close(fd); return 1; }
    QuickServer service(&server);
    const int result = app.exec();
    server.close(); QLocalServer::removeServer(socketPath);
    ::close(fd);
    return result;
}

#include "backend.h"
#include "protonimport.h"
#include "totp.h"
#include "vault.h"
#include "quickclient.h"
#include <QClipboard>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QTemporaryFile>
#include <unistd.h>
#include <openssl/crypto.h>
#include <stdexcept>

KeyfishBackend::KeyfishBackend(QObject *parent) : QObject(parent) {
    clipboard_.setSingleShot(true);
    connect(&clipboard_, &QTimer::timeout, this, [this] {
        if (!copied_.isEmpty() && QGuiApplication::clipboard()->text() == copied_)
            QGuiApplication::clipboard()->clear();
        copied_.clear();
    });
    quickClient_ = new QuickClient(this);
    connect(quickClient_, &QuickClient::failed, this, [this](const QString &error) {
        const bool announce = quickAnnounce_;
        quickBusy_ = false; quickAction_.clear();
        quickReady_ = false; quickAvailable_ = false; quickConfigured_ = false;
        if (announce) message_ = error + " Use the vault password.";
        emit changed();
    });
    connect(quickClient_, &QuickClient::finished, this, [this](const QJsonObject &result) {
        const QString action = quickAction_;
        const bool announce = quickAnnounce_;
        quickBusy_ = false; quickAction_.clear();
        if (!result.value("ok").toBool()) {
            if (announce) message_ = "Quick access failed or expired. Use the vault password.";
            emit changed();
            if (action != "status") QTimer::singleShot(0, this, [this]() { quickStatus(); });
            return;
        }
        if (action == "status") {
            if (!result.value("configured").isBool() || !result.value("available").isBool()) {
                quickReady_ = quickConfigured_ = quickAvailable_ = false;
            } else {
                quickReady_ = true;
                quickConfigured_ = result.value("configured").toBool();
                quickAvailable_ = result.value("available").toBool();
            }
        } else if (action == "unlock") {
            QString password = result.value("password").toString();
            if (password.isEmpty() || !unlockInternal(password, false))
                message_ = "Quick access failed. Use the vault password.";
            password.clear();
        } else {
            if (announce) message_ = action == "setup" ? "Quick access enabled." :
                                     action == "disable" ? "Quick access disabled." : "Quick access renewed.";
            QTimer::singleShot(0, this, [this]() { quickStatus(); });
        }
        emit changed();
    });
    quickPoll_.setInterval(15000);
    connect(&quickPoll_, &QTimer::timeout, this, [this]() { quickStatus(); });
    quickPoll_.start();
    QTimer::singleShot(0, this, [this]() { quickStatus(); });
}
QString KeyfishBackend::vaultPath() const {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/vault.kf";
}
QString KeyfishBackend::downloadsUrl() const {
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString();
}
bool KeyfishBackend::exists() const { return QFileInfo::exists(vaultPath()); }
void KeyfishBackend::setMessage(const QString &s) { message_ = s; emit changed(); }
bool KeyfishBackend::save(const std::vector<keyfish::OtpEntry> &entries) {
    QJsonArray array;
    for (const auto &e : entries) {
        QJsonObject o;
        o.insert("label", QString::fromUtf8(e.label.data(), int(e.label.size())));
        o.insert("issuer", QString::fromUtf8(e.issuer.data(), int(e.issuer.size())));
        o.insert("secret", QString::fromLatin1(QByteArray(e.secret.data(), int(e.secret.size())).toBase64()));
        o.insert("algorithm", QString::fromStdString(e.algorithm));
        o.insert("digits", int(e.digits)); o.insert("period", int(e.period));
        array.append(o);
    }
    QJsonObject root; root.insert("version", 1); root.insert("entries", array);
    QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Compact);
    try {
        std::string encrypted = keyfish::sealVault(std::string(data.constData(), size_t(data.size())), std::string(password_.constData(), size_t(password_.size())));
        data.fill(0);
        const QString dir = QFileInfo(vaultPath()).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        QSaveFile file(vaultPath());
        file.setDirectWriteFallback(false);
        if (!file.open(QIODevice::WriteOnly)) return false;
        if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)) { file.cancelWriting(); return false; }
        if (file.write(encrypted.data(), qint64(encrypted.size())) != qint64(encrypted.size())) { file.cancelWriting(); return false; }
        return file.commit();
    } catch (const std::exception &) { data.fill(0); return false; }
}
bool KeyfishBackend::create(const QString &password) {
    if (exists() || password.size() < 12) { setMessage("Use a password of at least 12 characters; an existing vault cannot be replaced."); return false; }
    password_ = password.toUtf8();
    if (!save({})) { password_.fill(0); password_.clear(); setMessage("Could not create vault."); return false; }
    unlocked_ = true; setMessage("Vault created."); return true;
}
bool KeyfishBackend::unlock(const QString &password) {
    return unlockInternal(password, true);
}
bool KeyfishBackend::unlockInternal(const QString &password, bool fullAuthentication) {
    if (unlocked_) return true;
    QFile file(vaultPath());
    if (!file.open(QIODevice::ReadOnly) || file.size() > 17*1024*1024) { setMessage("Could not read vault."); return false; }
    try {
        QByteArray pw = password.toUtf8();
        const QByteArray encrypted = file.readAll();
        std::string raw = keyfish::openVault(std::string(encrypted.constData(), size_t(encrypted.size())), std::string(pw.constData(), size_t(pw.size())));
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(QByteArray(raw.data(), int(raw.size())), &err);
        if (!raw.empty()) OPENSSL_cleanse(&raw[0], raw.size());
        if (err.error != QJsonParseError::NoError || !doc.isObject()) throw std::runtime_error("Invalid vault");
        QJsonObject root = doc.object();
        if (root.value("version").toInt() != 1 || !root.value("entries").isArray()) throw std::runtime_error("Invalid vault");
        std::vector<keyfish::OtpEntry> loaded;
        for (const auto &v : root.value("entries").toArray()) {
            if (!v.isObject()) throw std::runtime_error("Invalid entry");
            auto o = v.toObject(); keyfish::OtpEntry e;
            e.label = o.value("label").toString().toUtf8().toStdString();
            e.issuer = o.value("issuer").toString().toUtf8().toStdString();
            QByteArray s = QByteArray::fromBase64(o.value("secret").toString().toLatin1());
            e.secret = std::string(s.constData(), size_t(s.size()));
            e.algorithm = o.value("algorithm").toString().toStdString();
            e.digits = unsigned(o.value("digits").toInt()); e.period = unsigned(o.value("period").toInt());
            if (e.label.empty() || e.secret.empty() || e.period == 0 || e.digits < 6 || e.digits > 8 || (e.algorithm != "SHA1" && e.algorithm != "SHA256" && e.algorithm != "SHA512")) throw std::runtime_error("Invalid entry");
            loaded.push_back(e);
        }
        entries_ = loaded; password_ = pw; unlocked_ = true; setMessage("Vault unlocked.");
        if (fullAuthentication && quickConfigured_ && quickReady_ && !quickBusy_)
            quickRequest("reauth", QJsonObject{{"kind","reauth"},{"password",password}}, false);
        return true;
    } catch (const std::exception &) { setMessage("Wrong password or damaged vault."); return false; }
}
void KeyfishBackend::lock() {
    if (unlocked_) {
        coverPeriods_.clear();
        for (const auto &e : entries_) coverPeriods_.push_back(e.period);
    }
    for (auto &e : entries_) if (!e.secret.empty()) OPENSSL_cleanse(&e.secret[0], e.secret.size());
    entries_.clear(); if (!password_.isEmpty()) password_.fill(0); password_.clear();
    if (!copied_.isEmpty() && QGuiApplication::clipboard()->text() == copied_) QGuiApplication::clipboard()->clear();
    copied_.clear(); clipboard_.stop(); unlocked_ = false; setMessage("Vault locked.");
}
bool KeyfishBackend::importFile(const QString &path) {
    if (!unlocked_) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 16*1024*1024) { setMessage("Could not read export file."); return false; }
    try {
        QByteArray json = file.readAll();
        auto imported = keyfish::importProtonJson(json); json.fill(0);
        auto next = entries_;
        int duplicates = 0;
        for (const auto &e : imported.entries) {
            bool found = false;
            for (const auto &old : next) if (old.label == e.label && old.issuer == e.issuer && old.secret == e.secret && old.algorithm == e.algorithm && old.digits == e.digits && old.period == e.period) { found = true; break; }
            if (found) ++duplicates; else next.push_back(e);
        }
        if (!save(next)) { setMessage("Could not save imported entries; the vault is unchanged."); return false; }
        int added = int(next.size() - entries_.size()); entries_ = next;
        QString summary = QString("Imported %1; skipped %2 duplicates and %3 invalid or unsupported entries.").arg(added).arg(duplicates).arg(imported.errors.size());
        if (!imported.errors.isEmpty()) {
            summary += "\n" + imported.errors.mid(0, 10).join("\n");
            if (imported.errors.size() > 10) summary += QString("\n%1 more entries skipped.").arg(imported.errors.size() - 10);
        }
        setMessage(summary);
        return true;
    } catch (const std::exception &) { setMessage("Invalid or unsupported Proton export. Use an unencrypted version 1 export."); return false; }
}
QVariantMap KeyfishBackend::accountAt(int index) const {
    if (!unlocked_ || index < 0 || size_t(index) >= entries_.size()) return QVariantMap();
    const auto &e = entries_[size_t(index)];
    const quint64 now = quint64(QDateTime::currentMSecsSinceEpoch() / 1000);
    QVariantMap item;
    item.insert("label", QString::fromUtf8(e.label.data(), int(e.label.size())));
    item.insert("issuer", QString::fromUtf8(e.issuer.data(), int(e.issuer.size())));
    try { item.insert("code", QString::fromStdString(keyfish::totp(e.secret, now, e.period, e.digits, e.algorithm))); }
    catch (const std::exception &) { item.insert("code", QString("Error")); }
    try { item.insert("nextCode", QString::fromStdString(keyfish::totp(e.secret, now + e.period, e.period, e.digits, e.algorithm))); }
    catch (const std::exception &) { item.insert("nextCode", QString("Error")); }
    item.insert("remaining", int(e.period - now % e.period));
    item.insert("period", int(e.period));
    return item;
}
QVariantList KeyfishBackend::accounts() const {
    QVariantList list;
    if (!unlocked_) return list;
    for (size_t i = 0; i < entries_.size(); ++i) list.append(accountAt(int(i)));
    return list;
}
void KeyfishBackend::copyCode(int index) {
    const QVariantMap item = accountAt(index);
    if (item.isEmpty()) return;
    copied_ = item.value("code").toString();
    if (copied_ == "Error" || copied_.isEmpty()) { copied_.clear(); return; }
    QGuiApplication::clipboard()->setText(copied_);
    clipboard_.start(qMin(30000, item.value("remaining").toInt() * 1000));
    setMessage("Code copied temporarily.");
}

bool KeyfishBackend::addUri(const QString &uri) {
    if (!unlocked_) return false;
    try {
        auto e = keyfish::parseTotpUri(uri.trimmed().toUtf8().toStdString());
        for (const auto &old : entries_)
            if (old.label == e.label && old.issuer == e.issuer && old.secret == e.secret && old.algorithm == e.algorithm && old.digits == e.digits && old.period == e.period) {
                setMessage("This account is already in the vault."); return false;
            }
        auto next = entries_; next.push_back(e);
        if (!save(next)) { setMessage("Could not save account; vault unchanged."); return false; }
        entries_ = next; setMessage("Account added."); return true;
    } catch (const std::exception &) { setMessage("Invalid or unsupported TOTP setup URI."); return false; }
}
bool KeyfishBackend::removeAccount(int index) {
    if (!unlocked_ || index < 0 || size_t(index) >= entries_.size()) return false;
    auto next = entries_; next.erase(next.begin() + index);
    if (!save(next)) { setMessage("Could not remove account; vault unchanged."); return false; }
    entries_ = next; setMessage("Account removed."); return true;
}

bool KeyfishBackend::exportBackup() {
    if (!unlocked_) return false;
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        setMessage("Cannot access Downloads."); return false;
    }
    const QString destination = directory + "/keyfish-backup-" +
        QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss-zzz") + ".kf";
    if (!QFile::copy(vaultPath(), destination)) {
        setMessage("Backup failed; no existing file was replaced."); return false;
    }
    setMessage("Encrypted backup saved to " + destination);
    return true;
}

bool KeyfishBackend::restoreBackup(const QString &path, const QString &password) {
    if (unlocked_ || exists()) { setMessage("A vault already exists. Restore cannot replace it."); return false; }
    QFile input(path);
    if (!input.open(QIODevice::ReadOnly) || input.size() <= 0 || input.size() > 17*1024*1024) {
        setMessage("Could not read backup."); return false;
    }
    const QByteArray encrypted = input.readAll();
    if (input.error() != QFileDevice::NoError) { setMessage("Could not read backup."); return false; }
    QByteArray pw = password.toUtf8();
    try {
        std::string raw = keyfish::openVault(std::string(encrypted.constData(), size_t(encrypted.size())), std::string(pw.constData(), size_t(pw.size())));
        pw.fill(0);
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(raw.data(), int(raw.size())), &error);
        if (!raw.empty()) OPENSSL_cleanse(&raw[0], raw.size());
        if (error.error != QJsonParseError::NoError || !doc.isObject()) throw std::runtime_error("Invalid backup");
        const QJsonObject root = doc.object();
        if (root.value("version").toInt() != 1 || !root.value("entries").isArray()) throw std::runtime_error("Invalid backup");
        for (const auto &v : root.value("entries").toArray()) {
            if (!v.isObject()) throw std::runtime_error("Invalid entry");
            const auto o = v.toObject();
            const QByteArray secret = QByteArray::fromBase64(o.value("secret").toString().toLatin1());
            const QString algorithm = o.value("algorithm").toString();
            const int digits = o.value("digits").toInt();
            const int period = o.value("period").toInt();
            if (o.value("label").toString().isEmpty() || secret.isEmpty() || period <= 0 ||
                digits < 6 || digits > 8 || (algorithm != "SHA1" && algorithm != "SHA256" && algorithm != "SHA512"))
                throw std::runtime_error("Invalid entry");
        }
    } catch (const std::exception &) {
        pw.fill(0); setMessage("Wrong password or invalid backup."); return false;
    }
    const QString directory = QFileInfo(vaultPath()).absolutePath();
    if (!QDir().mkpath(directory)) { setMessage("Could not prepare vault directory."); return false; }
    QTemporaryFile temp(directory + "/.keyfish-restore-XXXXXX");
    temp.setAutoRemove(true);
    if (!temp.open() || !temp.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
        temp.write(encrypted) != encrypted.size() || !temp.flush()) {
        setMessage("Could not write restored vault."); return false;
    }
    const QByteArray source = QFile::encodeName(temp.fileName());
    const QByteArray target = QFile::encodeName(vaultPath());
    if (::link(source.constData(), target.constData()) != 0) {
        setMessage("Could not restore; an existing vault will not be replaced."); return false;
    }
    temp.close();
    setMessage("Backup restored. Unlock with its password.");
    return true;
}

int KeyfishBackend::coverRemaining() const {
    const quint64 now = quint64(QDateTime::currentMSecsSinceEpoch() / 1000);
    int next = -1;
    std::vector<unsigned> periods = coverPeriods_;
    if (unlocked_) {
        periods.clear();
        for (const auto &entry : entries_) periods.push_back(entry.period);
    }
    for (unsigned period : periods) {
        if (!period) continue;
        quint64 remaining = period - (now % period);
        if (remaining > 2147483647ULL) continue;
        if (next < 0 || remaining < quint64(next)) next = int(remaining);
    }
    return next;
}

void KeyfishBackend::quickRequest(const QString &kind, const QJsonObject &request, bool announce) {
    if (quickBusy_) return;
    quickAction_ = kind; quickAnnounce_ = announce; quickBusy_ = true; emit changed();
    const QString socket = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quick.sock";
    if (!quickClient_->request(socket, request)) {
        quickBusy_ = false; quickAction_.clear();
        if (announce) message_ = "Quick access is unavailable. Use the vault password.";
        emit changed();
    }
}
void KeyfishBackend::quickStatus() {
    if (!quickBusy_) quickRequest("status", QJsonObject{{"kind","status"}}, false);
}
void KeyfishBackend::prepareQuick() {
    if (!unlocked_ || quickBusy_) return;
    quickBusy_ = true; emit changed();
    QDBusMessage call = QDBusMessage::createMethodCall("org.freedesktop.systemd1", "/org/freedesktop/systemd1",
                                                        "org.freedesktop.systemd1.Manager", "StartUnit");
    call << QStringLiteral("harbour-keyfish-quick.service") << QStringLiteral("replace");
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        QDBusPendingReply<QDBusObjectPath> result = *watcher;
        watcher->deleteLater();
        if (result.isError()) {
            quickBusy_ = false; setMessage("Could not start the quick access service."); return;
        }
        QTimer::singleShot(1000, this, [this]() {
            quickBusy_ = false;
            quickRequest("status", QJsonObject{{"kind","status"}}, true);
        });
    });
}
void KeyfishBackend::setupQuick(const QString &pin, const QString &password) {
    if (!unlocked_ || !quickReady_ || quickBusy_ || pin.size() != 6 || password.isEmpty()) return;
    quickRequest("setup", QJsonObject{{"kind","setup"},{"pin",pin},{"password",password}}, true);
}
void KeyfishBackend::unlockQuick(const QString &pin) {
    if (unlocked_ || !quickAvailable_ || quickBusy_ || pin.size() != 6) return;
    quickRequest("unlock", QJsonObject{{"kind","unlock"},{"pin",pin}}, true);
}
void KeyfishBackend::disableQuick() {
    if (!unlocked_ || !quickConfigured_ || quickBusy_) return;
    quickRequest("disable", QJsonObject{{"kind","disable"}}, true);
}

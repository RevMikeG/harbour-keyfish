#pragma once
#include "otpauth.h"
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <vector>

class KeyfishBackend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool exists READ exists NOTIFY changed)
    Q_PROPERTY(QString storagePath READ storagePath CONSTANT)
    Q_PROPERTY(bool unlocked READ unlocked NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY changed)
public:
    explicit KeyfishBackend(QObject *parent = nullptr);
    Q_INVOKABLE QString downloadsUrl() const;
    bool exists() const;
    QString storagePath() const { return vaultPath(); }
    bool unlocked() const { return unlocked_; }
    QString message() const { return message_; }
    QVariantList accounts() const;
    Q_INVOKABLE bool create(const QString &password);
    Q_INVOKABLE bool unlock(const QString &password);
    Q_INVOKABLE void lock();
    Q_INVOKABLE bool changePassword(const QString &currentPassword, const QString &newPassword);
    Q_INVOKABLE bool importFile(const QString &path);
    Q_INVOKABLE QVariantMap accountAt(int index) const;
    Q_INVOKABLE int coverRemaining() const;
    Q_INVOKABLE void copyCode(int index);
    Q_INVOKABLE bool addUri(const QString &uri);
    Q_INVOKABLE bool removeAccount(int index);
    Q_INVOKABLE bool exportBackup();
    Q_INVOKABLE bool restoreBackup(const QString &path, const QString &password);
signals:
    void changed();
private:
    QString vaultPath() const;
    bool save(const std::vector<keyfish::OtpEntry> &entries);
    bool saveWithPassword(const std::vector<keyfish::OtpEntry> &entries, const QByteArray &password);
    void setMessage(const QString &message);
    std::vector<keyfish::OtpEntry> entries_;
    std::vector<unsigned> coverPeriods_;
    QByteArray password_;
    bool unlocked_ = false;
    QString message_, copied_;
    QTimer tick_, clipboard_;
};

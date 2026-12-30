#pragma once
#include "otpauth.h"
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QJsonObject>
class QuickClient;
#include <vector>

class KeyfishBackend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool exists READ exists NOTIFY changed)
    Q_PROPERTY(QString storagePath READ storagePath CONSTANT)
    Q_PROPERTY(bool unlocked READ unlocked NOTIFY changed)
    Q_PROPERTY(bool quickReady READ quickReady NOTIFY changed)
    Q_PROPERTY(bool quickConfigured READ quickConfigured NOTIFY changed)
    Q_PROPERTY(bool quickAvailable READ quickAvailable NOTIFY changed)
    Q_PROPERTY(bool quickBusy READ quickBusy NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY changed)
public:
    explicit KeyfishBackend(QObject *parent = nullptr);
    Q_INVOKABLE QString downloadsUrl() const;
    bool exists() const;
    QString storagePath() const { return vaultPath(); }
    bool unlocked() const { return unlocked_; }
    bool quickReady() const { return quickReady_; }
    bool quickConfigured() const { return quickConfigured_; }
    bool quickAvailable() const { return quickAvailable_; }
    bool quickBusy() const { return quickBusy_; }
    QString message() const { return message_; }
    QVariantList accounts() const;
    Q_INVOKABLE bool create(const QString &password);
    Q_INVOKABLE bool unlock(const QString &password);
    Q_INVOKABLE void lock();
    Q_INVOKABLE void prepareQuick();
    Q_INVOKABLE void setupQuick(const QString &pin, const QString &password);
    Q_INVOKABLE void unlockQuick(const QString &pin);
    Q_INVOKABLE void disableQuick();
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
    bool unlockInternal(const QString &password, bool fullAuthentication);
    void quickRequest(const QString &kind, const QJsonObject &request, bool announce);
    void quickStatus();
    void setMessage(const QString &message);
    std::vector<keyfish::OtpEntry> entries_;
    std::vector<unsigned> coverPeriods_;
    QByteArray password_;
    bool unlocked_ = false;
    bool quickReady_ = false, quickConfigured_ = false, quickAvailable_ = false;
    bool quickBusy_ = false, quickAnnounce_ = false;
    QuickClient *quickClient_ = nullptr;
    QString quickAction_;
    QTimer quickPoll_;
    QString message_, copied_;
    QTimer tick_, clipboard_;
};

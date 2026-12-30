#pragma once
#include <QObject>
#include <QByteArray>
#include <QJsonObject>

class QLocalSocket;

// Experimental one-request client. Inputs may include credentials. This is
// intentionally not connected to the app UI until device tests pass.
class QuickClient : public QObject {
    Q_OBJECT
public:
    explicit QuickClient(QObject *parent = nullptr);
    ~QuickClient() override;
    bool request(const QString &path, const QJsonObject &request);
signals:
    void finished(const QJsonObject &response);
    void failed(const QString &message);
private:
    void fail(const QString &message);
    QLocalSocket *socket_ = nullptr;
    QByteArray payload_;
    QByteArray buffer_;
};

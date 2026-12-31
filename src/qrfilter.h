#pragma once
#include <QAbstractVideoFilter>
#include <QByteArray>
#include <QString>
#include <QThreadPool>
#include <atomic>

class KeyfishQrFilter : public QAbstractVideoFilter {
    Q_OBJECT
    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(bool unsupportedFrames READ unsupportedFrames NOTIFY unsupportedFramesChanged)
public:
    explicit KeyfishQrFilter(QObject *parent = nullptr);
    ~KeyfishQrFilter() override;
    QVideoFilterRunnable *createFilterRunnable() override;
    QString result() const { return result_; }
    bool unsupportedFrames() const { return unsupported_; }
    Q_INVOKABLE void clearResult();
    bool accepting() const;
    void offer(QByteArray pixels, int side);
signals:
    void resultChanged();
    void unsupportedFramesChanged();
private slots:
    void finishDecode(QByteArray bytes, qulonglong generation);
    void reportUnsupported();
private:
    QThreadPool pool_;
    std::atomic<bool> busy_{false};
    std::atomic<bool> paused_{false};
    std::atomic<qulonglong> generation_{0};
    QString result_;
    bool unsupported_ = false;
};

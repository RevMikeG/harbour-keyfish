#include "qrfilter.h"
#include "qrdecode.h"
#include <QMetaObject>
#include <QRunnable>
#include <QVideoFrame>
#include <cstring>
#include <utility>
#include <openssl/crypto.h>

namespace {
void wipe(QByteArray &data) {
    if (!data.isEmpty()) OPENSSL_cleanse(data.data(), size_t(data.size()));
    data.clear();
}

class DecodeTask : public QRunnable {
public:
    DecodeTask(KeyfishQrFilter *owner, QByteArray pixels, int side, qulonglong generation)
        : owner_(owner), pixels_(std::move(pixels)), side_(side), generation_(generation) {}
    ~DecodeTask() override { wipe(pixels_); }
    void run() override {
        QByteArray decoded(2048, 0);
        const int size = keyfish_qr_decode(reinterpret_cast<const unsigned char *>(pixels_.constData()),
                                           side_, side_, reinterpret_cast<unsigned char *>(decoded.data()),
                                           size_t(decoded.size()));
        wipe(pixels_);
        if (size > 0) decoded.resize(size); else { wipe(decoded); }
        QMetaObject::invokeMethod(owner_, "finishDecode", Qt::QueuedConnection,
                                  Q_ARG(QByteArray, decoded), Q_ARG(qulonglong, generation_));
        wipe(decoded);
    }
private:
    KeyfishQrFilter *owner_;
    QByteArray pixels_;
    int side_;
    qulonglong generation_;
};

bool layout(QVideoFrame::PixelFormat format, int &step, int &offset) {
    switch (format) {
    case QVideoFrame::Format_NV12: case QVideoFrame::Format_NV21:
    case QVideoFrame::Format_YUV420P: case QVideoFrame::Format_YV12:
    case QVideoFrame::Format_IMC1: case QVideoFrame::Format_IMC2:
    case QVideoFrame::Format_IMC3: case QVideoFrame::Format_IMC4:
    case QVideoFrame::Format_Y8: step = 1; offset = 0; return true;
    case QVideoFrame::Format_YUYV: step = 2; offset = 0; return true;
    case QVideoFrame::Format_UYVY: step = 2; offset = 1; return true;
    case QVideoFrame::Format_ARGB32: case QVideoFrame::Format_ARGB32_Premultiplied:
    case QVideoFrame::Format_RGB32: step = 4; offset = 1; return true;
    case QVideoFrame::Format_BGRA32: case QVideoFrame::Format_BGRA32_Premultiplied:
    case QVideoFrame::Format_BGR32: step = 4; offset = 2; return true;
    default: return false;
    }
}
class FrameRunnable : public QVideoFilterRunnable {
public:
    explicit FrameRunnable(KeyfishQrFilter *owner) : owner_(owner) {}
    QVideoFrame run(QVideoFrame *frame, const QVideoSurfaceFormat &, RunFlags) override {
        if (!owner_->accepting() || !frame->map(QAbstractVideoBuffer::ReadOnly)) return *frame;
        int step = 0, offset = 0;
        const int width = frame->width(), height = frame->height();
        const int stride = frame->bytesPerLine(0), mapped = frame->mappedBytes();
        bool ok = layout(frame->pixelFormat(), step, offset) && width > 0 && height > 0 &&
                  width <= 4096 && height <= 4096 && frame->bits(0) &&
                  stride >= (width - 1) * step + offset + 1;
        if (ok) {
            const qint64 last = qint64(height - 1) * stride + qint64(width - 1) * step + offset;
            ok = mapped > 0 && last < mapped;
        }
        if (ok) {
            const int side = qMin(width, height), left = (width-side)/2, top = (height-side)/2;
            QByteArray pixels(side * side, Qt::Uninitialized);
            const uchar *base = frame->bits(0);
            for (int y = 0; y < side; ++y) {
                const uchar *row = base + qint64(top+y)*stride + left*step + offset;
                char *out = pixels.data() + qint64(y)*side;
                if (step == 1) std::memcpy(out, row, size_t(side));
                else for (int x = 0; x < side; ++x) out[x] = char(row[x*step]);
            }
            frame->unmap();
            owner_->offer(std::move(pixels), side);
        } else {
            frame->unmap();
            QMetaObject::invokeMethod(owner_, "reportUnsupported", Qt::QueuedConnection);
        }
        return *frame;
    }
private:
    KeyfishQrFilter *owner_;
};
}

KeyfishQrFilter::KeyfishQrFilter(QObject *parent) : QAbstractVideoFilter(parent) {
    pool_.setMaxThreadCount(1);
}
KeyfishQrFilter::~KeyfishQrFilter() {
    paused_.store(true);
    pool_.waitForDone();
    result_.fill(QChar(0));
}
QVideoFilterRunnable *KeyfishQrFilter::createFilterRunnable() { return new FrameRunnable(this); }
bool KeyfishQrFilter::accepting() const { return !paused_.load() && !busy_.load(); }
void KeyfishQrFilter::offer(QByteArray pixels, int side) {
    if (paused_.load() || busy_.exchange(true)) { wipe(pixels); return; }
    pool_.start(new DecodeTask(this, std::move(pixels), side, generation_.load()));
}
void KeyfishQrFilter::finishDecode(QByteArray bytes, qulonglong generation) {
    busy_.store(false);
    if (generation != generation_.load() || !isActive() || paused_.load()) { wipe(bytes); return; }
    const QString value = QString::fromUtf8(bytes.constData(), bytes.size());
    wipe(bytes);
    if (!value.startsWith(QStringLiteral("otpauth://"), Qt::CaseInsensitive)) return;
    result_ = value;
    paused_.store(true);
    emit resultChanged();
}
void KeyfishQrFilter::reportUnsupported() {
    if (!unsupported_) { unsupported_ = true; emit unsupportedFramesChanged(); }
}
void KeyfishQrFilter::clearResult() {
    generation_.fetch_add(1);
    result_.fill(QChar(0)); result_.clear();
    paused_.store(false);
    unsupported_ = false;
    emit resultChanged(); emit unsupportedFramesChanged();
}

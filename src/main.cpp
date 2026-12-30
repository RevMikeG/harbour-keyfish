#include "backend.h"
#include "quickservice.h"
#include "quickprobe.h"
#include <cstring>
#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <QTimer>
#include <QDateTime>
#include <QElapsedTimer>
#include <sys/resource.h>

int main(int argc, char *argv[]) {
    if (argc == 2 && std::strcmp(argv[1], "--quick-probe") == 0)
        return keyfishQuickProbeMain(argc, argv);
    if (argc == 2 && std::strcmp(argv[1], "--quick-service") == 0)
        return keyfishQuickServiceMain(argc, argv);
    struct rlimit limit = {0, 0};
    setrlimit(RLIMIT_CORE, &limit);
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QCoreApplication::setOrganizationName("uk.mikegreen");
    QCoreApplication::setApplicationName("Keyfish");
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    KeyfishBackend backend;
    QTimer backgroundLock;
    backgroundLock.setSingleShot(true);
    QElapsedTimer backgroundElapsed;
    qint64 backgroundDeadline = 0;
    QObject::connect(&backgroundLock, &QTimer::timeout, &backend, [&backend, &backgroundDeadline]() {
        backgroundDeadline = 0;
        if (QGuiApplication::applicationState() != Qt::ApplicationActive && backend.unlocked()) backend.lock();
    });
    QObject::connect(app.data(), &QGuiApplication::applicationStateChanged, &backend,
                     [&backend, &backgroundLock, &backgroundDeadline, &backgroundElapsed](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) {
            if (backgroundDeadline && backend.unlocked() &&
                (QDateTime::currentMSecsSinceEpoch() >= backgroundDeadline ||
                 (backgroundElapsed.isValid() && backgroundElapsed.elapsed() >= 60000))) backend.lock();
            backgroundLock.stop();
            backgroundDeadline = 0;
        } else if (backend.unlocked() && !backgroundDeadline) {
            backgroundElapsed.start();
            backgroundDeadline = QDateTime::currentMSecsSinceEpoch() + 60000;
            backgroundLock.start(60000);
        }
    });
    view->rootContext()->setContextProperty("keyfish", &backend);
    view->setSource(SailfishApp::pathTo("qml/harbour-keyfish.qml"));
    view->show();
    return app->exec();
}

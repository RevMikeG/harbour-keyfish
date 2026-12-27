#include "backend.h"
#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <sys/resource.h>

int main(int argc, char *argv[]) {
    struct rlimit limit = {0, 0};
    setrlimit(RLIMIT_CORE, &limit);
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QCoreApplication::setOrganizationName("uk.mikegreen");
    QCoreApplication::setApplicationName("Keyfish");
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    KeyfishBackend backend;
    QObject::connect(app.data(), &QGuiApplication::applicationStateChanged, &backend,
                     [&backend](Qt::ApplicationState state) {
                         if (state != Qt::ApplicationActive && backend.unlocked()) backend.lock();
                     });
    view->rootContext()->setContextProperty("keyfish", &backend);
    view->setSource(SailfishApp::pathTo("qml/harbour-keyfish.qml"));
    view->show();
    return app->exec();
}

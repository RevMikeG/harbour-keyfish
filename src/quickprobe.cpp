#include "quickprobe.h"
#include "quickclient.h"
#include <QCoreApplication>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>

// Non-secret diagnostic: checks service attestation and status only.
int keyfishQuickProbeMain(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName("uk.mikegreen");
    QCoreApplication::setApplicationName("Keyfish");
    QuickClient client;
    QObject::connect(&client, &QuickClient::failed, &app, [&app](const QString &) {
        std::fputs("FAIL quick service identity or connection\\n", stderr); app.exit(1);
    });
    QObject::connect(&client, &QuickClient::finished, &app, [&app](const QJsonObject &response) {
        if (response.value("ok").toBool() && response.value("configured").isBool() && response.value("available").isBool()) {
            std::fputs("PASS quick service identity and status\\n", stdout); app.exit(0);
        } else { std::fputs("FAIL quick service status\\n", stderr); app.exit(1); }
    });
    QTimer::singleShot(0, &client, [&client]() {
        const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quick.sock";
        if (!client.request(path, QJsonObject{{"kind","status"}})) QCoreApplication::exit(1);
    });
    return app.exec();
}

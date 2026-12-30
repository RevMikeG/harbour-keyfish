#include "../src/quickclient.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <cassert>
#include <iostream>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    assert(temp.isValid());
    QLocalServer fake;
    assert(fake.listen(temp.path() + "/fake.sock"));
    QLocalSocket *accepted = nullptr;
    bool received = false, rejected = false;
    QObject::connect(&fake, &QLocalServer::newConnection, [&]() {
        accepted = fake.nextPendingConnection();
        if (accepted) {
            QObject::connect(accepted, &QLocalSocket::readyRead, [&]() {
                if (accepted && !accepted->readAll().isEmpty()) received = true;
            });
        }
    });
    QuickClient client;
    QEventLoop loop;
    QObject::connect(&client, &QuickClient::failed, [&](const QString &) { rejected = true; loop.quit(); });
    QObject::connect(&client, &QuickClient::finished, [&](const QJsonObject &) { loop.quit(); });
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    assert(client.request(temp.path() + "/fake.sock",
                          QJsonObject{{"kind","setup"},{"pin","123456"},{"password","synthetic"}}));
    loop.exec();
    QCoreApplication::processEvents();
    if (accepted && accepted->bytesAvailable()) received = true;
    assert(rejected);
    assert(!received);
    std::cout << "Untrusted quick service received no test credentials\\n";
}

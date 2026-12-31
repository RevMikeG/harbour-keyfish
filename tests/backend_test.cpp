#include "../src/backend.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cassert>
#include <iostream>

int main(int argc, char **argv) {
    QTemporaryDir root;
    assert(root.isValid());
    qputenv("XDG_DATA_HOME", root.path().toUtf8());
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName("keyfish-test");
    QCoreApplication::setApplicationName("isolated");
    const QString data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    assert(QDir::cleanPath(data).startsWith(QDir::cleanPath(root.path()) + "/"));
    const QString password = "synthetic test password";
    const QString exportPath = root.path() + "/synthetic.json";
    QFile input(exportPath);
    assert(input.open(QIODevice::WriteOnly));
    const QByteArray json = R"({"version":1,"entries":[
      {"content":{"uri":"otpauth://totp/Example%3Afirst?secret=MY======&issuer=Example"}},
      {"content":{"uri":"otpauth://totp/Example%3Asecond?secret=MY======&issuer=Example"}},
      {"content":{"uri":"otpauth://hotp/unsupported?secret=MY======"}}
    ]})";
    assert(input.write(json) == json.size()); input.close();
    KeyfishBackend original;
    assert(!original.exists());
    assert(original.create(password));
    assert(original.importFile(exportPath));
    assert(original.accounts().size() == 2);
    assert(original.importFile(exportPath));
    assert(original.accounts().size() == 2);
    original.lock();
    assert(!original.unlock("wrong password"));
    assert(original.unlock(password));
    assert(original.accounts().size() == 2);
    original.lock();
    const QString vault = data + "/vault.kf";
    const QString backup = root.path() + "/backup.kf";
    assert(QFile::copy(vault, backup));
    KeyfishBackend restore;
    assert(!restore.restoreBackup(backup, password));
    assert(QFile::rename(vault, root.path() + "/original.kf"));
    assert(!restore.restoreBackup(backup, "wrong password"));
    assert(!restore.exists());
    const QString tamperedPath = root.path() + "/tampered.kf";
    assert(QFile::copy(backup, tamperedPath));
    QFile tampered(tamperedPath);
    assert(tampered.open(QIODevice::ReadWrite));
    assert(tampered.seek(tampered.size() - 1));
    char byte = 0;
    assert(tampered.read(&byte, 1) == 1);
    byte ^= 1;
    assert(tampered.seek(tampered.size() - 1));
    assert(tampered.write(&byte, 1) == 1);
    tampered.close();
    assert(!restore.restoreBackup(tamperedPath, password));
    assert(!restore.exists());
    assert(restore.restoreBackup(backup, password));
    assert(restore.unlock(password));
    assert(restore.accounts().size() == 2);
    const QString newPassword = "another synthetic password";
    assert(!restore.changePassword("incorrect password", newPassword));
    assert(!restore.changePassword(password, "too short"));
    restore.lock();
    assert(restore.unlock(password));
    assert(restore.accounts().size() == 2);
    assert(restore.changePassword(password, newPassword));
    restore.lock();
    assert(!restore.unlock(password));
    assert(restore.unlock(newPassword));
    assert(restore.accounts().size() == 2);
    restore.lock();
    const QString moved = root.path() + "/changed.kf";
    assert(QFile::rename(vault, moved));
    assert(restore.restoreBackup(backup, password));
    assert(restore.unlock(password));
    assert(restore.accounts().size() == 2);
    restore.lock();
    std::cout << "Isolated import, restore and password-change tests passed\n";
}

#pragma once
#include "otpauth.h"
#include <QByteArray>
#include <QStringList>
#include <vector>

namespace keyfish {
struct ProtonImport {
    std::vector<OtpEntry> entries;
    // Only entry positions and generic reasons; never secret-bearing input.
    QStringList errors;
};
// Reads an unencrypted Proton Authenticator JSON export. Throws on invalid
// document structure. Individual unsupported entries are reported by index.
ProtonImport importProtonJson(const QByteArray &json);
}

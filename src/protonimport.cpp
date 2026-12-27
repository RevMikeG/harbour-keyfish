#include "protonimport.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <stdexcept>

namespace keyfish {
ProtonImport importProtonJson(const QByteArray &json) {
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        throw std::invalid_argument("Invalid JSON document");
    const QJsonObject root = document.object();
    if (!root.value("version").isDouble() || root.value("version").toDouble() != 1.0 || !root.value("entries").isArray())
        throw std::invalid_argument("Unsupported Proton export format");
    ProtonImport result;
    const QJsonArray entries = root.value("entries").toArray();
    for (int i = 0; i < entries.size(); ++i) {
        const QJsonValue entry = entries.at(i);
        if (!entry.isObject() || !entry.toObject().value("content").isObject()) {
            result.errors << QString("Entry %1: invalid content").arg(i + 1);
            continue;
        }
        const QJsonObject content = entry.toObject().value("content").toObject();
        const QJsonValue uri = content.value("uri");
        if (!uri.isString()) {
            result.errors << QString("Entry %1: missing URI").arg(i + 1);
            continue;
        }
        try {
            result.entries.push_back(parseTotpUri(uri.toString().toUtf8().toStdString()));
        } catch (const std::invalid_argument &) {
            result.errors << QString("Entry %1: unsupported or invalid OTP").arg(i + 1);
        }
    }
    return result;
}
}

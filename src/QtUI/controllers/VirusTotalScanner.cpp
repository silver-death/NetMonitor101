#include "QtUI/controllers/VirusTotalScanner.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QUrl>

namespace netmon::ui {

namespace {

constexpr char kSettingsKey[] = "virustotal/apiKey";

// Streams the file through SHA-256; returns lowercase hex, or empty on error.
QString HashFileSha256(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return {};
    }
    return QString::fromLatin1(hash.result().toHex());
}

} // namespace

VirusTotalScanner::VirusTotalScanner(QObject* parent) : QObject(parent) {}

QString VirusTotalScanner::storedApiKey() {
    return QSettings().value(kSettingsKey).toString().trimmed();
}

void VirusTotalScanner::storeApiKey(const QString& key) {
    QSettings().setValue(kSettingsKey, key.trimmed());
}

bool VirusTotalScanner::hasApiKey() {
    return !storedApiKey().isEmpty();
}

void VirusTotalScanner::scanFile(const QString& appName, const QString& filePath) {
    const QString apiKey = storedApiKey();
    if (apiKey.isEmpty()) {
        emit scanFinished(appName,
            "No VirusTotal API key configured. Add one in Settings → Integrations.",
            false);
        return;
    }

    const QString sha256 = HashFileSha256(filePath);
    if (sha256.isEmpty()) {
        emit scanFinished(appName,
            "Could not read the executable (missing or access denied).", false);
        return;
    }

    QNetworkRequest request(QUrl("https://www.virustotal.com/api/v3/files/" + sha256));
    request.setRawHeader("x-apikey", apiKey.toUtf8());
    request.setRawHeader("accept", "application/json");

    QNetworkReply* reply = network_.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, appName] {
        reply->deleteLater();

        const int httpStatus =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (httpStatus == 401 || httpStatus == 403) {
            emit scanFinished(appName,
                "VirusTotal rejected the API key. Check it in Settings.", false);
            return;
        }
        if (httpStatus == 404) {
            emit scanFinished(appName,
                "File not in the VirusTotal database (hash unknown).", false);
            return;
        }
        if (httpStatus == 429) {
            emit scanFinished(appName,
                "VirusTotal rate limit reached. Try again in a minute.", false);
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit scanFinished(appName,
                "Network error while contacting VirusTotal: " + reply->errorString(),
                false);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonObject stats = doc.object()["data"].toObject()["attributes"]
                                      .toObject()["last_analysis_stats"].toObject();
        const int malicious = stats["malicious"].toInt();
        const int suspicious = stats["suspicious"].toInt();
        const int harmless = stats["harmless"].toInt();
        const int undetected = stats["undetected"].toInt();
        const int total = malicious + suspicious + harmless + undetected;

        QString verdict;
        const bool flagged = malicious > 0 || suspicious > 0;
        if (flagged) {
            verdict = QString("%1 of %2 engines flagged this file (%3 malicious, %4 suspicious).")
                          .arg(malicious + suspicious).arg(total)
                          .arg(malicious).arg(suspicious);
        } else {
            verdict = QString("Clean: 0 of %1 engines flagged this file.").arg(total);
        }
        emit scanFinished(appName, verdict, flagged);
    });
}

} // namespace netmon::ui

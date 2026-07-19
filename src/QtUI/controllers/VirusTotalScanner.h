#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

namespace netmon::ui {

// Looks up executables on VirusTotal by SHA-256 hash (API v3). Only the
// hash is sent -- the file itself is never uploaded. Requires the user's
// own API key (free tier works), entered on the Settings page.
//
// The key is stored via QSettings (per-user registry). Note: that storage
// is plaintext; acceptable for a free-tier VT key, but worth knowing.
class VirusTotalScanner : public QObject {
    Q_OBJECT
public:
    explicit VirusTotalScanner(QObject* parent = nullptr);

    static QString storedApiKey();
    static void storeApiKey(const QString& key);
    static bool hasApiKey();

public slots:
    // Hashes the file and queries VirusTotal. Results arrive via
    // scanFinished (verdict is a ready-to-display sentence).
    void scanFile(const QString& appName, const QString& filePath);

signals:
    void scanFinished(const QString& appName, const QString& verdict, bool malicious);

private:
    QNetworkAccessManager network_;
};

} // namespace netmon::ui

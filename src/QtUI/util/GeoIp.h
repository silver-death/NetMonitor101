#pragma once

#include <QString>
#include <QtGlobal>

#include <optional>
#include <vector>

namespace netmon::ui {

struct GeoLocation {
    double lat = 0.0;
    double lng = 0.0;
    QString iso;      // ISO-3166 alpha-2, e.g. "US"
    QString country;  // display name
    bool isLocal = false;
};

// Offline IP geolocation. Works with zero downloads out of the box using a
// built-in table of well-known provider/CDN ranges (Cloudflare, Google,
// AWS, Azure, Akamai, Meta, Fastly...) mapped to a country, plus country
// centroid coordinates.
//
// For full coverage it can additionally load a DB-IP "IP to Country Lite"
// CSV (startIp,endIp,ISO) if one is placed at data/geoip-country.csv next to
// the executable -- that augments the built-in table without any code change.
class GeoIp {
public:
    static GeoIp& instance();

    // Resolves a remote address string. Returns nullopt for addresses that
    // can't be placed (unknown public IPv6, or public IPv4 outside the
    // known ranges when no CSV is loaded). Private/loopback addresses return
    // a location with isLocal = true.
    std::optional<GeoLocation> resolve(const QString& address) const;

    bool hasExtendedDatabase() const noexcept { return extendedLoaded_; }

    struct Range { quint32 start; quint32 end; QString iso; };

private:
    GeoIp();

    void loadExtendedCsv();

    std::vector<Range> builtinRanges_;   // provider ranges (sorted)
    std::vector<Range> extendedRanges_;  // optional DB-IP CSV (sorted)
    bool extendedLoaded_ = false;

    std::optional<GeoLocation> forIso(const QString& iso) const;
};

} // namespace netmon::ui

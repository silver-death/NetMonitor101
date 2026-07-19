#include "QtUI/util/GeoIp.h"

#include <QCoreApplication>
#include <QFile>
#include <QHash>
#include <QHostAddress>
#include <QTextStream>

#include <algorithm>

namespace netmon::ui {

namespace {

// Country centroid coordinates + display names (subset covering the common
// destinations; expand freely). Keyed by ISO alpha-2.
struct Centroid { double lat; double lng; const char* name; };

const QHash<QString, Centroid>& centroids() {
    static const QHash<QString, Centroid> c = {
        {"US",{39.8,-98.6,"United States"}}, {"CA",{56.1,-106.3,"Canada"}},
        {"GB",{54.0,-2.0,"United Kingdom"}}, {"IE",{53.4,-8.0,"Ireland"}},
        {"FR",{46.6,2.2,"France"}},          {"DE",{51.2,10.4,"Germany"}},
        {"NL",{52.1,5.3,"Netherlands"}},     {"ES",{40.0,-3.7,"Spain"}},
        {"IT",{42.8,12.8,"Italy"}},          {"SE",{60.1,18.6,"Sweden"}},
        {"CH",{46.8,8.2,"Switzerland"}},     {"PL",{51.9,19.1,"Poland"}},
        {"RU",{61.5,105.3,"Russia"}},        {"UA",{48.4,31.2,"Ukraine"}},
        {"JP",{36.2,138.3,"Japan"}},         {"CN",{35.9,104.2,"China"}},
        {"KR",{35.9,127.8,"South Korea"}},   {"SG",{1.35,103.8,"Singapore"}},
        {"IN",{22.6,79.0,"India"}},          {"AU",{-25.3,133.8,"Australia"}},
        {"BR",{-14.2,-51.9,"Brazil"}},       {"MX",{23.6,-102.5,"Mexico"}},
        {"ZA",{-30.6,22.9,"South Africa"}},  {"AE",{23.4,53.8,"UAE"}},
        {"MA",{31.8,-7.1,"Morocco"}},        {"TR",{38.9,35.2,"Turkey"}},
        {"NO",{60.5,8.5,"Norway"}},          {"FI",{63.2,25.8,"Finland"}},
        {"DK",{56.3,9.5,"Denmark"}},         {"BE",{50.5,4.5,"Belgium"}},
        {"AT",{47.5,14.6,"Austria"}},        {"HK",{22.3,114.2,"Hong Kong"}},
        {"TW",{23.7,121.0,"Taiwan"}},        {"PT",{39.4,-8.2,"Portugal"}},
    };
    return c;
}

quint32 ipv4ToUint(const QString& ip, bool& ok) {
    QHostAddress addr(ip);
    ok = (addr.protocol() == QAbstractSocket::IPv4Protocol);
    return ok ? addr.toIPv4Address() : 0;
}

quint32 cidr(quint8 a, quint8 b, quint8 c, quint8 d) {
    return (quint32(a) << 24) | (quint32(b) << 16) | (quint32(c) << 8) | d;
}

// Adds a CIDR block (a.b.c.d/prefix) to the range list.
void addCidr(std::vector<GeoIp::Range>& v, quint8 a, quint8 b, quint8 c, quint8 d,
             int prefix, const char* iso) {
    const quint32 base = cidr(a, b, c, d);
    const quint32 mask = prefix == 0 ? 0 : (0xFFFFFFFFu << (32 - prefix));
    v.push_back({base & mask, (base & mask) | ~mask, QString::fromLatin1(iso)});
}

} // namespace

GeoIp& GeoIp::instance() {
    static GeoIp geo;
    return geo;
}

GeoIp::GeoIp() {
    // Well-known provider / CDN ranges -> country. Most desktop traffic goes
    // to these, so the map lights up meaningfully with no external database.
    auto& r = builtinRanges_;
    // Cloudflare (US-anchored anycast)
    addCidr(r,104,16,0,0,13,"US"); addCidr(r,172,64,0,0,13,"US");
    addCidr(r,162,158,0,0,15,"US"); addCidr(r,198,41,128,0,17,"US");
    addCidr(r,141,101,64,0,18,"US"); addCidr(r,108,162,192,0,18,"US");
    // Google
    addCidr(r,8,8,8,0,24,"US"); addCidr(r,8,8,4,0,24,"US");
    addCidr(r,142,250,0,0,15,"US"); addCidr(r,172,217,0,0,16,"US");
    addCidr(r,216,58,192,0,19,"US"); addCidr(r,74,125,0,0,16,"US");
    addCidr(r,34,0,0,0,9,"US"); addCidr(r,35,190,0,0,15,"US");
    // Microsoft / Azure
    addCidr(r,13,64,0,0,11,"US"); addCidr(r,20,0,0,0,8,"US");
    addCidr(r,40,64,0,0,10,"US"); addCidr(r,52,96,0,0,12,"US");
    addCidr(r,104,40,0,0,13,"US"); addCidr(r,131,253,0,0,16,"US");
    // Amazon AWS
    addCidr(r,3,0,0,0,8,"US"); addCidr(r,54,0,0,0,8,"US");
    addCidr(r,18,0,0,0,8,"US"); addCidr(r,52,0,0,0,10,"US");
    // Akamai
    addCidr(r,23,0,0,0,12,"US"); addCidr(r,104,64,0,0,10,"US");
    addCidr(r,184,24,0,0,13,"US"); addCidr(r,2,16,0,0,13,"DE");
    // Meta / Facebook
    addCidr(r,157,240,0,0,16,"US"); addCidr(r,31,13,24,0,21,"IE");
    addCidr(r,69,63,176,0,20,"US"); addCidr(r,173,252,64,0,18,"US");
    // Fastly / Netflix / others
    addCidr(r,151,101,0,0,16,"US"); addCidr(r,45,57,0,0,17,"US");
    // A few regional hints
    addCidr(r,213,152,160,0,20,"NL"); addCidr(r,185,60,216,0,22,"IE");
    addCidr(r,88,221,0,0,16,"US");    addCidr(r,193,0,0,0,10,"NL");

    std::sort(builtinRanges_.begin(), builtinRanges_.end(),
              [](const Range& a, const Range& b) { return a.start < b.start; });

    loadExtendedCsv();
}

void GeoIp::loadExtendedCsv() {
    const QString path = QCoreApplication::applicationDirPath() + "/data/geoip-country.csv";
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        // DB-IP lite format: "startIp","endIp","ISO"
        QStringList parts = line.split(',');
        if (parts.size() < 3) continue;
        for (QString& p : parts) p.remove('"').remove(' ');
        bool ok1 = false, ok2 = false;
        const quint32 s = ipv4ToUint(parts[0], ok1);
        const quint32 e = ipv4ToUint(parts[1], ok2);
        if (ok1 && ok2 && parts[2].size() == 2) {
            extendedRanges_.push_back({s, e, parts[2].toUpper()});
        }
    }
    std::sort(extendedRanges_.begin(), extendedRanges_.end(),
              [](const Range& a, const Range& b) { return a.start < b.start; });
    extendedLoaded_ = !extendedRanges_.empty();
}

std::optional<GeoLocation> GeoIp::forIso(const QString& iso) const {
    auto it = centroids().find(iso);
    if (it == centroids().end()) {
        return std::nullopt;
    }
    GeoLocation loc;
    loc.iso = iso;
    loc.lat = it->lat;
    loc.lng = it->lng;
    loc.country = it->name;
    return loc;
}

std::optional<GeoLocation> GeoIp::resolve(const QString& address) const {
    if (address.isEmpty()) return std::nullopt;

    // Local / private / loopback.
    QHostAddress addr(address);
    if (addr.isLoopback() || addr.isLinkLocal() ||
        address.startsWith("10.") || address.startsWith("192.168.") ||
        address.startsWith("169.254.") || address.startsWith("fc") ||
        address.startsWith("fd") || address == "0.0.0.0" || address == "::") {
        GeoLocation loc; loc.isLocal = true; loc.country = "Local Network"; loc.iso = "LAN";
        return loc;
    }
    if (address.startsWith("172.")) {
        const int second = address.section('.', 1, 1).toInt();
        if (second >= 16 && second <= 31) {
            GeoLocation loc; loc.isLocal = true; loc.country = "Local Network"; loc.iso = "LAN";
            return loc;
        }
    }

    bool ok = false;
    const quint32 ip = ipv4ToUint(address, ok);
    if (!ok) return std::nullopt; // IPv6 public: not placed without a full DB

    auto lookup = [&](const std::vector<Range>& ranges) -> QString {
        // Binary search: last range with start <= ip.
        auto it = std::upper_bound(ranges.begin(), ranges.end(), ip,
            [](quint32 value, const Range& r) { return value < r.start; });
        if (it == ranges.begin()) return {};
        --it;
        return (ip <= it->end) ? it->iso : QString();
    };

    // Prefer the fuller extended database when available.
    QString iso = lookup(extendedRanges_);
    if (iso.isEmpty()) iso = lookup(builtinRanges_);
    if (iso.isEmpty()) return std::nullopt;

    return forIso(iso);
}

} // namespace netmon::ui

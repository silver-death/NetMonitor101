#include "QtUI/util/AppIconProvider.h"

#include <QImage>

#include <windows.h>
#include <shellapi.h>

namespace netmon::ui {

namespace {

// Converts a Win32 HICON to a premultiplied ARGB QImage.
QImage imageFromHICON(HICON icon) {
    if (icon == nullptr) return {};

    ICONINFO info{};
    if (!GetIconInfo(icon, &info)) return {};

    BITMAP bm{};
    GetObject(info.hbmColor, sizeof(bm), &bm);
    const int w = bm.bmWidth;
    const int h = bm.bmHeight;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;   // negative => top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    QImage image(w, h, QImage::Format_ARGB32);
    HDC dc = GetDC(nullptr);
    // GetDIBits yields BGRA, which matches QImage::Format_ARGB32 memory
    // layout on little-endian Windows.
    GetDIBits(dc, info.hbmColor, 0, static_cast<UINT>(h), image.bits(), &bmi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);

    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);

    // Some icons report no alpha at all (fully transparent); treat those as
    // opaque so they don't vanish.
    bool hasAlpha = false;
    for (int y = 0; y < h && !hasAlpha; ++y) {
        const auto* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            if (qAlpha(line[x]) != 0) { hasAlpha = true; break; }
        }
    }
    if (!hasAlpha) {
        image.reinterpretAsFormat(QImage::Format_RGB32);
        image = image.convertToFormat(QImage::Format_ARGB32);
    }
    return image;
}

} // namespace

AppIconProvider& AppIconProvider::instance() {
    static AppIconProvider provider;
    return provider;
}

QPixmap AppIconProvider::iconForPath(const QString& exePath, int size) {
    if (exePath.isEmpty()) return {};

    const QString key = QString("%1|%2").arg(exePath).arg(size);
    if (auto it = cache_.constFind(key); it != cache_.constEnd()) {
        return it.value();
    }

    QPixmap result;
    SHFILEINFOW sfi{};
    const std::wstring wide = exePath.toStdWString();
    if (SHGetFileInfoW(wide.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON)) {
        const QImage img = imageFromHICON(sfi.hIcon);
        DestroyIcon(sfi.hIcon);
        if (!img.isNull()) {
            result = QPixmap::fromImage(
                img.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }

    cache_.insert(key, result); // cache even nulls to avoid repeated lookups
    return result;
}

void AppIconProvider::clearCache() {
    cache_.clear();
}

} // namespace netmon::ui

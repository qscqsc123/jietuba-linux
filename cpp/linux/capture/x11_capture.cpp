#include "x11_capture.h"
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

#ifdef Q_OS_LINUX
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#ifdef JIETUBA_HAS_XFIXES
#include <X11/extensions/Xfixes.h>
#endif
#include <array>
#include <bit>
#include <memory>
#endif

bool X11Capture::available() {
#ifdef Q_OS_LINUX
    return QGuiApplication::platformName() == QLatin1String("xcb");
#else
    return false;
#endif
}

CaptureResult X11Capture::capture(const QString &output, const std::atomic_bool &cancelled) {
#ifndef Q_OS_LINUX
    Q_UNUSED(output); Q_UNUSED(cancelled);
    return {{}, QStringLiteral("X11"), QStringLiteral("X11 support not compiled")};
#else
    if (!available()) {
        return {{}, QStringLiteral("X11"), QStringLiteral("Not running on X11/Xorg")};
    }
    
    // 查找指定输出对应的屏幕几何
    QRect geometry;
    for (auto *screen : QGuiApplication::screens()) {
        if (screen->name() == output) {
            geometry = screen->geometry();
            break;
        }
    }
    
    if (geometry.isEmpty()) {
        return {{}, QStringLiteral("X11"), QStringLiteral("Screen '%1' not found").arg(output)};
    }
    
    return captureX11Region(geometry, cancelled);
#endif
}

CaptureResult X11Capture::captureRegion(const QString &output, const QRect &region, 
                                       const QRect &outputGeometry, const std::atomic_bool &cancelled) {
#ifndef Q_OS_LINUX
    Q_UNUSED(output); Q_UNUSED(region); Q_UNUSED(outputGeometry); Q_UNUSED(cancelled);
    return {{}, QStringLiteral("X11"), QStringLiteral("X11 support not compiled")};
#else
    if (!available()) {
        return {{}, QStringLiteral("X11"), QStringLiteral("Not running on X11/Xorg")};
    }
    
    if (region.isEmpty() || !outputGeometry.contains(region)) {
        return {{}, QStringLiteral("X11"), QStringLiteral("Invalid region coordinates")};
    }
    
    return captureX11Region(region, cancelled);
#endif
}

CaptureResult X11Capture::captureX11Region(const QRect &region, const std::atomic_bool &cancelled) {
#ifndef Q_OS_LINUX
    Q_UNUSED(region); Q_UNUSED(cancelled);
    return {{}, QStringLiteral("X11"), QStringLiteral("X11 support not compiled")};
#else
    const QString name = QStringLiteral("X11 XGetImage");
    
    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        return {{}, name, QStringLiteral("无法打开 X11 显示连接")};
    }
    
    Window root = DefaultRootWindow(display);
    
    // 检查取消
    if (cancelled.load()) {
        XCloseDisplay(display);
        return {{}, name, QStringLiteral("已取消")};
    }
    
    // 使用 XGetImage 捕获指定区域
    XImage *ximage = XGetImage(display, root, region.x(), region.y(), 
                               region.width(), region.height(), AllPlanes, ZPixmap);
    
    if (!ximage) {
        XCloseDisplay(display);
        return {{}, name, QStringLiteral("XGetImage 失败")};
    }
    
    std::unique_ptr<XImage, decltype([](XImage *image) { XDestroyImage(image); })> pixels(ximage);
#ifdef JIETUBA_HAS_XFIXES
    // Sample the cursor next to the screen grab, before converting the frame on the CPU.
    std::unique_ptr<XFixesCursorImage, decltype(&XFree)> cursor(nullptr, XFree);
    int eventBase, errorBase;
    if (includeCursor_ && XFixesQueryExtension(display, &eventBase, &errorBase))
        cursor.reset(XFixesGetCursorImage(display));
#endif
    std::array<XColor, 256> palette{};
    const bool indexed = ximage->depth <= 8 && !ximage->red_mask && !ximage->green_mask && !ximage->blue_mask;
    if (indexed) {
        const int colors = 1 << ximage->depth;
        for (int i = 0; i < colors; ++i) palette[i].pixel = i;
        XQueryColors(display, DefaultColormap(display, DefaultScreen(display)), palette.data(), colors);
    }
    XCloseDisplay(display);

    QImage image(region.size(), QImage::Format_RGB32);
    if (image.isNull()) return {{}, name, QStringLiteral("生成的图像无效")};
    const bool direct = ximage->bits_per_pixel == 32 && ximage->red_mask == 0xff0000 &&
        ximage->green_mask == 0xff00 && ximage->blue_mask == 0xff &&
        ximage->byte_order == (std::endian::native == std::endian::little ? LSBFirst : MSBFirst);
    const auto channel = [](unsigned long pixel, unsigned long mask) {
        if (!mask) return 0;
        const auto shift = std::countr_zero(mask);
        return int(((pixel & mask) >> shift) * 255ULL / (mask >> shift));
    };
    for (int y = 0; y < image.height(); ++y) {
        if (cancelled.load()) return {{}, name, QStringLiteral("已取消")};
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        const auto *source = reinterpret_cast<const QRgb *>(ximage->data + y * ximage->bytes_per_line);
        for (int x = 0; x < image.width(); ++x) {
            if (direct) line[x] = source[x] | 0xff000000;
            else {
                const auto pixel = XGetPixel(ximage, x, y);
                if (indexed) {
                    const auto &color = palette[pixel & 0xff];
                    line[x] = qRgb(color.red >> 8, color.green >> 8, color.blue >> 8);
                } else {
                    line[x] = qRgb(channel(pixel, ximage->red_mask), channel(pixel, ximage->green_mask),
                                   channel(pixel, ximage->blue_mask));
                }
            }
        }
    }

#ifdef JIETUBA_HAS_XFIXES
    if (cursor) {
        const QPoint origin(cursor->x - cursor->xhot - region.x(), cursor->y - cursor->yhot - region.y());
        if (image.rect().intersects(QRect(origin, QSize(cursor->width, cursor->height)))) {
            QImage cursorImage(cursor->width, cursor->height, QImage::Format_ARGB32_Premultiplied);
            if (!cursorImage.isNull()) {
                for (int y = 0; y < cursorImage.height(); ++y) {
                    auto *line = reinterpret_cast<QRgb *>(cursorImage.scanLine(y));
                    for (int x = 0; x < cursorImage.width(); ++x) line[x] = cursor->pixels[y * cursor->width + x];
                }
                QPainter painter(&image);
                painter.drawImage(origin, cursorImage);
            }
        }
    }
#endif
    return {image, name, {}};
#endif
}

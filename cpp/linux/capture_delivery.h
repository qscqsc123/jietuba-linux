#pragma once
#include "linux_settings.h"
#include "core/save.h"
#include "core/file_names.h"
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QMessageBox>
#include <QMimeData>
#include <QPointer>
#include <QSaveFile>
#include <QUrl>
#include <QtConcurrentRun>

// 截图、长图和贴图共用交付路径；先独占文件名，再写入编码后的图片。
// Share file reservation and clipboard formats across stills, stitched captures and pins.
namespace LinuxCaptureDelivery {
inline QString stem(const LinuxSettings &s, const QString &prefix = {}) {
    return prefix + jietuba::file_names::render(s.captureNamePattern());
}
inline QString save(const QImage &image, const QString &directory, const QString &name, const QString &format,
                    const QByteArray &encoded = {}) {
    if (image.isNull() || !QDir().mkpath(directory)) return {};
    QString path;
    try { path = jietuba::SaveService::claim_first_free(QDir(directory).filePath(name), "." + format); }
    catch (const std::exception &) { return {}; }
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        const bool written = encoded.isEmpty() ? image.save(&file, format.toLatin1().constData())
                                               : file.write(encoded) == encoded.size();
        if (written && file.commit()) return path;
    }
    file.cancelWriting(); jietuba::SaveService::cleanup_failed_placeholder(path); return {};
}
inline QString save(const LinuxSettings &s, const QImage &image, const QString &prefix = {}) {
    return save(image, s.saveDirectory(), stem(s, prefix), s.imageFormat());
}
inline void publish(const QImage &image, const QByteArray &png, const QString &path) {
    auto *mime = new QMimeData;
    mime->setImageData(image); mime->setData("image/png",png);
    if (!path.isEmpty()) mime->setUrls({QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath())});
    QApplication::clipboard()->setMimeData(mime);
}
inline bool copy(const QImage &image, const QString &path = {}) {
    const auto png = jietuba::SaveService::encode_image(image, QStringLiteral("PNG"));
    if (png.isEmpty()) return false;
    publish(image, png, path);
    return true;
}
inline bool writeOriginal(const QString &path, const QImage &base, const QImage &result) {
    if (path.isEmpty() || base.isNull() || base == result
        || base.convertToFormat(QImage::Format_ARGB32) == result.convertToFormat(QImage::Format_ARGB32)) return true;
    try { return bool(jietuba::SaveService::save_beside(base, path, "original")); }
    catch (const std::exception &) { return false; }
}
inline void warnOriginalSaveFailed(QWidget *parent) {
    QMessageBox::warning(parent,QStringLiteral("保存原图失败"),QStringLiteral("标注图片已保存，未能写入原图副本。"));
}
inline void saveOriginal(const QString &path, const QImage &base, const QImage &result, QWidget *parent) {
    if (!writeOriginal(path, base, result)) warnOriginalSaveFailed(parent);
}

struct CopyOptions {
    QString directory, name, format;
    bool autoSave = false, fileUrl = false;
};

inline void copyAsync(QImage image, QImage original, CopyOptions options) {
    struct Delivery { QByteArray png; QString path; bool originalSaved = true; };
    auto *clipboard = QApplication::clipboard();
    auto *watcher = new QFutureWatcher<Delivery>(clipboard);
    static QPointer<QFutureWatcher<Delivery>> latest;
    latest = watcher;
    // A newer clipboard operation takes precedence over a pending screenshot.
    const QPointer<const QMimeData> previous = clipboard->mimeData();
    const bool wayland = QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    QObject::connect(clipboard, &QClipboard::dataChanged, watcher, [watcher, clipboard, previous, wayland] {
        if (latest != watcher) return;
        const auto *current = clipboard->mimeData();
        // Wayland also notifies on focus changes, including offers of the same selection.
        if (wayland && (current == previous || !current || current->formats().isEmpty())) return;
        latest.clear();
    });
    QObject::connect(watcher, &QFutureWatcher<Delivery>::finished, watcher, [watcher, image, options] {
        const auto delivery = watcher->result();
        const bool publishCopy = latest == watcher;
        if (publishCopy) latest.clear();
        watcher->deleteLater();
        if (publishCopy && !delivery.png.isEmpty())
            publish(image, delivery.png, options.fileUrl ? delivery.path : QString());
        if (publishCopy && delivery.png.isEmpty())
            QMessageBox::warning(nullptr, QStringLiteral("复制失败"), QStringLiteral("无法生成剪贴板图片。"));
        if (options.autoSave && delivery.path.isEmpty())
            QMessageBox::warning(nullptr, QStringLiteral("自动保存失败"), QStringLiteral("未能写入保存目录。"));
        if (!delivery.originalSaved) warnOriginalSaveFailed(nullptr);
    });
    watcher->setFuture(QtConcurrent::run([image = std::move(image), original = std::move(original), options = std::move(options)] {
        Delivery delivery;
        delivery.png = jietuba::SaveService::encode_image(image, QStringLiteral("PNG"));
        if (options.autoSave) {
            // For PNG autosave, reuse the lossless clipboard encoding.
            delivery.path = save(image, options.directory, options.name, options.format,
                                 options.format == "png" ? delivery.png : QByteArray());
            delivery.originalSaved = writeOriginal(delivery.path, original, image);
        }
        return delivery;
    }));
}
} // namespace LinuxCaptureDelivery

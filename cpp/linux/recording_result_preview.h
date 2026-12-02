#pragma once
#include <QElapsedTimer>
#include <QLabel>
#include <QImage>
#include <QTimer>
#include <QWidget>
#include <utility>
class QMediaPlayer;
class QSlider;
class LinuxGifFrames;
namespace jietuba { class RangeSlider; }

/**
 * 无损帧显示控件：按显示器实际 DPR 适配可用空间，保持原始宽高比且不放大原帧。
 * 与 GIF/MP4 解码器分离，调整窗口只改变显示尺寸，不改变文件或解码后的原生像素。
 * Frame display fitted at the monitor DPR, preserving aspect ratio without upscaling.
 * Resizing affects presentation only, never the saved file or decoded native pixels.
 */
class LinuxGifPreviewLabel final : public QLabel {
public:
    explicit LinuxGifPreviewLabel(QWidget *parent = nullptr);
    void setFrame(const QImage &frame);
    static QPixmap fittedPixmap(const QImage &frame, const QSize &logicalSize, qreal dpr);
protected:
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;
private:
    void fit();
    QImage frame_;
};

// Preview the stored source frames while export is pending. GIF supports trimming,
// and MP4 plays the recorded WAV alongside the frame timeline.
class LinuxRecordingResultPreview final : public QWidget {
    Q_OBJECT
public:
    LinuxRecordingResultPreview(const LinuxGifFrames &frames, bool mp4, const QString &audioPath, QWidget *parent);
    void togglePlayback();
    void pausePlayback();
    bool isPlaying() const;
    std::pair<int, int> trimRange() const;
    QImage currentFrame() const { return currentFrame_; }
    struct ResultLayout {QRect preview; QRect toolbar;};
    static ResultLayout resultLayout(const QRect &available,const QSize &content,const QSize &toolbar);
signals:
    void playingChanged(bool playing);
    void framePresented(const QSize &nativeSize);
private:
    void seekGif(int frame);
    void advanceGif();
    void updateGifStatus();
    int gifFrameDelay() const;
    void showFrame(int index);
    void seekVideo(qint64 milliseconds);
    void advanceVideo();
    void updateVideoPosition(qint64 milliseconds);
    void reportError(const QString &reason);
    LinuxGifPreviewLabel *image_;
    QLabel *status_;
    QLabel *trimStart_ = nullptr;
    QLabel *trimEnd_ = nullptr;
    jietuba::RangeSlider *trimSlider_ = nullptr;
    const LinuxGifFrames &frames_;
    const bool mp4_;
    QTimer playbackTimer_;
    int currentIndex_ = -1;
    QSlider *timeline_ = nullptr;
    QElapsedTimer videoClock_;
    qint64 videoDuration_ = 0, videoPosition_ = 0;
    QMediaPlayer *player_ = nullptr;
    QImage currentFrame_;
    bool failed_ = false;
};

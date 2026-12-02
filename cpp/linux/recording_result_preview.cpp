#include "recording_result_preview.h"
#include "gif_frames.h"
#include "gif/range_slider.h"
#include <QAudioOutput>
#include <QHBoxLayout>
#include <QMediaPlayer>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSlider>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

LinuxGifPreviewLabel::LinuxGifPreviewLabel(QWidget *parent) : QLabel(parent) {
    setAlignment(Qt::AlignCenter); setMinimumSize(1,1); setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
}
void LinuxGifPreviewLabel::setFrame(const QImage &frame) { frame_ = frame; fit(); }
QPixmap LinuxGifPreviewLabel::fittedPixmap(const QImage &frame, const QSize &logicalSize, qreal dpr) {
    if (frame.isNull() || logicalSize.isEmpty() || !std::isfinite(dpr) || dpr <= 0) return {};
    // 先计算物理像素预算再设置 DPR，避免分数缩放下二次放大。
    // Fit physical pixels before setting DPR, avoiding double scaling on fractional-DPI screens.
    const QSize bounds(qRound(logicalSize.width()*dpr),qRound(logicalSize.height()*dpr));
    const QSize fitted = frame.size().scaled(bounds,Qt::KeepAspectRatio).boundedTo(frame.size());
    QPixmap pixmap = QPixmap::fromImage(fitted == frame.size() ? frame : frame.scaled(fitted,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    pixmap.setDevicePixelRatio(dpr); return pixmap;
}
void LinuxGifPreviewLabel::fit() { if (!frame_.isNull()) setPixmap(fittedPixmap(frame_,size(),devicePixelRatioF())); }
void LinuxGifPreviewLabel::resizeEvent(QResizeEvent *event) { QLabel::resizeEvent(event); fit(); }
bool LinuxGifPreviewLabel::event(QEvent *event) {
    const bool result = QLabel::event(event);
    if (event->type() == QEvent::DevicePixelRatioChange) fit();
    return result;
}

LinuxRecordingResultPreview::LinuxRecordingResultPreview(const LinuxGifFrames &frames, bool mp4, const QString &audioPath, QWidget *parent)
    : QWidget(parent), frames_(frames), mp4_(mp4) {
    setObjectName(QStringLiteral("linuxRecordingResultPreview"));
    setAutoFillBackground(true);
    auto palette=this->palette(); palette.setColor(QPalette::Window,QColor("#20252c")); palette.setColor(QPalette::WindowText,Qt::white); setPalette(palette);
    auto *layout=new QVBoxLayout(this); layout->setContentsMargins(8,8,8,8); layout->setSpacing(4); layout->setSizeConstraint(QLayout::SetNoConstraint);
    image_=new LinuxGifPreviewLabel(this); image_->setText(QStringLiteral("正在加载预览…")); layout->addWidget(image_,1);
    status_=new QLabel(this); status_->setObjectName(QStringLiteral("recordingResultStatus")); status_->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred); layout->addWidget(status_);
    status_->setStyleSheet(QStringLiteral("color: #c9d5e4; background: transparent;"));
    playbackTimer_.setTimerType(Qt::PreciseTimer);
    if (!mp4_) {
        trimSlider_ = new jietuba::RangeSlider(this);
        trimSlider_->setObjectName(QStringLiteral("recordingResultTrim"));
        trimSlider_->setToolTip(QStringLiteral("拖动两端手柄，选择要保留的起止帧"));
        layout->insertWidget(1, trimSlider_);
        auto *bounds = new QHBoxLayout;
        trimStart_ = new QLabel(this);
        trimStart_->setObjectName("recordingTrimStart");
        trimEnd_ = new QLabel(this);
        trimEnd_->setObjectName("recordingTrimEnd");
        for (auto *label : {trimStart_, trimEnd_})
            label->setStyleSheet(QStringLiteral("color: #d2eaff; background: transparent;"));
        bounds->addWidget(trimStart_);
        bounds->addStretch();
        bounds->addWidget(trimEnd_);
        layout->insertLayout(2, bounds);
        trimSlider_->set_range(int(frames_.frames().size()));
        connect(trimSlider_, &jietuba::RangeSlider::seek_requested, this, &LinuxRecordingResultPreview::seekGif);
        connect(trimSlider_, &jietuba::RangeSlider::trim_changed, this, [this](int first, int last) {
            if (currentIndex_ < first || currentIndex_ > last) seekGif(currentIndex_);
            else updateGifStatus();
        });
        playbackTimer_.setSingleShot(true);
        connect(&playbackTimer_, &QTimer::timeout, this, &LinuxRecordingResultPreview::advanceGif);
        QTimer::singleShot(0, this, [this] { seekGif(0); });
    } else {
        videoDuration_ = std::max<qint64>(10, frames_.duration() - frames_.frames().first().milliseconds);
        timeline_ = new QSlider(Qt::Horizontal, this);
        timeline_->setObjectName(QStringLiteral("recordingResultTimeline"));
        timeline_->setRange(0, int(videoDuration_));
        layout->insertWidget(1, timeline_);
        connect(timeline_, &QSlider::valueChanged, this, &LinuxRecordingResultPreview::seekVideo);
        connect(&playbackTimer_, &QTimer::timeout, this, &LinuxRecordingResultPreview::advanceVideo);
        if (!audioPath.isEmpty()) {
            player_ = new QMediaPlayer(this);
            player_->setAudioOutput(new QAudioOutput(player_));
            connect(player_, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &reason) {
                status_->setToolTip(QStringLiteral("无法预览录制音频：%1").arg(reason));
            });
            connect(player_, &QMediaPlayer::seekableChanged, this, [this](bool seekable) {
                if (seekable && isPlaying()) player_->setPosition(videoPosition_ + videoClock_.elapsed());
            });
            player_->setSource(QUrl::fromLocalFile(audioPath));
        }
        QTimer::singleShot(0, this, [this] { updateVideoPosition(0); });
    }
}
bool LinuxRecordingResultPreview::isPlaying() const {
    return playbackTimer_.isActive();
}
void LinuxRecordingResultPreview::togglePlayback() {
    if(failed_) return;
    if (isPlaying()) { pausePlayback(); return; }
    if (mp4_) {
        seekVideo(videoPosition_ >= videoDuration_ ? 0 : videoPosition_);
        if (failed_) return;
        videoClock_.start();
        playbackTimer_.start(16);
        if (player_ && (player_->duration() == 0 || videoPosition_ < player_->duration())) player_->play();
    } else {
        const auto [first, last] = trimRange();
        if (last < first) return;
        if (currentIndex_ >= last) seekGif(first);
        if (failed_) return;
        playbackTimer_.start(gifFrameDelay());
    }
    emit playingChanged(true);
}
void LinuxRecordingResultPreview::pausePlayback() {
    if (!isPlaying()) return;
    playbackTimer_.stop();
    if (player_) player_->pause();
    if (mp4_) {
        videoPosition_ = std::min(videoDuration_, videoPosition_ + videoClock_.elapsed());
        updateVideoPosition(videoPosition_);
    }
    if (!failed_) emit playingChanged(false);
}
std::pair<int, int> LinuxRecordingResultPreview::trimRange() const {
    return trimSlider_ ? trimSlider_->get_trim_range() : std::pair{0, -1};
}
void LinuxRecordingResultPreview::seekGif(int frame) {
    if (failed_) return;
    const auto [first, last] = trimSlider_->get_trim_range();
    frame = std::clamp(frame, first, last);
    showFrame(frame);
    if (failed_) return;
    trimSlider_->set_playhead(frame);
    updateGifStatus();
    if (isPlaying()) playbackTimer_.start(gifFrameDelay());
}
int LinuxRecordingResultPreview::gifFrameDelay() const {
    const auto &frames = frames_.frames();
    const auto end = currentIndex_ + 1 < frames.size() ? frames[currentIndex_ + 1].milliseconds : frames_.duration();
    return int(std::max<qint64>(10, end - frames[currentIndex_].milliseconds));
}
void LinuxRecordingResultPreview::advanceGif() {
    // 与原版一致，播完保留区间后停在起始帧。手动调度以保留原 GIF 各帧不同的延时。
    // Stop at the selected start after playback, using each frame's own GIF delay.
    const auto [first, last] = trimSlider_->get_trim_range();
    if (currentIndex_ >= last) {
        seekGif(first);
        if (!failed_) emit playingChanged(false);
    } else {
        seekGif(currentIndex_ + 1);
        if (!failed_) playbackTimer_.start(gifFrameDelay());
    }
}
void LinuxRecordingResultPreview::updateGifStatus() {
    const auto [first, last] = trimSlider_->get_trim_range();
    trimStart_->setText(QStringLiteral("起始帧 %1").arg(first + 1));
    trimEnd_->setText(QStringLiteral("结束帧 %1").arg(last + 1));
    status_->setText(QStringLiteral("GIF · 当前 %1 / %2 帧 · 保留 %3 帧")
                         .arg(currentIndex_+1).arg(frames_.frames().size()).arg(last-first+1));
}
void LinuxRecordingResultPreview::seekVideo(qint64 milliseconds) {
    videoPosition_ = milliseconds;
    if (isPlaying()) videoClock_.restart();
    if (player_) {
        if (player_->duration() > 0 && milliseconds >= player_->duration()) player_->pause();
        else {
            player_->setPosition(milliseconds);
            if (isPlaying()) player_->play();
        }
    }
    updateVideoPosition(milliseconds);
}
void LinuxRecordingResultPreview::advanceVideo() {
    const auto position = videoPosition_ + videoClock_.elapsed();
    if (position >= videoDuration_) seekVideo(0);
    else updateVideoPosition(position);
}
void LinuxRecordingResultPreview::updateVideoPosition(qint64 milliseconds) {
    const auto &frames = frames_.frames();
    const auto timestamp = frames.first().milliseconds + milliseconds;
    const auto next = std::upper_bound(frames.cbegin(), frames.cend(), timestamp,
        [](qint64 time, const LinuxGifFrames::Frame &frame) { return time < frame.milliseconds; });
    showFrame(int(next - frames.cbegin()) - 1);
    if (failed_) return;
    const QSignalBlocker blocker(timeline_);
    if (!timeline_->isSliderDown()) timeline_->setValue(int(milliseconds));
    status_->setText(QStringLiteral("MP4 播放进度 · %1 / %2 秒").arg(milliseconds / 1000., 0, 'f', 1).arg(videoDuration_ / 1000., 0, 'f', 1));
}
void LinuxRecordingResultPreview::showFrame(int index) {
    if (failed_ || currentIndex_ == index) return;
    const auto frame = frames_.image(index);
    if (frame.isNull()) { reportError(QStringLiteral("无法读取第 %1 帧").arg(index + 1)); return; }
    currentIndex_ = index;
    currentFrame_ = frame;
    image_->setFrame(frame);
    emit framePresented(frame.size());
}
void LinuxRecordingResultPreview::reportError(const QString &reason) {
    playbackTimer_.stop();
    if (player_) player_->pause();
    failed_ = true;
    status_->setText(QStringLiteral("预览失败：%1").arg(reason));
    status_->setWordWrap(true);
    emit playingChanged(false);
}
LinuxRecordingResultPreview::ResultLayout LinuxRecordingResultPreview::resultLayout(const QRect &available,const QSize &content,const QSize &toolbar) {
    if(available.isEmpty() || toolbar.isEmpty()) return {};
    // 预览和工具栏作为一组居中，向下偏移屏幕高度的 6%；为任务栏/屏幕边缘保留余量。
    // Center the preview/toolbar group with a 6% downward offset, respecting panels and screen edges.
    constexpr int margin=12,gap=8;
    const QRect safe=available.adjusted(margin,margin,-margin,-margin);
    const int maxWidth=std::min(720,safe.width()),maxHeight=std::min(480,safe.height()-toolbar.height()-gap);
    if(maxWidth<1 || maxHeight<1) return {};
    const QSize preview(std::clamp(content.width(),std::min(320,maxWidth),maxWidth),
                        std::clamp(content.height()+80,std::min(200,maxHeight),maxHeight));
    const int height=preview.height()+gap+toolbar.height();
    const int top=std::clamp(available.center().y()+qRound(available.height()*.06)-height/2,safe.top(),safe.bottom()-height+1);
    const int center=available.center().x();
    return {QRect(QPoint(center-preview.width()/2,top),preview),
            QRect(QPoint(center-toolbar.width()/2,top+preview.height()+gap),toolbar)};
}

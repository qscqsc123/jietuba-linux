#include "region_selector.h"
#include <QApplication>
#include <QFileInfo>
#include "wayland_surface_support.h"
#include "core/theme.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QWindow>
#include <algorithm>
#include <cmath>

LinuxRegionSelector::LinuxRegionSelector(QScreen *screen) : screen_(screen) {
    setObjectName(QStringLiteral("linuxLiveRegionSelector"));
    setWindowTitle(QStringLiteral("截图吧 - 框选"));
    // 工具窗口不参加 KWin 普通窗口的缩放入场动画，不改用户桌面的动画设置。
    // Tool surfaces avoid KWin's normal-window scale animation without changing desktop settings.
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    // 在原生表面创建前启用 alpha，首帧就透明；不能先映射一个黑色不透明窗口再切换。
    // Request alpha before native-surface creation, so even the first frame is transparent.
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_QuitOnClose, false);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
    if (!screen) return;
    resize(screen->geometry().size());
    winId();
    windowHandle()->setScreen(screen);
#ifdef JIETUBA_HAS_LAYER_SHELL
    if (LinuxWayland::supportsLayerShell()) {
        if (auto *layer = LayerShellQt::Window::get(windowHandle())) {
            // KWin 按 scope 判断窗口类型；自定义名称会落入普通窗口并触发缩放。
            // KWin derives window type from scope; unknown names trigger normal-window animations.
            layer->setScope(QStringLiteral("utility"));
            layer->setScreen(screen);
            layer->setLayer(LayerShellQt::Window::LayerOverlay);
            layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop) |
                              LayerShellQt::Window::AnchorBottom | LayerShellQt::Window::AnchorLeft |
                              LayerShellQt::Window::AnchorRight);
            layer->setExclusiveZone(-1);
            layer->setDesiredSize(screen->geometry().size());
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
            layer_ = true;
        }
    }
#endif
    const auto cancel = [this] {
        if (completed_) return;
        completed_ = true;
        emit cancelled();
    };
    connect(screen, &QScreen::geometryChanged, this, cancel);
    connect(screen, &QScreen::physicalDotsPerInchChanged, this, cancel);
    connect(screen, &QObject::destroyed, this, cancel);
    ensurePolished();
}
LinuxSelectionAssist::LinuxSelectionAssist(QScreen *screen, bool crosshair, const QString &mode,
                                           bool animate, QWidget *owner, std::function<void()> repaint,
                                           std::optional<QList<KWinWindowHit>> frozenWindows)
    : QObject(owner), screen_(screen), repaint_(std::move(repaint)), crosshair_(crosshair),
      animate_(animate), elements_(mode == "element"), frozenWindows_(std::move(frozenWindows)) {
    animation_.setDuration(95);
    animation_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        drawn_ = value.toRect();
        repaint_();
    });
    if (mode == "off") { frozenWindows_.reset(); return; }
    if (elements_) {
        probeTimer_.setSingleShot(true);
        probeTimer_.setInterval(110);
        connect(&probeTimer_, &QTimer::timeout, this, &LinuxSelectionAssist::probeElement);
        connect(&probe_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            if (code || status != QProcess::NormalExit || !active_ || !screen_ || !pointer_ ||
                hitPid_ != probePid_ || hitPoint_ != probePoint_ || window_ != probeWindow_ ||
                pointer_->toPoint() + screen_->geometry().topLeft() != probePoint_) return;
            const auto values = probe_.readAllStandardOutput().simplified().split(' ');
            if (values.size() != 4) return;
            const QRect element(values[0].toInt(), values[1].toInt(), values[2].toInt(), values[3].toInt());
            if (element.contains(hitPoint_)) {
                const auto output = screen_->geometry();
                element_ = element.intersected(window_);
                setSnap(element_.intersected(output).translated(-output.topLeft()));
            }
        });
    }
    if (frozenWindows_) return;
    auto *tracker = new KWinPointerTracker(this);
    connect(tracker, &KWinPointerTracker::windowHit, this, &LinuxSelectionAssist::windowHit);
    QTimer::singleShot(0, tracker, [tracker] { tracker->start(true); });
}

void LinuxSelectionAssist::setActive(bool active) {
    active_ = active;
    if (!active_) leave();
}

void LinuxSelectionAssist::move(const QPointF &position) {
    if (!active_) return;
    if (pointer_ && *pointer_ == position) return;
    pointer_ = position;
    if (frozenWindows_ && screen_) {
        const auto origin = screen_->geometry().topLeft();
        const auto point = position + origin;
        const auto hit = std::find_if(frozenWindows_->cbegin(), frozenWindows_->cend(),
                                     [point](const auto &window) { return window.bounds.contains(point); });
        // Hit-test with KWin's fractional coordinates before aligning the outline to the widget grid.
        windowHit(position.toPoint() + origin, hit == frozenWindows_->cend() ? QRect() : hit->bounds.toAlignedRect(),
                  hit == frozenWindows_->cend() ? 0 : hit->pid);
    } else {
        resolveHit();
    }
    if (crosshair_) repaint_();
}

void LinuxSelectionAssist::leave() {
    pointer_.reset();
    if (frozenWindows_) { hitPoint_ = {}; window_ = {}; hitPid_ = 0; element_ = {}; }
    probeTimer_.stop();
    setSnap({});
    if (crosshair_) repaint_();
}

QRect LinuxSelectionAssist::targetAt(const QPointF &position) const {
    if (!active_ || !screen_) return {};
    if (frozenWindows_) return pointer_ == position && QRectF(target_).contains(position) ? target_ : QRect();
    const auto pixel = position.toPoint();
    return target_.contains(pixel) && pixel + screen_->geometry().topLeft() == hitPoint_ ? target_ : QRect();
}

void LinuxSelectionAssist::windowHit(QPoint point, QRect bounds, int pid) {
    if (point == hitPoint_ && bounds == window_ && pid == hitPid_) return;
    hitPoint_ = point;
    if (bounds != window_ || pid != hitPid_ || !element_.contains(point)) element_ = {};
    window_ = bounds;
    hitPid_ = pid;
    resolveHit();
}

void LinuxSelectionAssist::resolveHit() {
    probeTimer_.stop();
    if (!active_ || !screen_ || !pointer_) return;
    const auto output = screen_->geometry();
    const auto point = pointer_->toPoint() + output.topLeft();
    if (point != hitPoint_) return;
    const auto hit = element_.contains(point) ? element_ : window_;
    setSnap(hit.intersected(output).translated(-output.topLeft()));
    if (elements_ && hitPid_ > 0 && !window_.isEmpty()) probeTimer_.start();
}

void LinuxSelectionAssist::probeElement() {
    if (!active_ || !pointer_ || hitPid_ <= 0 || window_.isEmpty()) return;
    if (probe_.state() != QProcess::NotRunning) { probeTimer_.start(); return; }
    const auto path = QCoreApplication::applicationDirPath() + "/jietuba-smart-element";
    if (!QFileInfo(path).isExecutable()) return;
    probePoint_ = hitPoint_;
    probeWindow_ = window_;
    probePid_ = hitPid_;
    probe_.start(path, {QString::number(hitPid_), QString::number(hitPoint_.x()), QString::number(hitPoint_.y()),
                        QString::number(window_.x()), QString::number(window_.y())});
    const auto serial = ++probeSerial_;
    QTimer::singleShot(1200, this, [this, serial] {
        if (serial == probeSerial_ && probe_.state() != QProcess::NotRunning) probe_.kill();
    });
}

void LinuxSelectionAssist::setSnap(const QRect &area) {
    if (area == target_) return;
    target_ = area;
    animation_.stop();
    if (!animate_ || area.isEmpty() || drawn_.isEmpty()) {
        drawn_ = area;
        repaint_();
        return;
    }
    animation_.setStartValue(drawn_);
    animation_.setEndValue(area);
    animation_.start();
}

void LinuxSelectionAssist::paintCrosshair(QPainter &painter, const QSize &size) const {
    if (!crosshair_ || !pointer_) return;
    painter.save();
    const QLineF lines[] = {
        QLineF(0, pointer_->y(), size.width(), pointer_->y()),
        QLineF(pointer_->x(), 0, pointer_->x(), size.height())
    };
    painter.setPen(QPen(QColor(0, 0, 0, 180), 3));
    painter.drawLines(lines, 2);
    painter.setPen(QPen(jietuba::get_theme().theme_color(), 1, Qt::DashLine));
    painter.drawLines(lines, 2);
    painter.restore();
}

void LinuxRegionSelector::configureAssist(bool crosshair, const QString &mode, bool animate) {
    assist_ = new LinuxSelectionAssist(screen_, crosshair, mode, animate, this, [this] { update(); });
}
void LinuxRegionSelector::leaveEvent(QEvent *event) {
    if (assist_) assist_->leave();
    QWidget::leaveEvent(event);
}
void LinuxRegionSelector::showPrepared() {
    if (layer_) show();
    else showFullScreen();
    activateWindow();
    setFocus(Qt::OtherFocusReason);
}
void LinuxRegionSelector::setParked(bool parked) {
    parked_ = parked;
    if (assist_) assist_->setActive(!parked);
    if (parked && dragging_) {
        dragging_ = false; heldRegion_ = !region_.isEmpty();
        if (QWidget::mouseGrabber() == this) releaseMouse();
    }
    LinuxWayland::setCaptureInput(this, layer_, !parked);
    if (!parked) { activateWindow(); setFocus(); }
    update();
}
void LinuxRegionSelector::captureCurrent() {
    if (!parked_) acceptRegion((dragging_ || heldRegion_) ? region_ : QRectF(QPointF(), QSizeF(size())));
}
void LinuxRegionSelector::withdraw() {
    withdrawing_=true;
    repaint(); // 立即更新最后提交的缓冲，而不是排到 hide 之后 / Update the last buffer before hide, not after it.
    hide();
}
QRect LinuxRegionSelector::nativeRegion(const QRectF &logical, const QSize &output, const QSize &pixels) {
    if (logical.isEmpty() || output.isEmpty() || pixels.isEmpty()) return {};
    const QRectF bounds = logical.intersected(QRectF(QPointF(), QSizeF(output)));
    if (bounds.isEmpty()) return {};
    // 使用后端返回的实际像素尺寸，不用整数 DPR；外扩取整保留分数缩放边缘像素。
    // Use actual capture dimensions, not integer DPR. Round outward at fractional-scale edges.
    const double sx = double(pixels.width()) / output.width();
    const double sy = double(pixels.height()) / output.height();
    // 浮点乘法可能把整数边缘变成 126.00000000000001，直接 ceil 会多取一行。
    // A tiny tolerance prevents floating-point noise at integral edges from adding a whole pixel.
    constexpr double epsilon = 1e-7;
    const int x1 = int(std::floor(bounds.left() * sx + epsilon));
    const int y1 = int(std::floor(bounds.top() * sy + epsilon));
    const int x2 = int(std::ceil(bounds.right() * sx - epsilon));
    const int y2 = int(std::ceil(bounds.bottom() * sy - epsilon));
    return QRect(x1, y1, x2-x1, y2-y1).intersected(QRect(QPoint(), pixels));
}
QPointF LinuxRegionSelector::bounded(const QPointF &position) const {
    return {std::clamp(position.x(), 0.0, double(width())), std::clamp(position.y(), 0.0, double(height()))};
}
void LinuxRegionSelector::acceptRegion(const QRectF &region) {
    if (completed_ || region.width() < 2 || region.height() < 2) return;
    completed_ = true;
    emit selected(region);
}
void LinuxRegionSelector::mousePressEvent(QMouseEvent *event) {
    if (completed_ || parked_) return;
    if (event->button() == Qt::RightButton) { completed_ = true; emit cancelled(); return; }
    if (event->button() != Qt::LeftButton) return;
    if (heldRegion_) { if (region_.contains(event->position())) acceptRegion(region_); return; }
    start_ = bounded(event->position());
    if (assist_) assist_->move(start_);
    pressSnap_ = assist_ ? assist_->targetAt(start_) : QRect();
    region_ = {};
    dragging_ = true;
    update();
}
void LinuxRegionSelector::mouseMoveEvent(QMouseEvent *event) {
    if (parked_ || completed_) return;
    if (assist_) assist_->move(event->position());
    if (!dragging_) return;
    region_ = QRectF(start_, bounded(event->position())).normalized();
    update();
}
void LinuxRegionSelector::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || !dragging_ || completed_) return;
    dragging_ = false;
    region_ = QRectF(start_, bounded(event->position())).normalized();
    update();
    if (!pressSnap_.isEmpty() && (bounded(event->position())-start_).manhattanLength()<QApplication::startDragDistance()) acceptRegion(pressSnap_);
    else acceptRegion(region_);
}
void LinuxRegionSelector::mouseDoubleClickEvent(QMouseEvent *event) {
    if (!parked_ && event->button() == Qt::LeftButton) acceptRegion(QRectF(QPointF(), QSizeF(size())));
}
void LinuxRegionSelector::keyPressEvent(QKeyEvent *event) {
    if (completed_ || parked_) return;
    if (event->key() == Qt::Key_Escape) { completed_ = true; emit cancelled(); }
    else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        captureCurrent();
    else QWidget::keyPressEvent(event);
}
void LinuxRegionSelector::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(rect(),Qt::transparent);
    if (withdrawing_) return;
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setRenderHint(QPainter::Antialiasing);
    if (assist_) assist_->paintCrosshair(painter, size());
    const QRectF outline = !dragging_ && !heldRegion_ ? QRectF(assist_ ? assist_->outline() : QRect()) : region_;
    if (!outline.isEmpty()) {
        // 选区内部绝不绘制边框：即使合成器暂时保留关闭动画，区域像素也不会包含绿框。
        // Draw strictly outside the selected pixels, including during a compositor's closing animation.
        const QRegion outer(outline.adjusted(-5,-5,5,5).toAlignedRect());
        const QRegion inner(outline.adjusted(-3,-3,3,3).toAlignedRect());
        painter.save(); painter.setClipRegion(outer.subtracted(inner));
        painter.fillRect(rect(),jietuba::get_theme().theme_color()); painter.restore();
    }
    // 只画一小块提示，不填充整个窗口；桌面视频、窗口和鼠标下的内容仍实时可见。
    // Paint only a compact hint; video and desktop contents remain live through the surface.
    const QString hint = !dragging_ && !heldRegion_ && !outline.isEmpty() ? QStringLiteral("单击选中目标 · 拖动自由框选 · Esc 取消")
        : region_.isEmpty() ? QStringLiteral("拖动框选 · 双击/Enter 全屏 · Esc 取消")
        : heldRegion_ && !parked_ ? QStringLiteral("点击框内或 Enter 截图 · Esc 取消")
        : QStringLiteral("%1 × %2 · 松开鼠标截图").arg(qRound(region_.width())).arg(qRound(region_.height()));
    const int w = std::min(width(), fontMetrics().horizontalAdvance(hint) + 24);
    const int h = fontMetrics().height() + 14;
    const QRect badge((width() - w) / 2, std::min(12, std::max(0, height() - h)), w, h);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(32, 37, 44, 220));
    painter.drawRoundedRect(badge, 5, 5);
    painter.setPen(Qt::white);
    painter.drawText(badge, Qt::AlignCenter, hint);
}

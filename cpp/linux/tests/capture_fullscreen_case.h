#pragma once
#include <QTest>
#include <QTemporaryDir>
#include <QScopeGuard>
#include <cstdio>

/**
 * 在私有 KWin 中验证真实整屏采集、分数缩放和多屏独立的像素坐标。
 * 由 mosaic_ui_test 引入，使用生产 CaptureSession；不连接用户桌面或写入用户配置。
 * Exercises the production capture-first path on an isolated compositor, including
 * mixed output scales and the pointer-selected output, without touching the real desktop.
 */
inline int runFullscreenCaptureCase(QApplication &app) {
    const auto fail=[](const char *text){std::fprintf(stderr,"Fullscreen capture: %s\n",text);return 1;};
    if(app.platformName()!="wayland" || qgetenv("WAYLAND_DISPLAY")!="wayland-jietuba-test") return fail("private compositor required");
    app.setQuitOnLastWindowClosed(false); app.setDesktopFileName("jietuba-capture-reentry-test");
    jietuba::get_ui_theme()->init(nullptr,&app);
    QTemporaryDir files; LinuxSettings settings(files.filePath("capture.ini"));
    settings.setGlobalShortcutSlots("capture", {"Alt+1"});
    settings.setSaveDirectory(files.path()); settings.setCaptureFlag(LinuxSettings::CaptureFlag::AutoSave,false);
    const auto outputs=app.screens();
    std::vector<std::unique_ptr<QWidget>> desktops;
    QHash<QString,QSize> nativeSizes;
    KWinCapture backend(CallerWindowPolicy::Include); std::atomic_bool cancelled{false};
    for(auto *output:outputs) {
        auto desktop=std::make_unique<QWidget>();desktop->setScreen(output);
        desktop->setStyleSheet("background:#27648a");desktop->showFullScreen();
        if(!QTest::qWaitForWindowExposed(desktop.get(),2000)) return fail("desktop not exposed");
        const auto frame=backend.capture(output->name(),cancelled);
        if(frame.image.isNull()) return fail("native fullscreen request failed");
        nativeSizes.insert(output->name(),frame.image.size());
        desktops.push_back(std::move(desktop));
    }
    QString dialogError; QTimer dialogs;
    QObject::connect(&dialogs,&QTimer::timeout,&app,[&]{
        if(auto *box=qobject_cast<QMessageBox *>(app.activeModalWidget())) {dialogError=box->text();box->accept();}
    }); dialogs.start(20);
    const auto verify=[&](bool all,QScreen *single){
        settings.setCaptureAllScreens(all);
        CaptureSession session(desktops.front().get(),settings,false);
        // 同一个后台会话连续执行取消、复制、保存和再次取消，不能每次销毁会话掩盖 busy 残留。
        // Reuse one session across cancel/copy/save; reconstructing it would hide stale acquisition state.
        for(int attempt=0;attempt<4;++attempt) {
        session.start();
        QList<CapturePreview *> editors;
        const int count=all ? outputs.size() : 1;
        const bool ready=QTest::qWaitFor([&]{
            editors.clear();
            for(auto *w:app.topLevelWidgets()) if(auto *e=dynamic_cast<CapturePreview *>(w); e && e->isVisible()) editors.append(e);
            return editors.size()==count || !dialogError.isEmpty();
        },6000);
        if(!ready || !dialogError.isEmpty() || editors.size()!=count) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
        // 屏幕后续改变颜色，导出仍应来自按快捷键时冻结的像素。
        // Change the live desktop after capture; exports must retain the original frozen pixels.
        QHash<CapturePreview *,QImage> frozenFrames;
        for(auto *editor:editors) {
            auto *view=dynamic_cast<PreviewView *>(editor->findChild<QGraphicsView *>());
            if(!view || !view->canvas) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            frozenFrames.insert(editor,view->canvas->background->image());
        }
        for(const auto &desktop:desktops) desktop->setStyleSheet("background:#b83729");
        const auto nested=[&](CapturePreview *parent) {
            auto *view=parent->findChild<QGraphicsView *>();
            const auto before=static_cast<LinuxAnnotationCanvas *>(parent)->result();
            QTest::keyClick(view,Qt::Key_1,Qt::AltModifier);
            QList<CapturePreview *> children;
            if(!QTest::qWaitFor([&]{
                children.clear();
                for(auto *w:app.topLevelWidgets())
                    if(auto *e=dynamic_cast<CapturePreview *>(w);e && e->isVisible() && !editors.contains(e)) children.append(e);
                return children.size()==count || !dialogError.isEmpty();
            },6000) || !dialogError.isEmpty() || children.size()!=count) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            if(!parent->isVisible() || parent->isEnabled()) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            for(auto *child:children) {
                auto *v=dynamic_cast<PreviewView *>(child->findChild<QGraphicsView *>());
                if(!v || v->regionCapture || !child->isEnabled()) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            }
            QTest::keyClick(children.first()->findChild<QGraphicsView *>(),Qt::Key_Escape);
            if(!QTest::qWaitFor([&]{return parent->isVisible() && parent->isEnabled();},2000)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            if(!before.isNull() && static_cast<LinuxAnnotationCanvas *>(parent)->result()!=before) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            return true;
        };
        // 尚未拖框也能再截一次，取消后仍由原画布继续框选。
        // Reenter before selection, then return to the same document.
        if(attempt==0 && !nested(editors.first())) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
        for(auto *editor:editors) {
            auto *screen=editor->screen(); if(!all && screen!=single) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            if(!QTest::qWaitForWindowExposed(editor,2000)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            auto *view=dynamic_cast<PreviewView *>(editor->findChild<QGraphicsView *>());
            if(!view || view->regionCapture || !QTest::qWaitFor([&]{return view->viewport()->size()==screen->size();},2000)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            if(!view->canvas || view->canvas->background->boundingRect().size()!=QSizeF(nativeSizes.value(screen->name()))) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            const QRect logical = attempt == 1 ? QRect(QPoint(2, 2), screen->size() - QSize(4, 4)) : QRect(60,60,160,100);
            QTest::mousePress(view->viewport(),Qt::LeftButton,Qt::NoModifier,logical.topLeft());
            QTest::mouseMove(view->viewport(),logical.topLeft()+QPoint(logical.width(),logical.height()));
            if(attempt==0) {
                // 按住左键拖框时再按截图键，恢复后仍在同一画布，不能丢选区。
                // Reenter mid-drag; the parent must return with its committed selection intact.
                if(!nested(editor)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            }
            QTest::mouseRelease(view->viewport(),Qt::LeftButton,Qt::NoModifier,logical.topLeft()+QPoint(logical.width(),logical.height()));
            const double sx=double(nativeSizes.value(screen->name()).width())/screen->size().width();
            const double sy=double(nativeSizes.value(screen->name()).height())/screen->size().height();
            const auto crop=static_cast<LinuxAnnotationCanvas *>(editor)->result();
            if(crop.isNull() || std::abs(crop.width()-logical.width()*sx)>2 || std::abs(crop.height()-logical.height()*sy)>2) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            if(view->canvas->background->image()!=frozenFrames.value(editor)) return std::fprintf(stderr,"Frozen background changed at line %d\n",__LINE__),false;
            const auto expected=frozenFrames.value(editor).pixelColor(qRound(logical.center().x()*sx),qRound(logical.center().y()*sy));
            if(crop.pixelColor(crop.width()/2,crop.height()/2)!=expected) return std::fprintf(stderr,"Frozen export changed: expected %s, actual %s\n",qPrintable(expected.name()),qPrintable(crop.pixelColor(crop.width()/2,crop.height()/2).name())),false;
            if(attempt==1 && !nested(editor)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            std::fprintf(stderr,"Fullscreen output %s: logical %dx%d, native %dx%d, crop %dx%d\n",qPrintable(screen->name()),screen->size().width(),screen->size().height(),nativeSizes.value(screen->name()).width(),nativeSizes.value(screen->name()).height(),crop.width(),crop.height());
        }
        for(const auto &desktop:desktops) desktop->setStyleSheet("background:#27648a");
        auto *editor=editors.first(); auto *view=editor->findChild<QGraphicsView *>();
        auto *toolbar=editor->findChild<jietuba::Toolbar *>();
        if(attempt==1) {
            const auto expected = static_cast<LinuxAnnotationCanvas *>(editor)->result().convertToFormat(QImage::Format_ARGB32);
            app.clipboard()->setText(QStringLiteral("waiting for fullscreen screenshot"));
            QSignalSpy clipboardChanged(app.clipboard(), &QClipboard::dataChanged);
            QElapsedTimer confirm;
            confirm.start();
            toolbar->confirm_btn->click();
            const auto returned = confirm.elapsed();
            if (editor->isVisible() || !clipboardChanged.isEmpty()
                || !QTest::qWaitFor([&] {
                    return !clipboardChanged.isEmpty() && app.clipboard()->mimeData() && app.clipboard()->mimeData()->hasFormat("image/png");
                }, 4000))
                return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
            std::fprintf(stderr, "Near-fullscreen confirm: editor closed in %lld ms, clipboard ready in %lld ms\n",
                         static_cast<long long>(returned), static_cast<long long>(confirm.elapsed()));
            const auto copied = QImage::fromData(app.clipboard()->mimeData()->data("image/png")).convertToFormat(QImage::Format_ARGB32);
            if (copied != expected) return std::fprintf(stderr, "Fullscreen copy changed the selected pixels\n"), false;
        } else if(attempt==2) {
            const QString path=files.filePath(QStringLiteral("repeat-%1.png").arg(all));
            QTimer::singleShot(0,&app,[path]{
                if(auto *dialog=qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
                    dialog->selectFile(path); QMetaObject::invokeMethod(dialog,"accept",Qt::QueuedConnection);
                }
            });
            toolbar->save_btn->click();
            if(QImage(path).isNull()) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
        } else QTest::keyClick(view,Qt::Key_Escape);
        if(!QTest::qWaitFor([&]{
            for(auto *w:app.topLevelWidgets()) if(auto *e=dynamic_cast<CapturePreview *>(w);e && e->isVisible()) return false;
            return true;
        },2000)) return std::fprintf(stderr,"Fullscreen check failed at line %d\n",__LINE__),false;
        std::fprintf(stderr,"Fullscreen repeat: %s cycle %d completed\n",all?"all outputs":"single output",attempt+1);
        }
        return true;
    };
    if(!verify(true,nullptr)) {std::fprintf(stderr,"%s\n",qPrintable(dialogError));return fail("mixed-scale frozen capture/crop failed");}
    // 通过私有输入设备把光标放到最后一个输出，验证未开启多屏时不会固定截主屏。
    // Move the compositor pointer to another output, then exercise single-output capture.
    auto *target=outputs.last();
    const QRect g=target->geometry();
    const QPoint point=g.center();
    QProcess pointer; pointer.start(qEnvironmentVariable("JIETUBA_TEST_CLICK"),{QString::number(point.x()),QString::number(point.y())});
    if(!QTest::qWaitFor([&]{return pointer.state()==QProcess::NotRunning;},4000) || pointer.exitCode()!=0) return fail("test pointer injection failed");
    const auto active=QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall("org.kde.KWin","/KWin","org.kde.KWin","activeOutputName"),QDBus::Block,500);
    if(active.arguments().value(0).toString()!=target->name()) {
        std::fprintf(stderr,"Pointer output: wanted %s at %d,%d %dx%d, injected %d,%d, compositor %s\n",qPrintable(target->name()),g.x(),g.y(),g.width(),g.height(),point.x(),point.y(),qPrintable(active.arguments().value(0).toString()));
        return fail("pointer did not activate target output");
    }
    if(!verify(false,target)) return fail("single capture did not use pointer output");
    auto *snapOutput = app.primaryScreen();
    const auto movePointer = [&](const QPoint &global, const QString &gesture) {
        QProcess input;
        input.start(qEnvironmentVariable("JIETUBA_TEST_CLICK"),
                    {QString::number(global.x()), QString::number(global.y()), gesture});
        return QTest::qWaitFor([&] { return input.state() == QProcess::NotRunning; }, 4000) && input.exitCode() == 0;
    };
    {
        const QRect output = snapOutput->geometry();
        if (!movePointer(output.center(), "click")) return fail("could not activate the window snap output");
        desktops.front()->hide();
        QWidget leftWindow(nullptr, Qt::Window | Qt::FramelessWindowHint);
        QWidget rightWindow(nullptr, Qt::Window | Qt::FramelessWindowHint);
        leftWindow.setWindowTitle("Jietuba snap fixture left");
        rightWindow.setWindowTitle("Jietuba snap fixture right");
        const auto showFixture = [snapOutput](QWidget &window) {
            window.setScreen(snapOutput);
            window.resize(200, 120);
            window.show();
            return QTest::qWaitForWindowExposed(&window, 2000);
        };
        if (!showFixture(rightWindow) || !showFixture(leftWindow))
            return fail("window snap fixtures were not exposed");
        const auto kwinScript = [](const QString &path, const QString &interface, const QString &method, const QVariantList &args = {}) {
            auto call = QDBusMessage::createMethodCall("org.kde.KWin", path, interface, method);
            call.setArguments(args);
            return QDBusConnection::sessionBus().call(call, QDBus::Block, 2000);
        };
        QFile placement(files.filePath("snap-fixture.js"));
        const QByteArray source = R"JS(
const windows = Array.from(workspace.windowList());
workspace.activeWindow = windows.find(w => w.caption === 'Jietuba snap fixture right');
workspace.slotWindowQuickTileRight();
workspace.activeWindow = windows.find(w => w.caption === 'Jietuba snap fixture left');
workspace.slotWindowQuickTileLeft();
)JS";
        if (!placement.open(QIODevice::WriteOnly) || placement.write(source) != source.size())
            return fail("could not write window snap fixture script");
        placement.close();
        const auto loaded = kwinScript("/Scripting", "org.kde.kwin.Scripting", "loadScript", {placement.fileName()});
        if (loaded.type() == QDBusMessage::ErrorMessage || loaded.arguments().value(0, -1).toInt() < 0)
            return fail("could not load window snap fixture script");
        const auto run = kwinScript("/Scripting/Script" + loaded.arguments().first().toString(), "org.kde.kwin.Script", "run");
        if (run.type() == QDBusMessage::ErrorMessage) return fail("could not place window snap fixtures");
        if (!QTest::qWaitFor([&] { return leftWindow.height() == output.height() && rightWindow.height() == output.height(); }, 2000))
            return fail("window snap fixtures were not tiled");
        const int split = output.width() / 2;
        const QRect left(0, 0, output.width() - split, output.height());
        const QRect right(split, 0, output.width() - split, output.height());
        const QPoint leftPoint(0, left.center().y());
        const QPoint rightPoint(right.right(), right.center().y());
        if (!movePointer(output.topLeft() + leftPoint, "hover")) return fail("could not move to left window");
        settings.setSmartSelectionMode("window");
        settings.setCaptureFlag(LinuxSettings::CaptureFlag::Crosshair, true);
        settings.setCaptureFlag(LinuxSettings::CaptureFlag::SnapAnimation, true);
        CaptureSession session(desktops.front().get(), settings, false);
        session.start();
        QPointer<CapturePreview> editor;
        if (!QTest::qWaitFor([&] {
            for (auto *widget : app.topLevelWidgets())
                if (auto *candidate = dynamic_cast<CapturePreview *>(widget); candidate && candidate->isVisible()) editor = candidate;
            return editor || !dialogError.isEmpty();
        }, 4000) || !editor) return fail("left/right window snap editor did not open");
        auto *view = dynamic_cast<PreviewView *>(editor->findChild<QGraphicsView *>());
        if (!view || !view->selectionAssist) return fail("missing left/right window snap assist");
        for (const auto &point : {leftPoint, rightPoint, leftPoint, rightPoint}) {
            const QRect expected = point == rightPoint ? right : left;
            if (!movePointer(output.topLeft() + point, "hover") ||
                !QTest::qWaitFor([&] { return view->selectionAssist->outline() == expected; }, 1000)) {
                const QRect actual = view->selectionAssist->outline();
                const QPoint cursor = view->viewport()->mapFromGlobal(QCursor::pos());
                std::fprintf(stderr, "Window snap on %s at %d,%d (cursor %d,%d): expected %d,%d %dx%d, got %d,%d %dx%d\n",
                             qPrintable(editor->screen()->name()), point.x(), point.y(), cursor.x(), cursor.y(),
                             expected.x(), expected.y(), expected.width(), expected.height(),
                             actual.x(), actual.y(), actual.width(), actual.height());
                return fail("window snap did not follow pointer across the output");
            }
        }
        if (!movePointer(output.topLeft() + rightPoint, "click") || editor->captureBounds() != right)
            return fail("right-side snap did not commit the hovered window");
        QTest::keyClick(view, Qt::Key_Escape);
        desktops.front()->showFullScreen();
        if (!QTest::qWaitForWindowExposed(desktops.front().get(), 2000)) return fail("desktop was not restored");
        const double scale = double(nativeSizes.value(snapOutput->name()).width()) / output.width();
        std::fprintf(stderr, "Fullscreen capture: left/right window snapping verified at %.2f output scale\n", scale);
    }
    // The primary output holds the active fullscreen fixture under KWin's window stack.
    if (nativeSizes.value(snapOutput->name()) == snapOutput->size()) {
        for (auto &desktop : desktops) {
            QPixmap pointer(24, 24);
            pointer.fill(Qt::magenta);
            desktop->setCursor(QCursor(pointer, 0, 0));
        }
        const auto cursorPosition = snapOutput->geometry().topLeft() + QPoint(90, 90);
        QProcess cursorDevice;
        cursorDevice.start(qEnvironmentVariable("JIETUBA_TEST_CLICK"),
                           {QString::number(cursorPosition.x()), QString::number(cursorPosition.y()), "hold"});
        const auto closeCursorDevice = qScopeGuard([&] {
            cursorDevice.closeWriteChannel();
            cursorDevice.waitForFinished(1000);
        });
        if (!QTest::qWaitFor([&] { return cursorDevice.canReadLine(); }, 4000))
            return fail("test cursor device did not start");
        const auto withoutPointer = backend.capture(snapOutput->name(), cancelled).image;
        const QPoint cursorPixel(100, 100);
        if (withoutPointer.isNull() || withoutPointer.pixelColor(cursorPixel) == QColor(Qt::magenta))
            return fail("KWin captured cursor pixels with the option off");
        settings.setCaptureFlag(LinuxSettings::CaptureFlag::Cursor, true);
        CaptureSession session(desktops.front().get(), settings, false);
        session.start();
        QPointer<CapturePreview> editor;
        if (!QTest::qWaitFor([&] {
            for (auto *widget : app.topLevelWidgets())
                if (auto *candidate = dynamic_cast<CapturePreview *>(widget); candidate && candidate->isVisible()) editor = candidate;
            return editor || !dialogError.isEmpty();
        }, 4000) || !editor) return fail("window snap editor did not open");
        auto *view = dynamic_cast<PreviewView *>(editor->findChild<QGraphicsView *>());
        if (!view || !view->selectionAssist) return fail("missing window snap assist");
        if (!QTest::qWaitForWindowExposed(editor, 2000)) return fail("window snap editor not exposed");
        cursorDevice.closeWriteChannel();
        desktops.front()->hide();
        QTest::qWait(80);
        if (!movePointer(snapOutput->geometry().topLeft() + QPoint(140, 130), "click"))
            return fail("could not click the frozen window via KWin");
        if (editor->captureBounds() != QRect(QPoint(), snapOutput->size())) return fail("KWin snapshot did not snap the crop after the live window closed");
        const auto crop = static_cast<LinuxAnnotationCanvas *>(editor.data())->result();
        if (crop.isNull() || crop.pixelColor(cursorPixel) != QColor(Qt::magenta))
            return fail("the crop did not retain the frozen cursor pixels after the pointer moved");
        std::fprintf(stderr, "Fullscreen capture: frozen window snapping and cursor pixels verified\n");
        QTest::keyClick(view, Qt::Key_Escape);
    }
    std::fprintf(stderr,"Fullscreen capture: native pixels, mixed scaling, pointer output and repeated cancel/copy/save verified\n");
    return 0;
}

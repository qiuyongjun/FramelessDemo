#include <winframeless.h>
#include <winframeless_titlebar.h>

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QMargins>
#include <QPointer>
#include <QPixmap>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#ifdef Q_OS_WIN
#include <Windows.h>
#include <windowsx.h>
#endif

namespace {

int g_failures = 0;

void check(const char *name, long actual, long expected)
{
    const bool ok = (actual == expected);
    std::printf("%s  %-24s actual=%ld expected=%ld\n",
                ok ? "PASS" : "FAIL", name, actual, expected);
    if (!ok)
        ++g_failures;
}

// 轮询等待状态变化，替代固定 sleep：CI 慢机上固定等待是偶发失败的主要来源。
template <typename Predicate>
bool spinUntil(Predicate predicate, int timeoutMs = 3000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        if (predicate())
            return true;
        QThread::msleep(10);
    }
    QCoreApplication::processEvents();
    return predicate();
}

// 只用于"不应发生"的负向断言：给排队的事件一个处理窗口，不依赖具体耗时。
void processEventsFor(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(5);
    }
}

#ifdef Q_OS_WIN
LPARAM screenLParam(QWidget *window, const QPoint &logicalPos)
{
    const qreal dpr = window->devicePixelRatioF();
    POINT pt = { qRound(logicalPos.x() * dpr), qRound(logicalPos.y() * dpr) };
    ClientToScreen(reinterpret_cast<HWND>(window->winId()), &pt);
    return MAKELPARAM(pt.x, pt.y);
}

long hitTest(QWidget *window, const QPoint &logicalPos)
{
    return static_cast<long>(SendMessage(reinterpret_cast<HWND>(window->winId()),
                                         WM_NCHITTEST, 0,
                                         screenLParam(window, logicalPos)));
}

// 客户区消息的 lParam：窗口持有捕获时鼠标消息按客户区投递，坐标是客户区物理像素。
LPARAM clientLParam(QWidget *window, const QPoint &logicalPos)
{
    const qreal dpr = window->devicePixelRatioF();
    return MAKELPARAM(qRound(logicalPos.x() * dpr), qRound(logicalPos.y() * dpr));
}
#endif

} // namespace

int main(int argc, char *argv[])
{
#ifndef Q_OS_WIN
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    std::printf("SKIP: WinFrameless 仅在 Windows 上生效\n");
    return 0;
#else
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowFlags(window.windowFlags() | Qt::Window | Qt::FramelessWindowHint);
    window.resize(460, 420);

    auto *titleBar = new QWidget(&window);
    titleBar->setFixedHeight(32);
    auto *title = new QLabel("Title", titleBar);
    auto *minButton = new QPushButton("-", titleBar);
    auto *maxButton = new QPushButton("[]", titleBar);
    minButton->setFixedSize(28, 28);
    maxButton->setFixedSize(28, 28);

    auto *barLayout = new QHBoxLayout(titleBar);
    barLayout->setContentsMargins(10, 0, 4, 0);
    barLayout->setSpacing(0);
    barLayout->addWidget(title);
    barLayout->addStretch();
    barLayout->addWidget(minButton);
    barLayout->addWidget(maxButton);

    auto *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(titleBar);
    layout->addStretch();

    winframeless::FramelessWindow helper(&window);
    helper.attach(titleBar, maxButton);
    QObject::connect(maxButton, &QPushButton::clicked,
                     &helper, &winframeless::FramelessWindow::toggleMaximized);

    int hoverEvents = 0;
    bool hovered = false;
    QObject::connect(&helper, &winframeless::FramelessWindow::maximizeButtonHoverChanged,
                     [&hoverEvents, &hovered](bool inside) {
        ++hoverEvents;
        hovered = inside;
    });

    window.show();
    spinUntil([&window]() { return window.internalWinId() != 0; });

    const HWND hwnd = reinterpret_cast<HWND>(window.winId());
    RECT clientRect = {0, 0, 0, 0};
    RECT windowRect = {0, 0, 0, 0};
    GetClientRect(hwnd, &clientRect);
    GetWindowRect(hwnd, &windowRect);
    check("client equals window",
          (clientRect.right - clientRect.left == windowRect.right - windowRect.left
           && clientRect.bottom - clientRect.top == windowRect.bottom - windowRect.top) ? 1 : 0,
          1);
    check("platform supported", winframeless::FramelessWindow::isSupported() ? 1 : 0, 1);

    const QPoint labelPos = title->mapTo(&window, title->rect().center());
    const QPoint minPos = minButton->mapTo(&window, minButton->rect().center());
    const QPoint maxPos = maxButton->mapTo(&window, maxButton->rect().center());

    check("title bar caption", hitTest(&window, QPoint(140, 16)), HTCAPTION);
    check("label auto drag", hitTest(&window, labelPos), HTCAPTION);
    check("minimize button", hitTest(&window, minPos), HTCLIENT);
    check("maximize button", hitTest(&window, maxPos), HTMAXBUTTON);
    check("client area", hitTest(&window, QPoint(230, 210)), HTCLIENT);
    check("left resize edge", hitTest(&window, QPoint(2, 210)), HTLEFT);

    // 隐藏的标题栏不得再参与 HTCAPTION 命中，否则会吞掉该区域内容控件的点击。
    titleBar->hide();
    check("hidden title bar not caption", hitTest(&window, QPoint(140, 16)), HTCLIENT);
    titleBar->show();

    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    check("hover enter signal", hoverEvents, 1);
    check("hover enter state", hovered ? 1 : 0, 1);

    // 指针直接移出窗口时系统只投递 WM_NCMOUSELEAVE（需 TrackMouseEvent 登记），
    // 高亮必须随之清除，不能残留到下一次进入。
    SendMessage(hwnd, WM_NCMOUSELEAVE, 0, 0);
    check("nc leave clears hover", hovered ? 1 : 0, 0);
    check("nc leave emits signal", hoverEvents, 2);

    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    check("hover re-enter signal", hoverEvents, 3);

    SendMessage(hwnd, WM_MOUSEMOVE, 0, 0);
    check("hover leave signal", hoverEvents, 4);
    check("hover leave state", hovered ? 1 : 0, 0);

    // 点击最大化按钮（helper 把 NC 消息转成按钮点击）
    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONUP, HTMAXBUTTON, screenLParam(&window, maxPos));
    spinUntil([&hwnd]() { return IsZoomed(hwnd) != FALSE; });
    check("maximize by click", IsZoomed(hwnd) ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) == FALSE; });
    check("restore after click", IsZoomed(hwnd) ? 1 : 0, 0);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) != FALSE; });
    check("maximize", IsZoomed(hwnd) ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) == FALSE; });
    check("restore", IsZoomed(hwnd) ? 1 : 0, 0);

    // 双击最大化按钮：第二次按下被 WM_NCLBUTTONDBLCLK 取代，随后的抬起不能
    // 再触发一次点击，否则会"最大化又还原"。
    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONUP, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONDBLCLK, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONUP, HTMAXBUTTON, screenLParam(&window, maxPos));
    spinUntil([&hwnd]() { return IsZoomed(hwnd) != FALSE; });
    check("double click toggles once", IsZoomed(hwnd) ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) == FALSE; });
    check("restore after double click", IsZoomed(hwnd) ? 1 : 0, 0);

    // 按下最大化按钮后移到按钮外再松手：不得触发最大化，按钮不能停在按下态。
    // 该路径依赖 helper 自己建立鼠标捕获，否则抬起消息根本到不了窗口。
    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTMAXBUTTON, screenLParam(&window, maxPos));
    check("press captures mouse", GetCapture() == hwnd ? 1 : 0, 1);
    check("press sets down", maxButton->isDown() ? 1 : 0, 1);

    const QPoint awayPos(60, 16); // 标题栏左侧：仍在窗口内，但不在按钮上
    SendMessage(hwnd, WM_MOUSEMOVE, 0, clientLParam(&window, awayPos));
    check("drag off clears hover", hovered ? 1 : 0, 0);

    SendMessage(hwnd, WM_LBUTTONUP, 0, clientLParam(&window, awayPos));
    // 负向断言：给可能被错误排队的 click 一个处理窗口。
    processEventsFor(100);
    check("release off no maximize", IsZoomed(hwnd) ? 1 : 0, 0);
    check("release off clears down", maxButton->isDown() ? 1 : 0, 0);
    check("release off drops capture", GetCapture() == nullptr ? 1 : 0, 1);

    // 最大化状态下关闭可缩放：必须先还原，否则最大化按钮成为死键。
    SendMessage(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) != FALSE; });
    check("maximize before resize off", IsZoomed(hwnd) ? 1 : 0, 1);
    spinUntil([&window]() { return window.contentsMargins() != QMargins(); });
    check("maximize applies margins", window.contentsMargins() != QMargins() ? 1 : 0, 1);

    helper.setResizable(false);
    spinUntil([&]() {
        return IsZoomed(hwnd) == FALSE && window.contentsMargins() == QMargins();
    });
    check("restore on resize off", IsZoomed(hwnd) ? 1 : 0, 0);
    check("margins restored", window.contentsMargins() == QMargins() ? 1 : 0, 1);

    // 绕过 helper 直接改边距：最大化/还原不得用旧基线把它覆盖掉。
    window.setContentsMargins(6, 6, 6, 6);
    SendMessage(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    spinUntil([&hwnd]() { return IsZoomed(hwnd) != FALSE; });
    check("external margins survive maximize",
          window.contentsMargins() != QMargins() ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    spinUntil([&window]() { return window.contentsMargins() == QMargins(6, 6, 6, 6); });
    check("external margins adopted",
          window.contentsMargins() == QMargins(6, 6, 6, 6) ? 1 : 0, 1);

    helper.setResizable(true);

    // install()：自设窗口标志、重复调用幂等、随 owner 一起销毁。
    // helper 作为 owner 的子对象，删除窗口时必须能安全摘掉窗口过程与事件过滤器。
    QWidget *installedWindow = new QWidget;
    auto *installed = winframeless::FramelessWindow::install(installedWindow);
    check("install returns helper", installed != nullptr ? 1 : 0, 1);
    check("install sets frameless",
          (installedWindow->windowFlags() & Qt::FramelessWindowHint) ? 1 : 0, 1);
    check("install makes top level", installedWindow->isWindow() ? 1 : 0, 1);
    check("install keeps system menu",
          (installedWindow->windowFlags() & Qt::WindowSystemMenuHint) ? 1 : 0, 1);
    check("install is idempotent",
          winframeless::FramelessWindow::install(installedWindow) == installed ? 1 : 0, 1);

    installedWindow->resize(200, 160);
    installedWindow->show();
    spinUntil([&installedWindow]() { return installedWindow->internalWinId() != 0; });
    check("installed window is native",
          installedWindow->internalWinId() != 0 ? 1 : 0, 1);

    // helper 由 owner 持有：删除窗口后必须同步销毁，不能留下悬空的窗口过程。
    QPointer<winframeless::FramelessWindow> installedGuard(installed);
    delete installedWindow;
    app.processEvents();
    check("install lifetime drops helper", installedGuard.isNull() ? 1 : 0, 1);

    // helper 析构期间不得再通知外部：宿主通常先 delete ui、再销毁成员 helper，
    // 悬停信号若在此时发出，外部槽会访问已释放控件。制造悬停态后显式销毁
    // helper，悬停信号计数必须保持不变。
    QWidget *tearWindow = new QWidget;
    tearWindow->setWindowFlags(tearWindow->windowFlags() | Qt::Window
                               | Qt::FramelessWindowHint);
    tearWindow->resize(300, 200);
    auto *tearBar = new QWidget(tearWindow);
    tearBar->setFixedHeight(32);
    auto *tearMax = new QPushButton(tearBar);
    tearMax->setFixedSize(28, 28);
    auto *tearBarLayout = new QHBoxLayout(tearBar);
    tearBarLayout->setContentsMargins(0, 0, 0, 0);
    tearBarLayout->addStretch();
    tearBarLayout->addWidget(tearMax);
    auto *tearLayout = new QVBoxLayout(tearWindow);
    tearLayout->setContentsMargins(0, 0, 0, 0);
    tearLayout->addWidget(tearBar);
    tearLayout->addStretch();

    auto *tearHelper = new winframeless::FramelessWindow(tearWindow);
    tearHelper->attach(tearBar, tearMax);

    int tearHoverEvents = 0;
    QObject::connect(tearHelper, &winframeless::FramelessWindow::maximizeButtonHoverChanged,
                     tearWindow, [&tearHoverEvents](bool) { ++tearHoverEvents; });

    tearWindow->show();
    spinUntil([tearWindow]() { return tearWindow->internalWinId() != 0; });
    const QPoint tearMaxPos = tearMax->mapTo(tearWindow, tearMax->rect().center());
    SendMessage(reinterpret_cast<HWND>(tearWindow->winId()), WM_NCMOUSEMOVE,
                HTMAXBUTTON, screenLParam(tearWindow, tearMaxPos));
    check("destroy test hover", tearHoverEvents, 1);

    delete tearHelper;
    check("no hover signal on destroy", tearHoverEvents, 1);
    delete tearWindow;

    // 已显示窗口：install() 必须 fail-closed，不改标志、不返回实例。
    QWidget visibleWindow;
    visibleWindow.setWindowFlags(visibleWindow.windowFlags() | Qt::Window);
    visibleWindow.show();
    spinUntil([&visibleWindow]() { return visibleWindow.internalWinId() != 0; });
    check("install rejects visible window",
          winframeless::FramelessWindow::install(&visibleWindow) == nullptr ? 1 : 0, 1);
    check("install keeps visible flags",
          (visibleWindow.windowFlags() & Qt::FramelessWindowHint) ? 0 : 1, 1);

    // 可见窗口已有成员写法实例但缺少无边框标志：不能安全补标志，必须 fail-closed。
    QWidget visibleMemberWindow;
    winframeless::FramelessWindow visibleMemberHelper(&visibleMemberWindow);
    visibleMemberWindow.show();
    spinUntil([&visibleMemberWindow]() { return visibleMemberWindow.internalWinId() != 0; });
    check("install rejects flagless visible helper",
          winframeless::FramelessWindow::install(&visibleMemberWindow) == nullptr ? 1 : 0, 1);
    check("flagless visible helper untouched",
          (visibleMemberWindow.windowFlags() & Qt::FramelessWindowHint) ? 0 : 1, 1);

    // 成员写法的实例也挂在 owner 名下：install() 应复用，而不是再建一个。
    QWidget memberWindow;
    winframeless::FramelessWindow memberHelper(&memberWindow);
    check("install reuses member helper",
          winframeless::FramelessWindow::install(&memberWindow) == &memberHelper ? 1 : 0, 1);
    check("install completes member flags",
          (memberWindow.windowFlags() & Qt::FramelessWindowHint) ? 1 : 0, 1);

    // TitleBar：attach 自动接管最大化按钮与悬停，点击走 maximizeRequested。
    QWidget barWindow;
    barWindow.setWindowTitle(QStringLiteral("titlebar"));
    auto *barHelper = winframeless::FramelessWindow::install(&barWindow);
    auto *bar = new winframeless::TitleBar(&barWindow);
    bar->setTitle(QStringLiteral("Hello"));
    auto *titleLayout = new QVBoxLayout(&barWindow);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->addWidget(bar);
    titleLayout->addStretch();
    barHelper->attach(bar);

    check("titlebar keeps title", bar->title() == QStringLiteral("Hello") ? 1 : 0, 1);
    check("titlebar wires maximize button",
          barHelper->maximizeButton() == bar->maximizeButton() ? 1 : 0, 1);
    check("titlebar has close button", bar->closeButton() != nullptr ? 1 : 0, 1);

    barWindow.resize(420, 240);
    barWindow.show();
    spinUntil([&barWindow]() { return barWindow.internalWinId() != 0; });

    // 自动图标：宿主 windowIcon 变化应同步到 TitleBar。
    QPixmap hostIcon(16, 16);
    hostIcon.fill(Qt::red);
    barWindow.setWindowIcon(QIcon(hostIcon));
    spinUntil([&bar]() {
        return bar->icon().pixmap(16, 16).toImage().pixelColor(8, 8) == QColor(Qt::red);
    });
    check("titlebar follows host icon",
          bar->icon().pixmap(16, 16).toImage().pixelColor(8, 8) == QColor(Qt::red) ? 1 : 0, 1);

    // 显式图标优先：宿主后续换图标不得覆盖。
    QPixmap explicitIcon(16, 16);
    explicitIcon.fill(Qt::blue);
    bar->setIcon(QIcon(explicitIcon));
    QPixmap otherHostIcon(16, 16);
    otherHostIcon.fill(Qt::green);
    barWindow.setWindowIcon(QIcon(otherHostIcon));
    // 负向断言：给可能被错误同步的图标一个处理窗口。
    processEventsFor(50);
    check("explicit icon kept",
          bar->icon().pixmap(16, 16).toImage().pixelColor(8, 8) == QColor(Qt::blue) ? 1 : 0, 1);

    // 空图标恢复自动跟随。
    bar->setIcon(QIcon());
    spinUntil([&bar]() {
        return bar->icon().pixmap(16, 16).toImage().pixelColor(8, 8) == QColor(Qt::green);
    });
    check("empty icon restores auto",
          bar->icon().pixmap(16, 16).toImage().pixelColor(8, 8) == QColor(Qt::green) ? 1 : 0, 1);

    const HWND barHwnd = reinterpret_cast<HWND>(barWindow.winId());
    QWidget *barMax = bar->maximizeButton();
    const QPoint barMaxPos = barMax->mapTo(&barWindow, barMax->rect().center());
    SendMessage(barHwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&barWindow, barMaxPos));
    check("titlebar hover wired", bar->isMaximizeButtonHovered() ? 1 : 0, 1);

    static_cast<QAbstractButton *>(barMax)->click();
    spinUntil([&barHwnd]() { return IsZoomed(barHwnd) != FALSE; });
    check("titlebar maximize by button", IsZoomed(barHwnd) ? 1 : 0, 1);

    SendMessage(barHwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    spinUntil([&barHwnd]() { return IsZoomed(barHwnd) == FALSE; });

    // 窗口不可最大化时，标题栏的最大化键应同步置灰，而不是留下一个死键。
    barHelper->setResizable(false);
    check("titlebar max disabled", bar->isMaximizeEnabled() ? 0 : 1, 1);
    barHelper->setResizable(true);
    check("titlebar max re-enabled", bar->isMaximizeEnabled() ? 1 : 0, 1);

    bar->setMaximizeButtonVisible(false);
    check("titlebar max hidden", bar->maximizeButton()->isVisible() ? 0 : 1, 1);
    bar->setMaximizeButtonVisible(true);
    check("titlebar max shown", bar->maximizeButton()->isVisible() ? 1 : 0, 1);

    // 普通标题栏：attach(titleBar) 不得清空用户手动设置的按钮（旧行为会清空）。
    QWidget plainWindow;
    auto *plainHelper = winframeless::FramelessWindow::install(&plainWindow);
    auto *plainBar = new QWidget(&plainWindow);
    auto *manualMax = new QPushButton(&plainWindow);
    plainHelper->setMaximizeButton(manualMax);
    plainHelper->attach(plainBar);
    check("attach keeps manual max button",
          plainHelper->maximizeButton() == manualMax ? 1 : 0, 1);
    plainHelper->attach(plainBar, nullptr);
    check("attach nullptr clears max button",
          plainHelper->maximizeButton() == nullptr ? 1 : 0, 1);

    // QDialog：install() 不再追加 Qt::Window（它本来就是顶层窗口）；
    // 固定尺寸 + 仅关闭键的标题栏是对话框最常见的组合。
    QDialog dialog;
    auto *dialogHelper = winframeless::FramelessWindow::install(&dialog);
    check("install on dialog", dialogHelper != nullptr ? 1 : 0, 1);
    check("dialog is frameless",
          (dialog.windowFlags() & Qt::FramelessWindowHint) ? 1 : 0, 1);
    check("install null returns null",
          winframeless::FramelessWindow::install(nullptr) == nullptr ? 1 : 0, 1);

    auto *dialogBar = new winframeless::TitleBar(&dialog);
    dialogBar->setMinimizeButtonVisible(false);
    dialogBar->setMaximizeButtonVisible(false);
    dialogHelper->setResizable(false);
    dialogHelper->attach(dialogBar);

    auto *dialogLayout = new QVBoxLayout(&dialog);
    dialogLayout->setContentsMargins(0, 0, 0, 0);
    dialogLayout->addWidget(dialogBar);
    dialogLayout->addStretch();
    dialog.setFixedSize(360, 200);
    dialog.show();
    spinUntil([&dialog]() { return dialog.internalWinId() != 0; });

    check("dialog bar max disabled", dialogBar->isMaximizeEnabled() ? 0 : 1, 1);
    // 用 isHidden() 而不是 isVisible()：后者要求整条父链已映射，show() 之后
    // processEvents() 不保证完成映射，窗口管理器繁忙时会偶发返回 false，
    // 让这三条断言随机失败。这里验证的是"是否被显式隐藏"，与映射时序无关。
    check("dialog bar max hidden", dialogBar->maximizeButton()->isHidden() ? 1 : 0, 1);
    check("dialog bar min hidden", dialogBar->minimizeButton()->isHidden() ? 1 : 0, 1);
    check("dialog bar close visible", dialogBar->closeButton()->isHidden() ? 0 : 1, 1);
    dialog.close();

    std::printf("%s (%d failure)\n", g_failures == 0 ? "ALL PASSED" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
#endif
}

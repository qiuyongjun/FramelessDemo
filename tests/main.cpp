#include "FramelessHelper.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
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
#endif

} // namespace

int main(int argc, char *argv[])
{
#ifndef Q_OS_WIN
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    std::printf("SKIP: FramelessHelper 仅在 Windows 上生效\n");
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

    FramelessHelper helper(&window);
    helper.attach(titleBar, maxButton);
    QObject::connect(maxButton, &QPushButton::clicked,
                     &helper, &FramelessHelper::toggleMaximized);

    int hoverEvents = 0;
    bool hovered = false;
    QObject::connect(&helper, &FramelessHelper::maximizeButtonHoverChanged,
                     [&hoverEvents, &hovered](bool inside) {
        ++hoverEvents;
        hovered = inside;
    });

    window.show();
    app.processEvents();
    QThread::msleep(300);

    const HWND hwnd = reinterpret_cast<HWND>(window.winId());
    RECT clientRect = {0, 0, 0, 0};
    RECT windowRect = {0, 0, 0, 0};
    GetClientRect(hwnd, &clientRect);
    GetWindowRect(hwnd, &windowRect);
    check("client equals window",
          (clientRect.right - clientRect.left == windowRect.right - windowRect.left
           && clientRect.bottom - clientRect.top == windowRect.bottom - windowRect.top) ? 1 : 0,
          1);
    check("platform supported", FramelessHelper::isSupported() ? 1 : 0, 1);

    const QPoint labelPos = title->mapTo(&window, title->rect().center());
    const QPoint minPos = minButton->mapTo(&window, minButton->rect().center());
    const QPoint maxPos = maxButton->mapTo(&window, maxButton->rect().center());

    check("title bar caption", hitTest(&window, QPoint(140, 16)), HTCAPTION);
    check("label auto drag", hitTest(&window, labelPos), HTCAPTION);
    check("minimize button", hitTest(&window, minPos), HTCLIENT);
    check("maximize button", hitTest(&window, maxPos), HTMAXBUTTON);
    check("client area", hitTest(&window, QPoint(230, 210)), HTCLIENT);
    check("left resize edge", hitTest(&window, QPoint(2, 210)), HTLEFT);

    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    check("hover enter signal", hoverEvents, 1);
    check("hover enter state", hovered ? 1 : 0, 1);

    SendMessage(hwnd, WM_MOUSEMOVE, 0, 0);
    check("hover leave signal", hoverEvents, 2);
    check("hover leave state", hovered ? 1 : 0, 0);

    // 点击最大化按钮（helper 把 NC 消息转成按钮点击）
    SendMessage(hwnd, WM_NCMOUSEMOVE, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTMAXBUTTON, screenLParam(&window, maxPos));
    SendMessage(hwnd, WM_NCLBUTTONUP, HTMAXBUTTON, screenLParam(&window, maxPos));
    QThread::msleep(400);
    app.processEvents();
    check("maximize by click", IsZoomed(hwnd) ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    QThread::msleep(400);
    app.processEvents();
    check("restore after click", IsZoomed(hwnd) ? 1 : 0, 0);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    QThread::msleep(400);
    app.processEvents();
    check("maximize", IsZoomed(hwnd) ? 1 : 0, 1);

    SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    QThread::msleep(400);
    app.processEvents();
    check("restore", IsZoomed(hwnd) ? 1 : 0, 0);

    std::printf("%s (%d failure)\n", g_failures == 0 ? "ALL PASSED" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
#endif
}

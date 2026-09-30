#include "FramelessHelper.h"

#include <QWidget>

#ifdef Q_OS_WIN
#include <Windows.h>
#include <dwmapi.h>
#include <windowsx.h>

#pragma comment (lib, "Dwmapi.lib")
#pragma comment (lib, "user32.lib")
#endif

FramelessHelper::FramelessHelper(QWidget *owner) :
    m_owner(owner),
    m_borderWidth(4),
    m_resizable(true),
    m_aeroEnabled(true),
    m_maximizedMarginsApplied(false),
    m_margins(owner ? owner->contentsMargins() : QMargins()),
    m_frames()
{
}

void FramelessHelper::setResizable(bool resizable)
{
    m_resizable = resizable;
    syncMaximizeButtonHint();
    applyNativeStyle();
}

void FramelessHelper::setResizeBorderWidth(int width)
{
    m_borderWidth = qMax(1, width);
}

void FramelessHelper::setTitleBar(QWidget *titleBar)
{
    m_titleBar = titleBar;
}

void FramelessHelper::addDragWidget(QWidget *widget)
{
    if (!widget)
        return;

    for (const QPointer<QWidget> &item : m_dragWidgets) {
        if (item.data() == widget)
            return;
    }
    m_dragWidgets.append(QPointer<QWidget>(widget));
}

void FramelessHelper::setAeroEnabled(bool enabled)
{
    m_aeroEnabled = enabled;
    syncMaximizeButtonHint();
    applyNativeStyle();
}

void FramelessHelper::apply()
{
    applyNativeStyle();
}

void FramelessHelper::setContentsMargins(const QMargins &margins)
{
    m_margins = margins;
    if (m_owner)
        m_owner->setContentsMargins(m_margins + m_frames);
}

void FramelessHelper::setContentsMargins(int left, int top, int right, int bottom)
{
    setContentsMargins(QMargins(left, top, right, bottom));
}

QMargins FramelessHelper::contentsMargins() const
{
    if (!m_owner)
        return m_margins;
    return m_owner->contentsMargins() - m_frames;
}

QRect FramelessHelper::contentsRect() const
{
    if (!m_owner)
        return QRect();

    QRect rect = m_owner->contentsRect();
    rect.adjust(-m_frames.left(), -m_frames.top(),
                m_frames.right(), m_frames.bottom());
    return rect;
}

void FramelessHelper::getContentsMargins(int *left, int *top, int *right, int *bottom) const
{
    const QMargins margins = contentsMargins();
    if (left)
        *left = margins.left();
    if (top)
        *top = margins.top();
    if (right)
        *right = margins.right();
    if (bottom)
        *bottom = margins.bottom();
}

void FramelessHelper::syncMaximizeButtonHint()
{
    if (!m_owner)
        return;

    const bool enabled = m_resizable && m_aeroEnabled;
    Qt::WindowFlags flags = m_owner->windowFlags();
    Qt::WindowFlags updatedFlags = flags;

    if (enabled)
        updatedFlags |= Qt::WindowMaximizeButtonHint;
    else
        updatedFlags &= ~Qt::WindowMaximizeButtonHint;

    if (updatedFlags == flags)
        return;

    const bool visible = m_owner->isVisible();
    m_owner->setWindowFlags(updatedFlags);
    if (visible)
        m_owner->setVisible(true);
}

void FramelessHelper::applyNativeStyle()
{
#ifdef Q_OS_WIN
    if (!m_owner)
        return;

    HWND hwnd = reinterpret_cast<HWND>(m_owner->winId());
    if (!hwnd)
        return;

    const LONG_PTR oldStyle = GetWindowLongPtr(hwnd, GWL_STYLE);
    LONG_PTR newStyle = oldStyle;

    if (m_resizable)
        newStyle |= WS_THICKFRAME;
    else
        newStyle &= ~static_cast<LONG_PTR>(WS_THICKFRAME);

    if (m_resizable && m_aeroEnabled)
        newStyle |= WS_MAXIMIZEBOX;
    else
        newStyle &= ~static_cast<LONG_PTR>(WS_MAXIMIZEBOX);

    if (m_aeroEnabled)
        newStyle |= WS_CAPTION;
    else
        newStyle &= ~static_cast<LONG_PTR>(WS_CAPTION);

    if (newStyle != oldStyle) {
        SetWindowLongPtr(hwnd, GWL_STYLE, newStyle);
        // 修改窗口样式后必须通知系统重新计算非客户区，否则运行时切换可能不生效。
        SetWindowPos(hwnd, 0, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }

    const MARGINS shadow = m_aeroEnabled ? MARGINS{1, 1, 1, 1}
                                         : MARGINS{0, 0, 0, 0};
    DwmExtendFrameIntoClientArea(hwnd, &shadow);

    if (m_owner->isMaximized() && !m_owner->isFullScreen()) {
        m_maximizedMarginsApplied = false;
        updateMaximizedMargins(true);
    }
#else
    Q_UNUSED(m_owner)
#endif
}

void FramelessHelper::updateMaximizedMargins(bool maximized, unsigned int dpi)
{
#ifdef Q_OS_WIN
    if (!m_owner)
        return;

    // 系统最大化 WS_THICKFRAME 窗口时会把缩放边框（四周各约 8px）推到工作区外，
    // 而 NCCALCSIZE 让客户区等于整个窗口，内容随之越界被裁。
    // 因此：最大化时只补边框（排除 WS_CAPTION，否则标题栏高度也被计入，
    // 顶部会垫出空白条）；非最大化/全屏时撤掉补偿。
    if (maximized && !m_owner->isFullScreen()) {
        RECT frame = {0, 0, 0, 0};
        if (!AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW & ~WS_CAPTION, FALSE, 0))
            return;

        const qreal scale = dpi > 0
                ? static_cast<qreal>(dpi) / 96.0
                : qMax<qreal>(1.0, m_owner->devicePixelRatioF());
        const QMargins frames(
            qRound(qAbs(static_cast<qreal>(frame.left)) / scale),
            qRound(qAbs(static_cast<qreal>(frame.top)) / scale),
            qRound(qAbs(static_cast<qreal>(frame.right)) / scale),
            qRound(qAbs(static_cast<qreal>(frame.bottom)) / scale));

        if (!m_maximizedMarginsApplied || m_frames != frames) {
            m_frames = frames;
            m_maximizedMarginsApplied = true;
            m_owner->setContentsMargins(m_margins + m_frames);
        }
    } else {
        if (m_maximizedMarginsApplied || m_frames != QMargins()) {
            m_frames = QMargins();
            m_maximizedMarginsApplied = false;
            m_owner->setContentsMargins(m_margins);
        }
    }
#else
    Q_UNUSED(maximized)
    Q_UNUSED(dpi)
#endif
}

bool FramelessHelper::isDragWidget(QWidget *widget) const
{
    if (!widget)
        return false;

    for (QWidget *current = widget; current; current = current->parentWidget()) {
        for (const QPointer<QWidget> &item : m_dragWidgets) {
            if (item.data() == current)
                return true;
        }
    }
    return false;
}

bool FramelessHelper::nativeEvent(const QByteArray &eventType, void *message,
                                  NativeEventResult *result)
{
#ifdef Q_OS_WIN
    if (eventType != QByteArrayLiteral("windows_generic_MSG") &&
            eventType != QByteArrayLiteral("windows_dispatcher_MSG"))
        return false;
    if (!message || !result)
        return false;

#if (QT_VERSION == QT_VERSION_CHECK(5, 11, 1))
    MSG *msg = *reinterpret_cast<MSG **>(message);
#else
    MSG *msg = reinterpret_cast<MSG *>(message);
#endif
    if (!msg)
        return false;

    return handleWindowsMessage(msg, result);
#else
    Q_UNUSED(eventType)
    Q_UNUSED(message)
    Q_UNUSED(result)
    return false;
#endif
}

#ifdef Q_OS_WIN
bool FramelessHelper::handleWindowsMessage(void *message, NativeEventResult *result)
{
    MSG *msg = reinterpret_cast<MSG *>(message);

    switch (msg->message) {
    case WM_NCCALCSIZE:
        // wParam 为 FALSE 时 lParam 是 RECT，不能按 NCCALCSIZE_PARAMS 解引用。
        *result = 0;
        return true;

    case WM_NCHITTEST: {
        // 用消息自带坐标而非 QCursor::pos()：触摸/笔输入时鼠标位置不反映
        // 实际触点，会导致命中测试错乱；GET_X_LPARAM 对多显示器负坐标同样正确。
        const QPoint globalPos(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
        const QPoint localPos = m_owner->mapFromGlobal(globalPos);
        const QRect windowRect = m_owner->rect();

        if (m_resizable && !m_owner->isMaximized() && !m_owner->isFullScreen() &&
                windowRect.contains(localPos)) {
            const bool resizeWidth = m_owner->minimumWidth() != m_owner->maximumWidth();
            const bool resizeHeight = m_owner->minimumHeight() != m_owner->maximumHeight();
            const int border = m_borderWidth;
            const int x = localPos.x();
            const int y = localPos.y();
            const bool left = x < border;
            const bool right = x >= windowRect.width() - border;
            const bool top = y < border;
            const bool bottom = y >= windowRect.height() - border;

            if (resizeWidth && resizeHeight) {
                if (left && top) {
                    *result = HTTOPLEFT;
                    return true;
                }
                if (right && top) {
                    *result = HTTOPRIGHT;
                    return true;
                }
                if (left && bottom) {
                    *result = HTBOTTOMLEFT;
                    return true;
                }
                if (right && bottom) {
                    *result = HTBOTTOMRIGHT;
                    return true;
                }
            }
            if (resizeWidth && left) {
                *result = HTLEFT;
                return true;
            }
            if (resizeWidth && right) {
                *result = HTRIGHT;
                return true;
            }
            if (resizeHeight && top) {
                *result = HTTOP;
                return true;
            }
            if (resizeHeight && bottom) {
                *result = HTBOTTOM;
                return true;
            }
        }

        QWidget *titleBar = m_titleBar.data();
        if (!titleBar)
            return false;

        const QPoint titleBarPos = titleBar->mapFromGlobal(globalPos);
        if (!titleBar->rect().contains(titleBarPos))
            return false;

        QWidget *child = titleBar->childAt(titleBarPos);
        if (!child || isDragWidget(child)) {
            *result = HTCAPTION;
            return true;
        }
        return false;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = reinterpret_cast<MINMAXINFO *>(msg->lParam);
        HMONITOR monitor = MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO monitorInfo = {sizeof(MONITORINFO)};
        if (info && monitor && GetMonitorInfo(monitor, &monitorInfo)) {
            // 最大化尺寸约束到工作区：双击标题栏最大化时，系统会用此尺寸摆放窗口，
            // 配合 NCCALCSIZE 清空非客户区，避免顶部多出框架白条、不覆盖任务栏。
            // Aero 半屏对接由 WM_SIZING/WM_WINDOWPOSCHANGING 决定，不读 ptMaxSize，故不冲突。
            info->ptMaxPosition.x = monitorInfo.rcWork.left - monitorInfo.rcMonitor.left;
            info->ptMaxPosition.y = monitorInfo.rcWork.top - monitorInfo.rcMonitor.top;
            info->ptMaxSize.x = monitorInfo.rcWork.right - monitorInfo.rcWork.left;
            info->ptMaxSize.y = monitorInfo.rcWork.bottom - monitorInfo.rcWork.top;
        }
        return false;
    }

    case WM_SIZE:
        if (msg->wParam == SIZE_MAXIMIZED)
            updateMaximizedMargins(true);
        else if (msg->wParam == SIZE_RESTORED)
            updateMaximizedMargins(false);
        return false;

    case WM_DPICHANGED:
        if (m_owner->isMaximized() && !m_owner->isFullScreen()) {
            m_maximizedMarginsApplied = false;
            updateMaximizedMargins(true, HIWORD(msg->wParam));
        }
        return false;

    default:
        return false;
    }
}
#endif

void FramelessHelper::prepareForFullScreen()
{
    if (!m_owner)
        return;

    m_owner->setContentsMargins(m_margins);
    m_frames = QMargins();
    m_maximizedMarginsApplied = false;
}

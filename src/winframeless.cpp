#include "winframeless.h"
#include "winframeless_titlebar.h"

#include <QAbstractButton>
#include <QDebug>
#include <QEvent>
#include <QLabel>
#include <QTimer>
#include <QWidget>

// 系统头文件必须位于命名空间之外：否则 Win32 声明会被包进 winframeless，
// 同一编译单元后续任何需要全局 Windows 声明的头文件都会编译失败。
#ifdef Q_OS_WIN
#include <Windows.h>
#include <dwmapi.h>
#include <windowsx.h>
#endif

namespace winframeless {

#ifdef Q_OS_WIN

namespace {

// Qt 5.11.1 的 nativeEvent 参数是 MSG* 的指针，其余版本直接是 MSG*。
MSG *windowsMessage(void *message)
{
#if (QT_VERSION == QT_VERSION_CHECK(5, 11, 1))
    return *reinterpret_cast<MSG **>(message);
#else
    return reinterpret_cast<MSG *>(message);
#endif
}

// AdjustWindowRectEx 不感知 DPI（按主显示器 DPI 计算），窗口在缩放不同的显示器上
// 最大化时会与按窗口自身 DPI 的换算不一致。Win10 1607+ 提供 ForDpi 版本，但更早
// 系统没有该导出符号，静态导入会导致程序无法加载，故按需动态解析，失败时回退。
typedef BOOL (WINAPI *AdjustWindowRectExForDpiFn)(LPRECT, DWORD, BOOL, DWORD, UINT);
typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);

// Win11 起系统会给带 WS_THICKFRAME 的顶层窗口加约 8px 圆角。本方案让客户区直通
// 窗口矩形（WM_NCCALCSIZE 返回 0），圆角会直接裁掉窗口四角的内容（深色标题栏
// 两角出现缺口），故显式关闭圆角。该属性在 Win10 上不被识别，调用返回失败，
// 忽略即可，无需按系统版本分支。
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#  define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
static const DWORD kDwmcpDoNotRound = 1; // DWM_WINDOW_CORNER_PREFERENCE::DWMWCP_DONOTROUND

AdjustWindowRectExForDpiFn resolveAdjustWindowRectExForDpi()
{
    static AdjustWindowRectExForDpiFn fn = reinterpret_cast<AdjustWindowRectExForDpiFn>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi"));
    return fn;
}

UINT dpiOfWindow(HWND hwnd)
{
    if (!hwnd)
        return 0;

    static GetDpiForWindowFn fn = reinterpret_cast<GetDpiForWindowFn>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    return fn ? fn(hwnd) : 0;
}

// 命中判断统一在宿主窗口的客户区坐标系里进行：Qt 的全局逻辑坐标按屏幕保留
// 各自的原点（副屏逻辑原点并不等于物理原点除以 DPR），直接缩放全局坐标在
// 原点非零、缩放不同的屏幕上会出现偏移。因此先用 ScreenToClient 把消息坐标
// 转为客户区物理像素，再按窗口自身 DPR 换算为逻辑像素。
QPoint qtLocalPosFromPhysical(QWidget *owner, int x, int y)
{
    const qreal dpr = owner->devicePixelRatioF();
    return QPoint(qRound(x / dpr), qRound(y / dpr));
}

// 非客户区鼠标消息与 WM_NCHITTEST 的 lParam 都是屏幕物理像素。
QPoint qtLocalPos(HWND hwnd, QWidget *owner, LPARAM lParam)
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    if (!hwnd || !ScreenToClient(hwnd, &pt))
        return QPoint();

    return qtLocalPosFromPhysical(owner, pt.x, pt.y);
}

// 窗口持有捕获时鼠标消息按客户区投递，lParam 已是客户区物理像素。
QPoint qtLocalPosFromClient(QWidget *owner, LPARAM lParam)
{
    return qtLocalPosFromPhysical(owner, GET_X_LPARAM(lParam),
                                  GET_Y_LPARAM(lParam));
}

} // namespace
#endif

// 构造时即以 owner 为 QObject 父对象：install() 与成员写法共用同一套持有语义，
// install() 也能通过 findChild 识别已存在的实例，避免重复挂接窗口过程。
FramelessWindow::FramelessWindow(QWidget *owner) :
    QObject(owner),
    m_owner(owner),
    m_borderWidth(4),
    m_resizable(true),
    m_aeroEnabled(true),
    m_autoDetectDragWidgets(true),
    m_maximizedMarginsApplied(false),
    m_marginsCaptured(false),
    m_maximizeHovered(false),
    m_maximizePressed(false),
    m_ncMouseTracked(false),
    m_windowFlagWarned(false),
    m_frames()
{
    // nativeEvent 的命中测试直接解引用 owner，nullptr 会在运行期崩溃，提前断言。
    Q_ASSERT(owner);
    if (!owner)
        return;

    // 自动接管窗口事件；原生消息由窗口过程钩子处理。
    owner->installEventFilter(this);
}

FramelessWindow::~FramelessWindow()
{
    // 析构期间不得再向外部发信号：宿主通常先 delete ui、再析构成员 helper，
    // 此时挂在宿主对象上的槽仍处于连接状态，收到悬停变化会访问已释放的控件。
    // 先断开以本对象为发送方的所有连接，再复位内部状态。
    disconnect();
    // 按钮控件可能比 helper 活得久：先撤销按压/捕获与悬停态，避免残留按下或高亮。
    cancelMaximizeButtonPress();
    updateMaximizeButtonHover(false);

#ifdef Q_OS_WIN
    uninstallNativeHook();
#endif
    if (m_owner)
        m_owner->removeEventFilter(this);
}

bool FramelessWindow::isSupported()
{
#ifdef Q_OS_WIN
    // Win7 关闭 DWM 合成时没有阴影与贴靠语义，提前返回不支持。
    BOOL composition = FALSE;
    return SUCCEEDED(DwmIsCompositionEnabled(&composition)) && composition;
#else
    return false;
#endif
}

FramelessWindow *FramelessWindow::install(QWidget *window)
{
    if (!window)
        return nullptr;

    // 已接入（install 或成员写法）时复用同一实例，避免重复挂接窗口过程。
    FramelessWindow *existing =
            window->findChild<FramelessWindow *>(QString(), Qt::FindDirectChildrenOnly);

    // 可见窗口改标志会销毁并重建原生窗口，钩子与最大化状态都会丢，窗口还会被隐藏。
    // 已正确接入的可见窗口直接复用；未接入或缺少无边框标志的一律 fail-closed。
    if (window->isVisible()) {
        if (existing) {
            // 可见窗口不能安全补齐标志（会重建原生窗口），实例又未接入成功：
            // 按 fail-closed 返回 nullptr，避免调用方误以为无边框已生效。
            if (!window->windowFlags().testFlag(Qt::FramelessWindowHint)) {
                qWarning("winframeless::FramelessWindow::install: 窗口已有实例但缺少"
                         "无边框标志，请在 show() 前设置 Qt::FramelessWindowHint。");
                return nullptr;
            }
            return existing;
        }
        qWarning("winframeless::FramelessWindow::install: 窗口已显示，"
                 "必须在 show() 之前调用；本次调用被忽略。");
        return nullptr;
    }

    // 成员写法可能已手动设置过标志；这里补齐，使两种接入方式混用时行为一致。
    const Qt::WindowFlags flags = window->windowFlags();
    Qt::WindowFlags updated = flags | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint;
    // QWidget 默认是子部件，Qt::Window 才能让它成为独立顶层窗口。
    if (!window->isWindow())
        updated |= Qt::Window;

    if (updated != flags)
        window->setWindowFlags(updated);

    if (existing)
        return existing;

    // 构造函数已把实例挂到 window 名下，随窗口一起销毁。
    return new FramelessWindow(window);
}

void FramelessWindow::attach(QWidget *titleBar)
{
    setTitleBar(titleBar);
    // TitleBar 自带最大化按钮；普通标题栏保留用户此前 setMaximizeButton() 的设置。
    if (TitleBar *bar = qobject_cast<TitleBar *>(titleBar))
        setMaximizeButton(bar->maximizeButton());
    apply();
}

void FramelessWindow::attach(QWidget *titleBar, QWidget *maximizeButton)
{
    // 显式两参形式：maximizeButton 为 nullptr 即清除已设置的按钮。
    setTitleBar(titleBar);
    setMaximizeButton(maximizeButton);
    apply();
}

void FramelessWindow::wireTitleBar(QWidget *titleBar)
{
    if (m_wiredTitleBar.data() == titleBar)
        return;

    // 换标题栏时断开旧 TitleBar 的接线，避免旧控件仍能触发最大化。
    if (TitleBar *oldBar = qobject_cast<TitleBar *>(m_wiredTitleBar.data())) {
        disconnect(this, nullptr, oldBar, nullptr);
        disconnect(oldBar, nullptr, this, nullptr);
    }
    m_wiredTitleBar = titleBar;

    TitleBar *bar = qobject_cast<TitleBar *>(titleBar);
    if (!bar)
        return;

    connect(this, &FramelessWindow::maximizeButtonHoverChanged, bar,
            [bar](bool hovered) { bar->setMaximizeButtonHovered(hovered); });
    connect(bar, &TitleBar::maximizeRequested, this,
            [this]() { toggleMaximized(); });

    syncTitleBarMaximizeState();
}

void FramelessWindow::syncTitleBarMaximizeState()
{
    if (TitleBar *bar = qobject_cast<TitleBar *>(m_wiredTitleBar.data()))
        bar->setMaximizeEnabled(canMaximize());
}

void FramelessWindow::setAutoDetectDragWidgets(bool enabled)
{
    m_autoDetectDragWidgets = enabled;
}

void FramelessWindow::setResizable(bool resizable)
{
    m_resizable = resizable;
    if (!canMaximize()) {
        updateMaximizeButtonHover(false);
        restoreIfCannotMaximize();
    }
    syncMaximizeButtonHint();
    syncTitleBarMaximizeState();
    applyNativeStyle();
}

void FramelessWindow::setResizeBorderWidth(int width)
{
    m_borderWidth = qMax(1, width);
}

void FramelessWindow::setTitleBar(QWidget *titleBar)
{
    if (m_titleBar.data() == titleBar)
        return;

    // 标题栏必须位于宿主窗口内，否则 mapFromGlobal/childAt 永远命中不到。
    if (titleBar && m_owner && titleBar != m_owner
            && titleBar->window() != m_owner.data()) {
        qWarning("FramelessWindow::setTitleBar: 标题栏必须是宿主窗口内的控件，"
                 "否则命中测试不会生效。");
    }

    m_titleBar = titleBar;
    // 换标题栏后旧白名单失效：残留项可能把新标题栏上的交互控件判为可拖动区域。
    m_dragWidgets.clear();

    wireTitleBar(titleBar);
}

QWidget *FramelessWindow::titleBar() const
{
    return m_titleBar.data();
}

void FramelessWindow::addDragWidget(QWidget *widget)
{
    if (!widget)
        return;

    if (m_owner && widget->window() != m_owner.data()) {
        qWarning("FramelessWindow::addDragWidget: 控件不在宿主窗口内，"
                 "拖动命中不会生效。");
    }

    for (const QPointer<QWidget> &item : m_dragWidgets) {
        if (item.data() == widget)
            return;
    }
    m_dragWidgets.append(QPointer<QWidget>(widget));
}

void FramelessWindow::setMaximizeButton(QWidget *button)
{
    if (m_maximizeButton.data() == button)
        return;

    if (button && m_owner && button->window() != m_owner.data()) {
        qWarning("FramelessWindow::setMaximizeButton: 按钮不在宿主窗口内，"
                 "HTMAXBUTTON 命中不会生效。");
    }

    // 换按钮时清掉旧按钮上的按下/悬停态，避免残留高亮，也避免捕获留在旧按钮上。
    cancelMaximizeButtonPress();
    updateMaximizeButtonHover(false);
    m_maximizeButton = button;
}

QWidget *FramelessWindow::maximizeButton() const
{
    return m_maximizeButton.data();
}

void FramelessWindow::setAeroEnabled(bool enabled)
{
    m_aeroEnabled = enabled;
    if (!canMaximize()) {
        updateMaximizeButtonHover(false);
        restoreIfCannotMaximize();
    }
    syncMaximizeButtonHint();
    syncTitleBarMaximizeState();
    applyNativeStyle();
}

void FramelessWindow::apply()
{
    applyNativeStyle();
}

void FramelessWindow::setContentsMargins(const QMargins &margins)
{
    // 显式设定即视为新的基线：后续最大化补偿在此之上叠加。
    m_margins = margins;
    m_marginsCaptured = true;
    if (m_owner)
        m_owner->setContentsMargins(m_margins + m_frames);
}

void FramelessWindow::setContentsMargins(int left, int top, int right, int bottom)
{
    setContentsMargins(QMargins(left, top, right, bottom));
}

QMargins FramelessWindow::contentsMargins() const
{
    if (!m_owner)
        return m_margins;
    return m_owner->contentsMargins() - m_frames;
}

QRect FramelessWindow::contentsRect() const
{
    if (!m_owner)
        return QRect();

    QRect rect = m_owner->contentsRect();
    rect.adjust(-m_frames.left(), -m_frames.top(),
                m_frames.right(), m_frames.bottom());
    return rect;
}

void FramelessWindow::getContentsMargins(int *left, int *top, int *right, int *bottom) const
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

void FramelessWindow::ensureBaseMargins()
{
    // 基线必须在 setupUi 之后采集：helper 在宿主的初始化列表中构造，若在构造函数
    // 里快照，设计器给根布局设置的非零边距会在首次最大化时被 (0,0,0,0) 覆盖，
    // 且还原后不再恢复。故推迟到首次真正应用原生样式（Show/WinIdChange）时采集。
    if (m_marginsCaptured || !m_owner)
        return;

    m_margins = m_owner->contentsMargins();
    m_marginsCaptured = true;
}

void FramelessWindow::syncMaximizeButtonHint()
{
    if (!m_owner)
        return;

    // setWindowFlags 对可见窗口会销毁并重建原生窗口（闪烁、丢失最大化等原生状态），
    // 故只在窗口显示前同步 Qt 标志；显示后由 applyNativeStyle() 独占维护
    // WS_MAXIMIZEBOX，效果一致且不触发重建。
    if (m_owner->isVisible())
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

    m_owner->setWindowFlags(updatedFlags);
}

void FramelessWindow::restoreIfCannotMaximize()
{
    // 最大化入口（最大化按钮、双击标题栏、Win+Up）都建立在"可缩放 + Aero"之上，
    // 两者被关闭后 toggleMaximized() 会直接返回。若窗口此时仍停在最大化状态，
    // 最大化按钮就成了死键，只能靠拖动标题栏脱身，故先还原再摘除样式位。
    if (!m_owner || !m_owner->isMaximized())
        return;

#ifdef Q_OS_WIN
    // 与 toggleMaximized() 同源：走系统语义。此刻 WS_MAXIMIZEBOX 尚未摘除。
    if (HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId())) {
        SendMessageW(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
        return;
    }
#endif

    m_owner->showNormal();
}

void FramelessWindow::applyNativeStyle()
{
#ifdef Q_OS_WIN
    if (!m_owner)
        return;

    // 不在 setter 中强制创建原生窗口：对带父窗口的对话框提前 winId() 会让 Qt6
    // 把父窗口的兄弟部件原生化（enforceNativeChildren），模态关闭后残留并截获鼠标。
    // 窗口首次创建时由 WinIdChange/Show 事件统一应用样式。
    // 必须检查 internalWinId 而非 windowHandle：原生句柄销毁后 QWindow 可能仍然存在，
    // 此时调用 winId() 会重建句柄并再次触发兄弟部件原生化。
    if (!m_owner->internalWinId())
        return;

    HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
    if (!hwnd)
        return;

    // 必须在改样式前挂接窗口过程，确保随后的 SWP_FRAMECHANGED 触发的
    // WM_NCCALCSIZE 能被拦截。
    installNativeHook();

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

    // 关闭系统圆角，避免客户区直通窗口矩形时四角内容被裁（Win10 上调用失败，忽略）。
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                          &kDwmcpDoNotRound,
                          static_cast<DWORD>(sizeof(kDwmcpDoNotRound)));

    ensureBaseMargins();
    // 用原生状态而非 Qt 状态判断：SC_RESTORE 之后 Qt 的 WindowStateChange 尚未派发，
    // isMaximized() 会短暂滞后，若据此重算边距会把补偿又贴回刚还原的窗口。
    if (IsZoomed(hwnd) && !m_owner->isFullScreen()) {
        m_maximizedMarginsApplied = false;
        updateMaximizedMargins(true);
    }
#else
    Q_UNUSED(m_owner)
#endif
}

void FramelessWindow::updateMaximizedMargins(bool maximized, unsigned int dpi)
{
#ifdef Q_OS_WIN
    if (!m_owner)
        return;

    // 系统最大化 WS_THICKFRAME 窗口时会把缩放边框（四周各约 8px）推到工作区外，
    // 而 NCCALCSIZE 让客户区等于整个窗口，内容随之越界被裁。
    // 因此：最大化时只补边框（排除 WS_CAPTION，否则标题栏高度也被计入，
    // 顶部会垫出空白条）；非最大化/全屏时撤掉补偿。
    ensureBaseMargins();

    // 宿主可能绕过本类直接改边距（运行时调布局很常见）：把当前值当作新的基线，
    // 否则最大化/还原时会用旧基线覆盖它，表现为"边距设置莫名其妙失效"。
    {
        const QMargins current = m_owner->contentsMargins();
        if (current != m_margins + m_frames) {
            const QMargins adopted = current - m_frames;
            m_margins = QMargins(qMax(0, adopted.left()), qMax(0, adopted.top()),
                                 qMax(0, adopted.right()), qMax(0, adopted.bottom()));
        }
    }

    if (maximized && !m_owner->isFullScreen()) {
        // 用 internalWinId：这里不需要（也不应该）为尚未创建的窗口强建原生句柄。
        HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
        if (!hwnd)
            return;

        // WM_DPICHANGED 已给出新 DPI 时直接用，否则查窗口所在显示器，
        // 保证框架厚度（物理像素）与换算用的缩放因子处于同一 DPI 空间。
        const UINT windowDpi = dpi > 0 ? dpi : dpiOfWindow(hwnd);

        RECT frame = {0, 0, 0, 0};
        const DWORD frameStyle = WS_OVERLAPPEDWINDOW & ~WS_CAPTION;
        AdjustWindowRectExForDpiFn adjustForDpi = resolveAdjustWindowRectExForDpi();
        const BOOL adjusted = (adjustForDpi && windowDpi > 0)
                ? adjustForDpi(&frame, frameStyle, FALSE, 0, windowDpi)
                : AdjustWindowRectEx(&frame, frameStyle, FALSE, 0);
        if (!adjusted)
            return;

        // 系统 DPI 只用于计算物理边框厚度；物理像素换算成 Qt 逻辑像素必须用
        // 窗口实际 DPR——QT_SCALE_FACTOR 或 Qt 5 未开启高 DPI 缩放时，DPR 与
        // 系统 DPI/96 并不相等。老系统无 GetDpiForWindow 且 WM_DPICHANGED 未
        // 给出 DPI 时，帧尺寸来自按 System DPI 计算的 AdjustWindowRectEx，
        // 与窗口实际 DPI 不完全一致，仅作近似。
        const qreal scale = m_owner->devicePixelRatioF();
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

bool FramelessWindow::isListedDragWidget(QWidget *widget) const
{
    for (const QPointer<QWidget> &item : m_dragWidgets) {
        if (item.data() == widget)
            return true;
    }
    return false;
}

bool FramelessWindow::isDragWidget(QWidget *widget) const
{
    if (!widget)
        return false;

    // 显式白名单优先：登记过的控件即使嵌套在交互控件里也参与拖动。
    for (QWidget *current = widget; current; current = current->parentWidget()) {
        if (isListedDragWidget(current))
            return true;
    }

    if (!m_autoDetectDragWidgets)
        return false;

    // 先确认整条祖先链没有交互控件：QLabel 若被放进按钮里，点击仍应交给按钮。
    for (QWidget *current = widget; current; current = current->parentWidget()) {
        if (qobject_cast<QAbstractButton *>(current))
            return false;
    }

    // 自动模式只接管纯展示控件（QLabel），避免标题栏上的自定义交互控件被误判。
    for (QWidget *current = widget; current; current = current->parentWidget()) {
        if (qobject_cast<QLabel *>(current))
            return true;
    }
    return false;
}

bool FramelessWindow::canMaximize() const
{
    // 与 applyNativeStyle() 的 WS_MAXIMIZEBOX 语义保持一致。
    return m_resizable && m_aeroEnabled;
}

bool FramelessWindow::isMaximizeButtonPoint(const QPoint &windowPos) const
{
    QWidget *owner = m_owner.data();
    QWidget *button = m_maximizeButton.data();
    // 按钮不在宿主窗口内时无法用窗口坐标定位（setMaximizeButton 已警告），按未命中处理。
    if (!owner || !button || !button->isVisible() || !button->isEnabled()
            || button->window() != owner) {
        return false;
    }

    return button->rect().contains(button->mapFrom(owner, windowPos));
}

void FramelessWindow::updateMaximizeButtonHover(bool inside)
{
    // 按钮可能已被销毁（QPointer 为空）：此时仍需把状态复位，否则会永久停在
    // 悬停态，且之后换新按钮时首个进入信号会被状态比较吞掉。
    if (!m_maximizeButton)
        inside = false;

    // 只记录指针是否在按钮内：它是"按下后松手算不算点击"的判据。
    // 该区域返回 HTMAXBUTTON 后鼠标消息归系统所有，Qt 侧收不到 Enter/Leave，
    // 因此不发送悬停事件、也不做视觉合成；需要悬停反馈的接入方应监听
    // maximizeButtonHoverChanged 并自绘该按钮。
    if (m_maximizeHovered == inside)
        return;
    m_maximizeHovered = inside;
    emit maximizeButtonHoverChanged(inside);
}

void FramelessWindow::pressMaximizeButton()
{
    m_maximizePressed = true;
    // 调用方已确认指针落在按钮内；即便没有前置 WM_NCMOUSEMOVE 也要建立悬停态，
    // 它是"松手是否算一次点击"的唯一判据。
    updateMaximizeButtonHover(true);
    if (QAbstractButton *button = qobject_cast<QAbstractButton *>(m_maximizeButton.data()))
        button->setDown(true);
}

void FramelessWindow::finishMaximizeButtonPress(const QPoint &windowPos)
{
    m_maximizePressed = false;

    // 以本次消息自带的坐标判定松手位置：中间没有移动消息时也不会沿用旧悬停态。
    updateMaximizeButtonHover(isMaximizeButtonPoint(windowPos));
    releaseMaximizeButton();

#ifdef Q_OS_WIN
    // 捕获是自己加的，必须自己还；否则后续鼠标输入会一直被本窗口截获。
    if (m_owner) {
        HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
        if (hwnd && GetCapture() == hwnd)
            ReleaseCapture();
    }
#endif
}

void FramelessWindow::cancelMaximizeButtonPress()
{
    if (!m_maximizePressed)
        return;

    // 捕获被抢走（Alt+Tab、弹出其它窗口）按取消处理：不算点击，也不留下按下态。
    m_maximizePressed = false;
    if (QAbstractButton *button = qobject_cast<QAbstractButton *>(m_maximizeButton.data()))
        button->setDown(false);
    updateMaximizeButtonHover(false);

#ifdef Q_OS_WIN
    if (m_owner) {
        HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
        if (hwnd && GetCapture() == hwnd)
            ReleaseCapture();
    }
#endif
}

void FramelessWindow::releaseMaximizeButton()
{
    QWidget *target = m_maximizeButton.data();
    if (!target)
        return;

    if (QAbstractButton *button = qobject_cast<QAbstractButton *>(target))
        button->setDown(false);

    // 只有松手时指针仍在按钮内才算点击，与普通按钮语义一致。
    if (!m_maximizeHovered)
        return;

    // 延后一拍执行：在原生消息处理过程中切换窗口状态会与 Qt 的几何/状态同步
    // 竞争，等本次消息处理结束后再触发，行为更稳定。
    if (qobject_cast<QAbstractButton *>(target)) {
        QMetaObject::invokeMethod(target, "click", Qt::QueuedConnection);
    } else {
        // 定时器以按钮为上下文，helper 可能先于按钮销毁：捕获 QPointer 防止悬垂访问。
        QPointer<FramelessWindow> self(this);
        QTimer::singleShot(0, target, [self]() {
            if (self)
                self->toggleMaximized();
        });
    }
}

void FramelessWindow::toggleMaximized()
{
    if (!m_owner || !canMaximize())
        return;

#ifdef Q_OS_WIN
    // 直接用系统命令切换（等价于点击系统标题栏按钮、双击标题栏）：Qt 对无边框
    // 窗口的 showMaximized() 只把几何设为工作区而不置 WS_MAXIMIZE，会丢失
    // Win+Down 还原与贴靠判定；ShowWindow 则只改窗口尺寸，Qt 侧状态不跟随，
    // 最大化/还原字形不会更新。SC_MAXIMIZE / SC_RESTORE 两条路径都正确。
    HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
    if (hwnd) {
        const bool zoomed = IsZoomed(hwnd) != FALSE;
        SendMessageW(hwnd, WM_SYSCOMMAND, zoomed ? SC_RESTORE : SC_MAXIMIZE, 0);
        return;
    }
#endif

    if (m_owner->isMaximized())
        m_owner->showNormal();
    else
        m_owner->showMaximized();
}

bool FramelessWindow::nativeEvent(const QByteArray &eventType, void *message,
                                  NativeEventResult *result)
{
#ifdef Q_OS_WIN
    if (eventType != QByteArrayLiteral("windows_generic_MSG") &&
            eventType != QByteArrayLiteral("windows_dispatcher_MSG"))
        return false;
    if (!message || !result)
        return false;

    MSG *msg = windowsMessage(message);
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
bool FramelessWindow::handleWindowsMessage(void *message, NativeEventResult *result)
{
    if (!m_owner)
        return false;

    MSG *msg = reinterpret_cast<MSG *>(message);

    switch (msg->message) {
    case WM_NCCALCSIZE:
        // 返回 0 且不改写矩形即"客户区等于窗口矩形"，这正是无边框方案要的效果：
        // wParam 为 TRUE 时 lParam 是 NCCALCSIZE_PARAMS（rgrc[0] 进入时即窗口矩形），
        // 为 FALSE 时是 RECT（进入时同样是窗口矩形，退出时按客户区解释）。两种情形
        // 都不能交回默认处理——DefWindowProc 会按边框把矩形内缩约 8px。
        *result = 0;
        return true;

    case WM_NCHITTEST: {
        // 用消息自带坐标而非 QCursor::pos()：触摸/笔输入时鼠标位置不反映
        // 实际触点，会导致命中测试错乱；GET_X_LPARAM 对多显示器负坐标同样正确。
        // lParam 是屏幕物理像素，统一换算为窗口客户区的逻辑像素后再做命中。
        const QPoint localPos = qtLocalPos(msg->hwnd, m_owner, msg->lParam);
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

        // 最大化按钮优先于标题栏判定：命中时交给系统，Win11 悬停即弹出贴靠布局。
        // 关闭可缩放或 Aero 后窗口不具备最大化语义，按普通客户区处理。
        if (canMaximize() && isMaximizeButtonPoint(localPos)) {
            *result = HTMAXBUTTON;
            return true;
        }

        QWidget *titleBar = m_titleBar.data();
        // 隐藏的标题栏不参与命中：其 geometry 仍在原位，不能吞掉内容区的点击。
        // 不在宿主窗口内的标题栏无法用窗口坐标定位（setTitleBar 已警告），按未命中处理。
        if (!titleBar || !titleBar->isVisible() || titleBar->window() != m_owner.data())
            return false;

        const QPoint titleBarPos = titleBar->mapFrom(m_owner.data(), localPos);
        if (!titleBar->rect().contains(titleBarPos))
            return false;

        QWidget *child = titleBar->childAt(titleBarPos);
        if (!child || isDragWidget(child)) {
            *result = HTCAPTION;
            return true;
        }
        return false;
    }

    case WM_NCMOUSEMOVE:
        // 标题栏属于非客户区，鼠标移动不经过 Qt，悬停态需在此合成。
        // 系统只在显式登记 TrackMouseEvent 后才投递 WM_NCMOUSELEAVE；
        // 不登记的话指针直接移出窗口时收不到离开消息，高亮会残留。
        if (!m_ncMouseTracked) {
            TRACKMOUSEEVENT tracking = {};
            tracking.cbSize = static_cast<DWORD>(sizeof(tracking));
            tracking.dwFlags = TME_NONCLIENT | TME_LEAVE;
            tracking.hwndTrack = msg->hwnd;
            m_ncMouseTracked = TrackMouseEvent(&tracking) != FALSE;
        }
        updateMaximizeButtonHover(isMaximizeButtonPoint(
                                      qtLocalPos(msg->hwnd, m_owner, msg->lParam)));
        return false;

    case WM_MOUSEMOVE:
        // 按住最大化按钮期间窗口持有捕获，系统把鼠标消息按客户区投递，
        // 需要继续跟踪指针是否回到按钮内，松手时才知道该不该算一次点击。
        if (m_maximizePressed) {
            updateMaximizeButtonHover(isMaximizeButtonPoint(
                                          qtLocalPosFromClient(m_owner, msg->lParam)));
            return false;
        }
        // 指针可能从非客户区按钮移入客户区，顺带清除残留的悬停态。
        updateMaximizeButtonHover(false);
        return false;

    case WM_NCMOUSELEAVE:
        // 登记随离开消息失效，下次进入非客户区时重新登记。
        m_ncMouseTracked = false;
        updateMaximizeButtonHover(false);
        return false;

    case WM_NCLBUTTONDOWN:
        if (msg->wParam == HTMAXBUTTON &&
                isMaximizeButtonPoint(qtLocalPos(msg->hwnd, m_owner, msg->lParam))) {
            // 吞掉消息：否则系统还会走一遍非客户区按钮的默认处理，与 click() 重复。
            // 但默认处理同时负责建立鼠标捕获，吞掉后必须自己补上。
            pressMaximizeButton();
            SetCapture(msg->hwnd);
            return true;
        }
        return false;

    case WM_NCLBUTTONUP:
        // 双击序列的第二次抬起没有对应的按下（被 WM_NCLBUTTONDBLCLK 取代），
        // 但仍落在按钮上，必须一并吞掉，否则会回到默认的非客户区按钮处理。
        if (msg->wParam == HTMAXBUTTON || m_maximizePressed) {
            if (m_maximizePressed)
                finishMaximizeButtonPress(qtLocalPos(msg->hwnd, m_owner, msg->lParam));
            return true;
        }
        return false;

    case WM_LBUTTONUP:
        // 捕获后抬起会按客户区消息投递，两种消息入口都要接，否则指针在窗口内
        // 松手时会漏掉点击。
        if (m_maximizePressed) {
            finishMaximizeButtonPress(qtLocalPosFromClient(m_owner, msg->lParam));
            return true;
        }
        return false;

    case WM_CAPTURECHANGED:
        // 捕获被系统或其它窗口抢走（Alt+Tab、弹窗抢焦点）：按取消处理，不算点击。
        cancelMaximizeButtonPress();
        return false;

    case WM_NCLBUTTONDBLCLK:
        // 双击由 click() 单次处理即可，屏蔽系统的二次默认行为。
        if (msg->wParam == HTMAXBUTTON)
            return true;
        return false;

    case WM_SIZE:
        if (msg->wParam == SIZE_MAXIMIZED)
            updateMaximizedMargins(true);
        else if (msg->wParam == SIZE_RESTORED)
            updateMaximizedMargins(false);
        return false;

    case WM_DPICHANGED:
        // HIWORD 为 Y 轴 DPI、LOWORD 为 X 轴 DPI；常规显示器两者相同，取其一即可。
        if (m_owner->isMaximized() && !m_owner->isFullScreen()) {
            m_maximizedMarginsApplied = false;
            updateMaximizedMargins(true, HIWORD(msg->wParam));
            // 本消息先于 Qt 的窗口过程处理，此刻 devicePixelRatioF() 还是旧值；
            // 等 Qt 更新 DPR 与窗口几何后，再按新缩放重算一次边距。
            QTimer::singleShot(0, this, [this]() {
                if (m_owner && m_owner->isMaximized() && !m_owner->isFullScreen())
                    updateMaximizedMargins(true);
            });
        }
        return false;

    default:
        return false;
    }
}
#endif

void FramelessWindow::handleWindowStateChange()
{
    if (!m_owner)
        return;

    // 最大化/还原/最小化会改变按钮相对指针的位置，而该区域由系统接管、Qt 收不到
    // Enter/Leave；不主动作废的话，点完最大化按钮后高亮会残留到下一次鼠标移动。
    updateMaximizeButtonHover(false);

    if (!m_owner->isFullScreen())
        return;

    // 全屏时客户区等于整屏，不能再叠加最大化补偿，否则内容被内缩。
    ensureBaseMargins();
    m_owner->setContentsMargins(m_margins);
    m_frames = QMargins();
    m_maximizedMarginsApplied = false;
}

void FramelessWindow::handleEvent(QEvent *event)
{
    if (!event)
        return;

    switch (event->type()) {
    case QEvent::WindowStateChange:
        handleWindowStateChange();
        break;
    case QEvent::WinIdChange:
    case QEvent::Show:
        // QWidget 默认是子部件：显示时仍不是顶层窗口说明漏了 Qt::Window。
        if (event->type() == QEvent::Show && !m_windowFlagWarned && m_owner
                && !m_owner->isWindow()) {
            m_windowFlagWarned = true;
            qWarning("winframeless: owner 不是顶层窗口。QWidget 派生宿主需添加 "
                     "Qt::Window 标志，否则无边框效果不会生效。");
        }
        // Qt 重建原生窗口后自定义样式位与 WS_MAXIMIZEBOX 会丢失，重新应用一次。
        apply();
        break;
    default:
        break;
    }
}

bool FramelessWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_owner.data())
        handleEvent(event);
    return QObject::eventFilter(watched, event);
}

#ifdef Q_OS_WIN

struct NativeHook
{
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message,
                                      WPARAM wParam, LPARAM lParam);
};

LRESULT CALLBACK NativeHook::windowProc(HWND hwnd, UINT message,
                                                       WPARAM wParam, LPARAM lParam)
{
    FramelessWindow *self = static_cast<FramelessWindow *>(
            GetPropW(hwnd, L"WinFrameless.Instance"));
    if (!self)
        return DefWindowProcW(hwnd, message, wParam, lParam);

    MSG msg;
    msg.hwnd = hwnd;
    msg.message = message;
    msg.wParam = wParam;
    msg.lParam = lParam;
    msg.time = 0;
    msg.pt.x = 0;
    msg.pt.y = 0;

    FramelessWindow::NativeEventResult result = 0;
    if (self->handleWindowsMessage(&msg, &result))
        return static_cast<LRESULT>(result);

    // 旧过程可能取不到（见 installNativeHook 的自调用防护），此时退回默认过程。
    if (self->m_oldWndProc) {
        return CallWindowProcW(reinterpret_cast<WNDPROC>(self->m_oldWndProc),
                               hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void FramelessWindow::installNativeHook()
{
    if (!m_owner)
        return;

    HWND hwnd = reinterpret_cast<HWND>(m_owner->internalWinId());
    if (!hwnd)
        return;

    // 一个窗口只允许一个 helper 接管：属性已被别的实例占用时再挂接，会让两个
    // 窗口过程互相回调形成死循环，这里直接放弃并保持原状。
    void *const existing = GetPropW(hwnd, L"WinFrameless.Instance");
    if (existing && existing != static_cast<void *>(this)) {
        qWarning("FramelessWindow::installNativeHook: 该窗口已被另一个 "
                 "FramelessWindow 接管，本次挂接被忽略。");
        return;
    }

    // 同一句柄且窗口过程仍是我们的钩子时无需重复安装；
    // 若 Qt 重建了窗口过程，则重新挂接并把当前过程记为新的旧过程。
    const LONG_PTR currentProc = GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
    if (m_hookHwnd == hwnd
            && currentProc == reinterpret_cast<LONG_PTR>(&NativeHook::windowProc))
        return;

    // WinIdChange 后旧句柄已经销毁，直接在新句柄上重新挂接。
    m_hookHwnd = hwnd;
    m_oldWndProc = nullptr;
    // 旧句柄上的 TrackMouseEvent 登记已随窗口销毁失效。
    m_ncMouseTracked = false;
    SetPropW(hwnd, L"WinFrameless.Instance", this);

    const LONG_PTR oldProc = SetWindowLongPtrW(
                hwnd, GWLP_WNDPROC,
                reinterpret_cast<LONG_PTR>(&NativeHook::windowProc));
    if (!oldProc) {
        RemovePropW(hwnd, L"WinFrameless.Instance");
        m_hookHwnd = nullptr;
        return;
    }

    if (oldProc == reinterpret_cast<LONG_PTR>(&NativeHook::windowProc)) {
        // 取回的"旧过程"就是自己：真正的旧过程已无从得知（属性曾丢失后重装）。
        // 记成旧过程会让 windowProc 调用自身造成无限递归，故留空由默认过程兜底；
        // 属性保留，消息仍能路由到本实例。
        return;
    }

    m_oldWndProc = reinterpret_cast<void *>(oldProc);
}

void FramelessWindow::uninstallNativeHook()
{
    HWND hwnd = reinterpret_cast<HWND>(m_hookHwnd);
    void *oldProc = m_oldWndProc;
    m_hookHwnd = nullptr;
    m_oldWndProc = nullptr;
    if (!hwnd || !IsWindow(hwnd))
        return;

    // 属性无条件移除：即便旧过程已不可知（见 installNativeHook 的自调用防护），
    // 也不能把 this 留在窗口上——helper 销毁后窗口过程会拿到悬空指针。
    RemovePropW(hwnd, L"WinFrameless.Instance");
    if (oldProc)
        SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oldProc));
}

#endif // Q_OS_WIN

} // namespace winframeless

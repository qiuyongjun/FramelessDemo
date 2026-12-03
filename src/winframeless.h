#ifndef WINFRAMELESS_H
#define WINFRAMELESS_H

#include "winframeless_export.h"

#include <QByteArray>
#include <QList>
#include <QMargins>
#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QtGlobal>

class QEvent;
class QWidget;

// 版本号以本头文件为单一出处：CMake 在配置阶段解析这三个宏生成包版本，
// 避免 CMakeLists 与头文件各写一份导致漂移。
#define WINFRAMELESS_VERSION_MAJOR 1
#define WINFRAMELESS_VERSION_MINOR 4
#define WINFRAMELESS_VERSION_PATCH 0
#define WINFRAMELESS_VERSION_STR "1.4.0"

// 供接入方做编译期分支：#if WINFRAMELESS_VERSION >= WINFRAMELESS_VERSION_CHECK(1, 1, 0)
#define WINFRAMELESS_VERSION_CHECK(major, minor, patch) \
    ((major) * 10000 + (minor) * 100 + (patch))
#define WINFRAMELESS_VERSION \
    WINFRAMELESS_VERSION_CHECK(WINFRAMELESS_VERSION_MAJOR, \
                               WINFRAMELESS_VERSION_MINOR, \
                               WINFRAMELESS_VERSION_PATCH)

namespace winframeless {

struct NativeHook;

// 统一处理 Windows 无边框窗口的样式、命中测试和最大化边距。
// 构造时自动安装事件过滤器，并在原生窗口创建后挂接窗口过程，接入方无需覆写
// nativeEvent()/event()；原生样式在窗口首次创建（Show/WinIdChange）时应用。
// 生命周期约定：构造时即以 owner 为 QObject 父对象，owner 销毁时会一并清理。
// 不要把它创建为可能晚于 owner 销毁的栈/局部对象——owner 析构会把子对象 delete 掉；
// 推荐作为 owner 的成员（天然先于 owner 析构），或用 install() 让 owner 持有。
class WINFRAMELESS_EXPORT FramelessWindow final : public QObject
{
    Q_OBJECT

public:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    typedef qintptr NativeEventResult;
#else
    typedef long NativeEventResult;
#endif

    explicit FramelessWindow(QWidget *owner);
    ~FramelessWindow() override;

    // 当前平台是否支持无边框增强（仅 Windows 生效）。
    static bool isSupported();

    // 便捷入口：把 window 变成无边框顶层窗口，并返回由 window 持有的实例。
    // 必须在 window->show() 之前调用；重复调用返回同一个实例。
    // 窗口已显示时不做任何修改：已正确接入（存在实例且带无边框标志）则复用该实例，
    // 否则输出警告并返回 nullptr（改标志会重建原生窗口）。
    // 与"作为成员"二选一：成员写法要求本对象先于 owner 析构。
    // 非 Windows 平台仍会设置无边框标志，但没有原生拖动、缩放与阴影；
    // 需要原生行为时先用 isSupported() 判断。返回值不应忽略，故标记 Q_REQUIRED_RESULT。
    Q_REQUIRED_RESULT static FramelessWindow *install(QWidget *window);

    // 注册调用方提供的标题栏控件，库不会创建 UI。titleBar 必须是宿主窗口内的
    // QWidget，其空白区域与 QLabel 会成为拖动/双击最大化区域，通常放在窗口顶部。
    // 若标题栏是 winframeless::TitleBar，会自动接管它的最大化按钮与悬停反馈；
    // 普通标题栏保留手动 setMaximizeButton() 设置的按钮。
    void attach(QWidget *titleBar);

    // 显式指定最大化按钮；maximizeButton 传 nullptr 表示清除已设置的按钮。
    // 按钮建议放在标题栏内；库只要求它是宿主窗口内的控件。
    // 按钮的点击语义见 setMaximizeButton()：QAbstractButton 需自行连接 clicked。
    void attach(QWidget *titleBar, QWidget *maximizeButton);

    // 设置是否可以通过鼠标调整窗口大小。
    // 关闭后窗口同时失去最大化语义；若此时正处于最大化，会先走系统语义还原，
    // 避免窗口停在一个无法再用最大化按钮退出的状态。
    void setResizable(bool resizable);
    bool isResizable() const { return m_resizable; }

    // 设置窗口边缘命中区域宽度，单位为 Qt 逻辑像素。
    void setResizeBorderWidth(int width);
    int resizeBorderWidth() const { return m_borderWidth; }

    // 设置标题栏区域；标题栏上的交互控件默认不参与拖动。
    // 更换标题栏会清空已登记的拖动控件（旧白名单对新标题栏无意义）。
    void setTitleBar(QWidget *titleBar);
    QWidget *titleBar() const;

    // 将指定控件及其子控件加入可拖动区域。
    // 仅对标题栏范围内的控件生效；标题栏之外的控件不会参与命中测试。
    void addDragWidget(QWidget *widget);

    // 自动把标题栏中的纯展示控件（QLabel）视为拖动区，交互控件（按钮等）保持可点击。
    // 默认开启；需要完全手动控制命中区域时可关闭。
    void setAutoDetectDragWidgets(bool enabled);
    bool autoDetectDragWidgets() const { return m_autoDetectDragWidgets; }

    // 设置最大化/还原按钮：命中该控件时返回 HTMAXBUTTON，从而获得 Win11 的
    // 贴靠布局（悬停弹出的 Snap Layouts）与系统级按钮语义。
    // 由于系统不再把该区域当作客户区，Qt 收不到鼠标事件，本类会代为处理：
    // 按下/松开发给控件的 setDown()，松开时调用 click()（控件非 QAbstractButton
    // 时直接切换窗口最大化状态）。QAbstractButton 的 clicked 需接入方自行连接到
    // toggleMaximized()，本类不会代为切换。传入 nullptr 取消。
    // 关闭可缩放或 Aero 后窗口不再具备最大化语义，该按钮也不再返回 HTMAXBUTTON。
    void setMaximizeButton(QWidget *button);
    QWidget *maximizeButton() const;

    // 在最大化与还原之间切换。Windows 上走系统语义（WM_SYSCOMMAND），与双击
    // 标题栏完全一致；Qt 对无边框窗口的 showMaximized() 只把几何设为工作区而不置
    // WS_MAXIMIZE，会丢失 Win+Down 还原与贴靠判定，故不采用。
    // 窗口不可最大化（可缩放或 Aero 被关闭）时不做任何事。
    void toggleMaximized();

    // 控制系统非客户区和 DWM 阴影。关闭 Aero 会同时移除最大化语义，
    // 若此时正处于最大化，会先还原（与 setResizable(false) 一致）。
    void setAeroEnabled(bool enabled);
    bool isAeroEnabled() const { return m_aeroEnabled; }

    // 立即应用原生样式。通常无需手动调用：Show/WinIdChange 会自动应用，
    // setter 在原生窗口已存在时也会即时重应用；窗口尚无原生句柄时本次调用被跳过。
    void apply();

    // 兼容 QWidget 的边界接口（内部会在自定义边距之外叠加最大化补偿）。
    // 本类以 owner 的 contentsMargins 为基线：setupUi 之后首次应用原生样式时采集。
    // 之后若绕过本类直接改窗口边距，还原时会以当前值为新基线，不会用旧值覆盖；
    // 但仍建议统一走这里的接口，避免最大化状态下的语义歧义。
    void setContentsMargins(const QMargins &margins);
    void setContentsMargins(int left, int top, int right, int bottom);
    QMargins contentsMargins() const;
    QRect contentsRect() const;
    void getContentsMargins(int *left, int *top, int *right, int *bottom) const;

    // 以下三个是内部入口：原生窗口创建后已自动挂接窗口过程，事件过滤器也已自动安装。
    // 保留为公开仅为兼容旧版手动接线；与自动接管同时调用会重复处理，请勿再使用。
    // 处理平台原生消息；未处理的消息交由 QWidget 派发。
    bool nativeEvent(const QByteArray &eventType, void *message,
                     NativeEventResult *result);

    // 窗口状态变化（QEvent::WindowStateChange）时调用，进入全屏会清除最大化补偿。
    void handleWindowStateChange();

    // 窗口事件入口：WindowStateChange 清理全屏补偿；WinIdChange/Show 时重应用原生样式，
    // 因为 Qt 重建原生窗口后自定义样式位会丢失。
    void handleEvent(QEvent *event);

signals:
    // 最大化按钮的悬停状态变化。该区域由系统接管，Qt 收不到 Enter/Leave，
    // 需要悬停视觉反馈的接入方可通过此信号自绘按钮。
    void maximizeButtonHoverChanged(bool hovered);

private:
    Q_DISABLE_COPY(FramelessWindow)

    bool eventFilter(QObject *watched, QEvent *event) override;

    void syncMaximizeButtonHint();
    // 标题栏是 TitleBar 时接线：最大化按钮、悬停信号、maximizeRequested。
    void wireTitleBar(QWidget *titleBar);
    // 把"当前窗口能否最大化"同步给 TitleBar，避免留下一个点不动的按钮。
    void syncTitleBarMaximizeState();
    // 最大化语义被关闭时把窗口从最大化状态还原，供 setResizable/setAeroEnabled 调用。
    void restoreIfCannotMaximize();
    void applyNativeStyle();
    // 惰性采集宿主的内容边距基线：构造函数早于 setupUi，此时读到的边距可能
    // 还不是设计器设置的最终值，故首次应用原生样式时再采集。
    void ensureBaseMargins();
    void updateMaximizedMargins(bool maximized, unsigned int dpi = 0);
    bool canMaximize() const;
    bool isDragWidget(QWidget *widget) const;
    bool isListedDragWidget(QWidget *widget) const;

    // 最大化按钮相关：命中判定与悬停状态。
    // 坐标均为宿主窗口客户区的 Qt 逻辑像素（由原生消息坐标换算而来）。
    bool isMaximizeButtonPoint(const QPoint &windowPos) const;
    void updateMaximizeButtonHover(bool inside);
    // 按下后由本类自己持有鼠标捕获：系统默认处理被吞掉后不会再有捕获，
    // 指针移出窗口再松手就会丢掉 WM_NCLBUTTONUP，按钮将停在按下态。
    void pressMaximizeButton();
    void finishMaximizeButtonPress(const QPoint &windowPos);
    void cancelMaximizeButtonPress();
    void releaseMaximizeButton();

#ifdef Q_OS_WIN
    friend struct NativeHook;

    bool handleWindowsMessage(void *message, NativeEventResult *result);
    // 挂接/还原宿主窗口的原生窗口过程：Qt 的应用级消息过滤器收不到
    // WM_NCMOUSEMOVE 等非客户区鼠标消息，只能通过窗口过程获取。
    void installNativeHook();
    void uninstallNativeHook();

    void *m_hookHwnd = nullptr;
    void *m_oldWndProc = nullptr;
#endif

    QPointer<QWidget> m_owner;
    QPointer<QWidget> m_titleBar;
    QPointer<QWidget> m_wiredTitleBar;
    QPointer<QWidget> m_maximizeButton;
    QList<QPointer<QWidget> > m_dragWidgets;
    int m_borderWidth;
    bool m_resizable;
    bool m_aeroEnabled;
    bool m_autoDetectDragWidgets;
    bool m_maximizedMarginsApplied;
    bool m_marginsCaptured;
    bool m_maximizeHovered;
    bool m_maximizePressed;
    // 是否已向系统登记非客户区 TrackMouseEvent，用于接收 WM_NCMOUSELEAVE。
    bool m_ncMouseTracked;
    bool m_windowFlagWarned;
    QMargins m_margins;
    QMargins m_frames;
};

} // namespace winframeless

#endif // WINFRAMELESS_H

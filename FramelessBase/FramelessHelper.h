#ifndef FRAMELESSHELPER_H
#define FRAMELESSHELPER_H

#include <QByteArray>
#include <QList>
#include <QMargins>
#include <QPointer>
#include <QRect>
#include <QtGlobal>

class QEvent;
class QWidget;

// 统一处理 Windows 无边框窗口的样式、命中测试和最大化边距。
// 原生样式在窗口首次创建（Show/WinIdChange）时应用，setter 不会强制创建原生窗口。
// 生命周期约定：owner 必须晚于 helper 销毁，推荐将 helper 作为 owner 的成员。
class FramelessHelper final
{
public:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    typedef qintptr NativeEventResult;
#else
    typedef long NativeEventResult;
#endif

    explicit FramelessHelper(QWidget *owner);

    // 设置是否可以通过鼠标调整窗口大小。
    void setResizable(bool resizable);
    bool isResizable() const { return m_resizable; }

    // 设置窗口边缘命中区域宽度，单位为 Qt 逻辑像素。
    void setResizeBorderWidth(int width);

    // 设置标题栏区域；标题栏上的交互控件默认不参与拖动。
    // 更换标题栏会清空已登记的拖动控件（旧白名单对新标题栏无意义）。
    void setTitleBar(QWidget *titleBar);

    // 将指定控件及其子控件加入可拖动区域。
    void addDragWidget(QWidget *widget);

    // 控制系统非客户区和 DWM 阴影。
    void setAeroEnabled(bool enabled);
    bool isAeroEnabled() const { return m_aeroEnabled; }

    // 立即应用原生样式。通常无需手动调用：Show/WinIdChange 会自动应用，
    // setter 在原生窗口已存在时也会即时重应用；窗口尚无原生句柄时本次调用被跳过。
    void apply();

    // 兼容 QWidget 的边界接口（内部会在自定义边距之外叠加最大化补偿）。
    // 注意：helper 独占管理 owner 的 contentsMargins（基线在首次应用原生样式时
    // 从宿主采集，即 setupUi 之后），勿绕过 helper 直接改窗口边距，否则最大化/
    // 还原时会被基线覆盖。
    void setContentsMargins(const QMargins &margins);
    void setContentsMargins(int left, int top, int right, int bottom);
    QMargins contentsMargins() const;
    QRect contentsRect() const;
    void getContentsMargins(int *left, int *top, int *right, int *bottom) const;

    // 处理平台原生消息；未处理的消息交由 QWidget 派发。
    bool nativeEvent(const QByteArray &eventType, void *message,
                     NativeEventResult *result);

    // 窗口状态变化（QEvent::WindowStateChange）时调用，进入全屏会清除最大化补偿。
    void handleWindowStateChange();

    // 窗口事件入口：WindowStateChange 清理全屏补偿；WinIdChange/Show 时重应用原生样式，
    // 因为 Qt 重建原生窗口后自定义样式位会丢失。
    void handleEvent(QEvent *event);

private:
    Q_DISABLE_COPY(FramelessHelper)

    void syncMaximizeButtonHint();
    void applyNativeStyle();
    // 惰性采集宿主的内容边距基线：构造函数早于 setupUi，此时读到的边距可能
    // 还不是设计器设置的最终值，故首次应用原生样式时再采集。
    void ensureBaseMargins();
    void updateMaximizedMargins(bool maximized, unsigned int dpi = 0);
    bool isDragWidget(QWidget *widget) const;

#ifdef Q_OS_WIN
    bool handleWindowsMessage(void *message, NativeEventResult *result);
#endif

    QWidget *m_owner;
    QPointer<QWidget> m_titleBar;
    QList<QPointer<QWidget> > m_dragWidgets;
    int m_borderWidth;
    bool m_resizable;
    bool m_aeroEnabled;
    bool m_maximizedMarginsApplied;
    bool m_marginsCaptured;
    QMargins m_margins;
    QMargins m_frames;
};

#endif // FRAMELESSHELPER_H

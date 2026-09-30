#ifndef FRAMELESSHELPER_H
#define FRAMELESSHELPER_H

#include <QByteArray>
#include <QList>
#include <QMargins>
#include <QPointer>
#include <QRect>
#include <QtGlobal>

class QWidget;

// 统一处理 Windows 无边框窗口的样式、命中测试和最大化边距。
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
    void setTitleBar(QWidget *titleBar);

    // 将指定控件及其子控件加入可拖动区域。
    void addDragWidget(QWidget *widget);

    // 控制系统非客户区和 DWM 阴影。
    void setAeroEnabled(bool enabled);
    bool isAeroEnabled() const { return m_aeroEnabled; }

    // 首次应用原生样式:在 owner 设置完 windowFlags 后调用一次。
    // setter 内部会自动重应用,故仅在构造阶段需要显式调用。
    void apply();

    // 兼容 QWidget 的边界接口（最大化不再需要框架补偿，历史补偿自动清除）。
    void setContentsMargins(const QMargins &margins);
    void setContentsMargins(int left, int top, int right, int bottom);
    QMargins contentsMargins() const;
    QRect contentsRect() const;
    void getContentsMargins(int *left, int *top, int *right, int *bottom) const;

    // 处理平台原生消息；未处理的消息交由 QWidget 派发。
    bool nativeEvent(const QByteArray &eventType, void *message,
                     NativeEventResult *result);

    // 进入全屏前清除最大化状态下的布局补偿。
    void prepareForFullScreen();

private:
    Q_DISABLE_COPY(FramelessHelper)

    void syncMaximizeButtonHint();
    void applyNativeStyle();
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
    QMargins m_margins;
    QMargins m_frames;
};

#endif // FRAMELESSHELPER_H

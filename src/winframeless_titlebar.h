#ifndef WINFRAMELESS_TITLEBAR_H
#define WINFRAMELESS_TITLEBAR_H

#include "winframeless_export.h"

#include <QIcon>
#include <QPointer>
#include <QString>
#include <QWidget>

class QLabel;

namespace winframeless {

class TitleBarButton;
class TitleBarLabel;

// 开箱可用的标题栏：图标、标题、最小化/最大化/关闭三键，配合 FramelessWindow 使用。
//
//   auto *bar = new TitleBar(window);
//   bar->setTitle("My App");
//   helper->attach(bar);          // 自动接管最大化按钮与悬停
//
// 标题文字与图标区域可拖动（QLabel 由 FramelessWindow 自动识别），按钮保持可点击；
// 最大化按钮命中时返回 HTMAXBUTTON，因此 Win11 贴靠布局照常弹出。
// 外观取自 QPalette（Window / WindowText），深色标题栏只需给本控件设置调色板。
class WINFRAMELESS_EXPORT TitleBar final : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    QString title() const;

    // 不显式设置时自动跟随宿主窗口的 windowIcon()；传入空图标恢复自动模式。
    void setIcon(const QIcon &icon);
    QIcon icon() const;

    QWidget *maximizeButton() const;
    QWidget *minimizeButton() const;
    QWidget *closeButton() const;

    // 按需隐藏按钮：固定尺寸的对话框通常只需要关闭键。
    void setMinimizeButtonVisible(bool visible);
    void setMaximizeButtonVisible(bool visible);
    void setCloseButtonVisible(bool visible);

    // 置灰最大化按钮（不接受点击、不画悬停）。窗口不可最大化时由
    // FramelessWindow 自动同步；单独使用本控件时也可手动调用。
    // 注意：经 FramelessWindow::attach() 接管后，setResizable() / setAeroEnabled()
    // 会按窗口状态重新覆盖本值，此时以 helper 为准。
    void setMaximizeEnabled(bool enabled);
    bool isMaximizeEnabled() const;

    // 由 FramelessWindow 驱动：最大化按钮位于非客户区，Qt 收不到 Enter/Leave，
    // 悬停视觉只能靠 helper 的信号转进来。
    void setMaximizeButtonHovered(bool hovered);
    bool isMaximizeButtonHovered() const;

signals:
    // 用户点击最大化/还原按钮。FramelessWindow::attach() 会自动接到
    // toggleMaximized()，单独使用本控件时需要自行处理。
    void maximizeRequested();

protected:
    void showEvent(QShowEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateMaximizeGlyph();
    void updateIconFromWindow();
    // 只负责把图标画到标签上，不改变“自动/显式”来源语义。
    void applyIcon(const QIcon &icon);
    // 把窗口状态过滤器迁移到当前宿主窗口：本控件被重新设置父窗口后仍能同步字形。
    void updateHostFilter();

    QLabel *m_iconLabel;
    TitleBarLabel *m_titleLabel;
    TitleBarButton *m_minButton;
    TitleBarButton *m_maxButton;
    TitleBarButton *m_closeButton;
    QString m_title;
    QIcon m_icon;
    bool m_maximizeHovered;
    // 是否使用显式图标：传空图标后恢复跟随宿主 windowIcon。
    bool m_iconExplicit;
    QPointer<QWidget> m_filterHost;
};

} // namespace winframeless

#endif // WINFRAMELESS_TITLEBAR_H

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "FramelessBase/FramelessHelper.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // 窗口状态变化时同步最大化/还原字形；原生消息与样式由 helper 自动接管。
    bool event(QEvent *event) override;

private slots:
    void onAeroToggled(bool on);
    void onResizableToggled(bool on);
    void onBorderChanged(int width);
    void onMarginChanged(int margin);
    void onPopupClicked();
    void onCloseClicked();
    void toggleMaximized();
    // 最大化按钮在非客户区，Qt 收不到 Enter/Leave，:hover 样式不会生效，
    // 由 helper 的信号驱动动态属性来模拟悬停反馈。
    void onMaximizeButtonHoverChanged(bool hovered);

private:
    // 向日志区追加一行操作记录，便于对照每次接口调用。
    void log(const QString &msg);
    // 最大化/还原字形与提示随窗口状态切换（双击标题栏、Win+Up 也要跟上）。
    void updateMaximizeButtonState();

    Ui::MainWindow *ui;
    FramelessHelper m_helper;
};

#endif // MAINWINDOW_H

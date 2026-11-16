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
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override;
    // 拦截点必须是 event()：Show/WinIdChange 不会派发给 changeEvent，
    // 而原生窗口重建后需在 WinIdChange 时机重应用原生样式。
    bool event(QEvent *event) override;

private slots:
    void onAeroToggled(bool on);
    void onResizableToggled(bool on);
    void onBorderChanged(int width);
    void onMarginChanged(int margin);
    void onPopupClicked();
    void onCloseClicked();
    void toggleMaximized();

private:
    // 向日志区追加一行操作记录，便于对照每次接口调用。
    void log(const QString &msg);
    // 最大化/还原字形与提示随窗口状态切换（双击标题栏、Win+Up 也要跟上）。
    void updateMaximizeButtonState();

    Ui::MainWindow *ui;
    FramelessHelper m_helper;
};

#endif // MAINWINDOW_H

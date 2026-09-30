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
    // showFullScreen 非虚函数，用同名隐藏并在实现里显式调用基类版本。
    void showFullScreen();

private slots:
    void onAeroToggled(bool on);
    void onResizableToggled(bool on);
    void onBorderChanged(int width);
    void onMarginChanged(int margin);
    void onPopupClicked();
    void onCloseClicked();

private:
    // 向日志区追加一行操作记录，便于对照每次接口调用。
    void log(const QString &msg);

    Ui::MainWindow *ui;
    FramelessHelper m_helper;
};

#endif // MAINWINDOW_H

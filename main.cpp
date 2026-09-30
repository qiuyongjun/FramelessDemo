#include "mainwindow.h"
#include "dialog.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 演示面板：交互式展示 FramelessHelper 各项能力。
    MainWindow w;
    w.show();

    // 第二个窗口：演示“关闭 Aero 阴影 + 禁止缩放”的静态组合，
    // 窗口显示前完成样式设置，避免运行时重建原生窗口导致闪烁或状态丢失。
    Dialog d;
    d.setAeroEnabled(false);
    d.setResizable(false);
    d.show();

    return a.exec();
}

#include "mainwindow.h"
#include "dialog.h"
#include "form.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    // Qt6 语义：部件 native 化会连坐同 parent 的兄弟部件（enforceNativeChildren）。
    // 模态对话框构造早期调 winId() 会把主窗口的 centralWidget 也变成 WS_CHILD
    // 原生窗口，模态结束后该窗口残留并截获鼠标路由，导致主窗口无法拖动/缩放。
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);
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

    // 第三个窗口：演示 QWidget 基类同样可通过 FramelessHelper 组合接入。
    Form f;
    f.show();

    return a.exec();
}

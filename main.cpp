#include "mainwindow.h"
#include "dialog.h"
#include "form.h"
#include <QApplication>
#include <QGuiApplication>
#include <QScreen>

// 主窗口居左，两个演示窗口在右侧上下排列，整体居中，避免默认位置完全重叠。
static void arrangeDemoWindows(MainWindow &main, Dialog &dialog, Form &form)
{
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;

    const QRect available = screen->availableGeometry();
    const int gap = 16;
    const int rightWidth = qMax(dialog.width(), form.width());
    const int rightHeight = dialog.height() + gap + form.height();
    const QSize groupSize(main.width() + gap + rightWidth,
                          qMax(main.height(), rightHeight));

    QPoint origin(available.x() + (available.width() - groupSize.width()) / 2,
                  available.y() + (available.height() - groupSize.height()) / 2);
    origin.setX(qBound(available.left(), origin.x(),
                       qMax(available.left(), available.right() + 1 - groupSize.width())));
    origin.setY(qBound(available.top(), origin.y(),
                       qMax(available.top(), available.bottom() + 1 - groupSize.height())));

    main.move(origin);
    dialog.move(origin.x() + main.width() + gap, origin.y());
    form.move(dialog.x(), origin.y() + dialog.height() + gap);
}

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // Qt6 默认启用高 DPI 缩放；Qt5 需显式开启才能正确演示跨 DPI 适配。
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication a(argc, argv);

    // 演示面板：交互式展示 FramelessHelper 各项能力。
    MainWindow w;

    // 第二个窗口：演示“关闭 Aero 阴影 + 禁止缩放”的静态组合，
    // 配置在显示前完成，首次显示时统一应用原生样式。
    Dialog d;
    d.setAeroEnabled(false);
    d.setResizable(false);

    // 第三个窗口：演示 QWidget 基类同样可通过 FramelessHelper 组合接入。
    Form f;

    arrangeDemoWindows(w, d, f);

    w.show();
    d.show();
    f.show();

    return a.exec();
}

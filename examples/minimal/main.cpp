// 最小接入示例：一个窗口、一个现成标题栏，没有 .ui 文件。
// 对应 README「快速开始 → 窗口代码」的两行写法。

#include <winframeless.h>
#include <winframeless_titlebar.h>

#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle(QStringLiteral("WinFrameless minimal"));

    // 两行接入：install 负责窗口标志与生命周期，attach 负责标题栏与三键。
    auto *helper = winframeless::FramelessWindow::install(&window);
    if (!helper)   // 窗口已显示时 install() 会拒绝；示例里在 show() 之前调用，正常不会走到
        return 1;
    auto *titleBar = new winframeless::TitleBar(&window);
    titleBar->setTitle(QStringLiteral("WinFrameless — minimal example"));
    helper->attach(titleBar);

    auto *content = new QLabel(QStringLiteral("Drag the title bar, resize from any edge,\n"
                                              "double-click to maximize."));
    content->setAlignment(Qt::AlignCenter);

    auto *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(titleBar);
    layout->addWidget(content, 1);

    window.resize(520, 320);
    window.show();
    return app.exec();
}

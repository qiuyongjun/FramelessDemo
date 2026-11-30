// QDialog 示例：固定尺寸、只需要关闭键的标题栏。
// 对应 README「现成标题栏」里 setMinimize/MaximizeButtonVisible 的用法。

#include <winframeless.h>
#include <winframeless_titlebar.h>

#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

class SettingsDialog final : public QDialog
{
public:
    explicit SettingsDialog(QWidget *parent = nullptr) : QDialog(parent)
    {
        auto *helper = winframeless::FramelessWindow::install(this);
        if (!helper)   // 窗口已显示时 install() 会拒绝并返回 nullptr
            return;
        // 固定尺寸对话框：不允许缩放，也就不该有最大化语义。
        helper->setResizable(false);

        auto *titleBar = new winframeless::TitleBar(this);
        titleBar->setTitle(QStringLiteral("Settings"));
        titleBar->setMinimizeButtonVisible(false);
        titleBar->setMaximizeButtonVisible(false);
        helper->attach(titleBar);

        auto *hint = new QLabel(
                    QStringLiteral("Fixed-size dialog with a close-only title bar.\n"
                                   "Drag the title bar to move it; edges do not resize."),
                    this);
        hint->setWordWrap(true);

        auto *closeButton = new QPushButton(QStringLiteral("Close"), this);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

        auto *content = new QWidget(this);
        auto *contentLayout = new QVBoxLayout(content);
        contentLayout->setContentsMargins(20, 16, 20, 16);
        contentLayout->addWidget(hint);
        contentLayout->addStretch();
        contentLayout->addWidget(closeButton, 0, Qt::AlignRight);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(titleBar);
        layout->addWidget(content, 1);

        setWindowTitle(QStringLiteral("WinFrameless dialog"));
        setFixedSize(420, 240);
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SettingsDialog dialog;
    // 走 exec()：Close 按钮连的是 accept()，非模态 show() 下 accept 只隐藏窗口，
    // 事件循环不会退出，进程会残留在任务管理器里。
    return dialog.exec();
}

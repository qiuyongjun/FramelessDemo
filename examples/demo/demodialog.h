#ifndef DEMODIALOG_H
#define DEMODIALOG_H

#include <QDialog>

#include <winframeless.h>

namespace Ui {
class DemoDialog;
}

// 子对话框演示：验证 WinFrameless 组合方式在嵌套弹窗中同样生效。
class DemoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DemoDialog(QWidget *parent = nullptr);
    ~DemoDialog();

private:
    Ui::DemoDialog *ui;
    winframeless::FramelessWindow m_helper;
};

#endif // DEMODIALOG_H

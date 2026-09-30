#ifndef DEMODIALOG_H
#define DEMODIALOG_H

#include <QDialog>

#include "FramelessBase/FramelessHelper.h"

namespace Ui {
class DemoDialog;
}

// 子对话框演示：验证 FramelessHelper 组合方式在嵌套弹窗中同样生效。
class DemoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DemoDialog(QWidget *parent = nullptr);
    ~DemoDialog();

protected:
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override;
    void showFullScreen();

private:
    Ui::DemoDialog *ui;
    FramelessHelper m_helper;
};

#endif // DEMODIALOG_H

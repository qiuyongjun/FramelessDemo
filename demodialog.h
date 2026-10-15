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
    // 拦截点必须是 event()：Show/WinIdChange 不会派发给 changeEvent，
    // 而原生窗口重建后需在 WinIdChange 时机重应用原生样式。
    bool event(QEvent *event) override;

private:
    Ui::DemoDialog *ui;
    FramelessHelper m_helper;
};

#endif // DEMODIALOG_H

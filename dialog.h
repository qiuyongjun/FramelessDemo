#ifndef DIALOG_H
#define DIALOG_H

#include <QDialog>

#include "FramelessBase/FramelessHelper.h"

namespace Ui {
class Dialog;
}

class Dialog : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog(QWidget *parent = nullptr);
    ~Dialog();

    // 供外部在 show 前调整窗口行为：转发给 helper 并记录状态，
    // 原生句柄已存在时立即重应用，否则在首次显示时应用。
    void setAeroEnabled(bool enabled);
    void setResizable(bool resizable);

protected:
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override;
    // 拦截点必须是 event()：Show/WinIdChange 不会派发给 changeEvent，
    // 而原生窗口重建后需在 WinIdChange 时机重应用原生样式。
    bool event(QEvent *event) override;

private:
    Ui::Dialog *ui;
    FramelessHelper m_helper;
};

#endif // DIALOG_H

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

    // 供外部在 show 前调整窗口行为，转发给 helper 并即时重应用原生样式。
    void setAeroEnabled(bool enabled);
    void setResizable(bool resizable);

protected:
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override;
    void showFullScreen();

private:
    Ui::Dialog *ui;
    FramelessHelper m_helper;
};

#endif // DIALOG_H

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

private:
    Ui::Dialog *ui;
    FramelessHelper m_helper;
};

#endif // DIALOG_H

#ifndef FORM_H
#define FORM_H

#include <QWidget>

#include "FramelessBase/FramelessHelper.h"

namespace Ui {
class Form;
}

class Form : public QWidget
{
    Q_OBJECT

public:
    explicit Form(QWidget *parent = nullptr);
    ~Form();

protected:
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override;
    // 拦截点必须是 event()：Show/WinIdChange 不会派发给 changeEvent，
    // 而原生窗口重建后需在 WinIdChange 时机重应用原生样式。
    bool event(QEvent *event) override;

private:
    Ui::Form *ui;
    FramelessHelper m_helper;
};

#endif // FORM_H

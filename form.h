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
    void showFullScreen();

private:
    Ui::Form *ui;
    FramelessHelper m_helper;
};

#endif // FORM_H

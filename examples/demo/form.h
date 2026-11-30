#ifndef FORM_H
#define FORM_H

#include <QWidget>

#include <winframeless.h>

namespace Ui {
class Form;
}

class Form : public QWidget
{
    Q_OBJECT

public:
    explicit Form(QWidget *parent = nullptr);
    ~Form();

private:
    Ui::Form *ui;
    winframeless::FramelessWindow m_helper;
};

#endif // FORM_H

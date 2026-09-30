#include "form.h"
#include "ui_form.h"

Form::Form(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Form),
    m_helper(this)
{
    // QWidget 默认是子部件，需显式加 Qt::Window 才能作为独立顶层窗口显示。
    setWindowFlags(windowFlags() | Qt::Window | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.apply();

    ui->setupUi(this);
    m_helper.setTitleBar(ui->label);
}

Form::~Form()
{
    delete ui;
}

bool Form::nativeEvent(const QByteArray &eventType, void *message,
                       FramelessHelper::NativeEventResult *result)
{
    return m_helper.nativeEvent(eventType, message, result);
}

void Form::showFullScreen()
{
    m_helper.prepareForFullScreen();
    QWidget::showFullScreen();
}

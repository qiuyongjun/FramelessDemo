#include "dialog.h"
#include "ui_dialog.h"

Dialog::Dialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog),
    m_helper(this)
{
    setWindowFlags(windowFlags() | Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.setAeroEnabled(true);
    m_helper.apply();

    ui->setupUi(this);
    m_helper.setTitleBar(ui->label);
}

Dialog::~Dialog()
{
    delete ui;
}

void Dialog::setAeroEnabled(bool enabled)
{
    m_helper.setAeroEnabled(enabled);
}

void Dialog::setResizable(bool resizable)
{
    m_helper.setResizable(resizable);
}

bool Dialog::nativeEvent(const QByteArray &eventType, void *message,
                         FramelessHelper::NativeEventResult *result)
{
    return m_helper.nativeEvent(eventType, message, result);
}

void Dialog::showFullScreen()
{
    m_helper.prepareForFullScreen();
    QDialog::showFullScreen();
}

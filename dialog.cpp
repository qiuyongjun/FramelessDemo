#include "dialog.h"
#include "ui_dialog.h"

#include <QEvent>

Dialog::Dialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog),
    m_helper(this)
{
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.setAeroEnabled(true);

    ui->setupUi(this);
    m_helper.setTitleBar(ui->titleBar);
    m_helper.addDragWidget(ui->titleBarLabel);

    connect(ui->btnClose, &QPushButton::clicked, this, &QWidget::close);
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

bool Dialog::event(QEvent *event)
{
    m_helper.handleEvent(event);
    return QDialog::event(event);
}

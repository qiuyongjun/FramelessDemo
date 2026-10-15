#include "demodialog.h"
#include "ui_demodialog.h"

#include <QEvent>

DemoDialog::DemoDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DemoDialog),
    m_helper(this)
{
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.setAeroEnabled(true);

    ui->setupUi(this);

    m_helper.setTitleBar(ui->titleBar);
    m_helper.addDragWidget(ui->titleBarLabel);

    // 两个关闭入口都结束模态循环。
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->btnOk, &QPushButton::clicked, this, &QDialog::accept);
}

DemoDialog::~DemoDialog()
{
    delete ui;
}

bool DemoDialog::nativeEvent(const QByteArray &eventType, void *message,
                             FramelessHelper::NativeEventResult *result)
{
    return m_helper.nativeEvent(eventType, message, result);
}

bool DemoDialog::event(QEvent *event)
{
    m_helper.handleEvent(event);
    return QDialog::event(event);
}

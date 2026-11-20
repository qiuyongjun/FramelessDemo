#include "demodialog.h"
#include "ui_demodialog.h"

DemoDialog::DemoDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DemoDialog),
    m_helper(this)
{
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.setAeroEnabled(true);

    ui->setupUi(this);
    m_helper.attach(ui->titleBar);

    // 两个关闭入口都结束模态循环。
    connect(ui->btnClose, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->btnOk, &QPushButton::clicked, this, &QDialog::accept);
}

DemoDialog::~DemoDialog()
{
    delete ui;
}

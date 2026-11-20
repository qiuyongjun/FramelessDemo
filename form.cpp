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

    ui->setupUi(this);
    m_helper.attach(ui->titleBar);

    connect(ui->btnClose, &QPushButton::clicked, this, &QWidget::close);
}

Form::~Form()
{
    delete ui;
}

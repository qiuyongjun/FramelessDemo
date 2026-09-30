#include "mainwindow.h"
#include "demodialog.h"
#include "ui_mainwindow.h"

#include <QDateTime>

// QStringLiteral 依赖编译器把 u"中文" 直接编为 UTF-16，MSVC2015（cl 19.0）
// 对 UTF-8 BOM 源码 + u"" 前缀有编码缺陷，会生成乱码码点；
// 纯窄字符串配合执行字符集无此问题。统一经 QString::fromUtf8 构造中文字面量。
static QString u8(const char *s)
{
    return QString::fromUtf8(s);
}

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_helper(this)
{
    // 先设无边框标志再应用原生样式，顺序错误会导致 DWM 阴影/命中测试异常。
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    m_helper.setResizable(true);
    m_helper.setAeroEnabled(true);
    m_helper.apply();

    ui->setupUi(this);

    // 标题栏作为命中区域：标题文字参与拖动，关闭按钮不加入拖动白名单，
    // 使按钮能正常接收点击（加入 dragWidget 会被判为 HTCAPTION 而吃掉点击）。
    m_helper.setTitleBar(ui->titleBar);
    m_helper.addDragWidget(ui->titleBarLabel);

    // 控件初值与 helper 默认状态对齐，避免界面与实际状态不一致。
    ui->chkAero->setChecked(true);
    ui->chkResizable->setChecked(true);
    ui->spnBorder->setValue(4);
    ui->spnMargin->setValue(0);

    connect(ui->chkAero, &QCheckBox::toggled, this, &MainWindow::onAeroToggled);
    connect(ui->chkResizable, &QCheckBox::toggled, this, &MainWindow::onResizableToggled);
    connect(ui->spnBorder, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onBorderChanged);
    connect(ui->spnMargin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onMarginChanged);
    connect(ui->btnPopup, &QPushButton::clicked, this, &MainWindow::onPopupClicked);
    connect(ui->btnClose, &QPushButton::clicked, this, &MainWindow::onCloseClicked);

    log(u8("就绪：拖动顶部深色标题栏可移动窗口，点 × 关闭。"));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onAeroToggled(bool on)
{
    m_helper.setAeroEnabled(on);
    log(u8("Aero 阴影：") + (on ? u8("开") : u8("关")));
}

void MainWindow::onResizableToggled(bool on)
{
    m_helper.setResizable(on);
    log(u8("可缩放：") + (on ? u8("开") : u8("关")));
}

void MainWindow::onBorderChanged(int width)
{
    m_helper.setResizeBorderWidth(width);
    log(u8("缩放边距 = %1 px").arg(width));
}

void MainWindow::onMarginChanged(int margin)
{
    m_helper.setContentsMargins(margin, margin, margin, margin);
    log(u8("内容边距 = %1 px").arg(margin));
}

void MainWindow::onPopupClicked()
{
    log(u8("弹出子 Dialog（模态）"));
    DemoDialog dlg(this);
    dlg.exec();
}

void MainWindow::onCloseClicked()
{
    close();
}

void MainWindow::showFullScreen()
{
    m_helper.prepareForFullScreen();
    QMainWindow::showFullScreen();
}

void MainWindow::log(const QString &msg)
{
    const QString stamp = QDateTime::currentDateTime().toString(u8("hh:mm:ss"));
    ui->txtLog->append(u8("[%1] %2").arg(stamp, msg));
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message,
                             FramelessHelper::NativeEventResult *result)
{
    return m_helper.nativeEvent(eventType, message, result);
}

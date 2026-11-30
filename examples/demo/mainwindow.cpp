#include "mainwindow.h"
#include "demodialog.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QEvent>
#include <QStyle>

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

    ui->setupUi(this);

    // 标题栏文字由 QLabel 自动识别为拖动区，按钮保持可点击；
    // 最大化按钮交给 helper 后，Win11 悬停会弹出贴靠布局，点击仍走 btnMax 的 clicked。
    m_helper.attach(ui->titleBar, ui->btnMax);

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
    connect(ui->btnMin, &QPushButton::clicked, this, &QWidget::showMinimized);
    // 最大化按钮在系统接管的非客户区，点击由 helper 转发为 clicked，需自己接系统语义切换。
    connect(ui->btnMax, &QPushButton::clicked, this, &MainWindow::toggleMaximized);
    connect(ui->btnClose, &QPushButton::clicked, this, &MainWindow::onCloseClicked);
    connect(&m_helper, &winframeless::FramelessWindow::maximizeButtonHoverChanged,
            this, &MainWindow::onMaximizeButtonHoverChanged);

    updateMaximizeButtonState();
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

void MainWindow::onMaximizeButtonHoverChanged(bool hovered)
{
    ui->btnMax->setProperty("hovered", hovered);
    // 动态属性变化不会触发样式重算，需显式重新抛光一次。
    ui->btnMax->style()->unpolish(ui->btnMax);
    ui->btnMax->style()->polish(ui->btnMax);
    ui->btnMax->update();
}

void MainWindow::toggleMaximized()
{
    // 交给 helper：内部走系统语义，与双击标题栏的行为保持一致。
    m_helper.toggleMaximized();
}

void MainWindow::updateMaximizeButtonState()
{
    // 用文本字形而非图标资源：演示工程不引入 qrc，避免额外依赖。
    const bool maximized = isMaximized();
    ui->btnMax->setText(maximized ? u8("▣") : u8("□"));
    ui->btnMax->setToolTip(maximized ? u8("还原") : u8("最大化"));
}

bool MainWindow::event(QEvent *event)
{
    // 先取类型再交给基类：基类处理过程中事件对象可能失效，事后再读类型不安全。
    const bool stateChanged = (event->type() == QEvent::WindowStateChange);
    const bool handled = QMainWindow::event(event);
    if (stateChanged)
        updateMaximizeButtonState();
    return handled;
}

void MainWindow::log(const QString &msg)
{
    const QString stamp = QDateTime::currentDateTime().toString(u8("hh:mm:ss"));
    ui->txtLog->append(u8("[%1] %2").arg(stamp, msg));
}

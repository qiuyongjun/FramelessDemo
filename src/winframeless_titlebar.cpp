#include "winframeless_titlebar.h"

#include <QAbstractButton>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>

namespace winframeless {

// 标题文字可能是任意长度：QLabel 自己按宽度截断会硬切，这里改为省略号。
class TitleBarLabel : public QLabel
{
public:
    explicit TitleBarLabel(QWidget *parent) : QLabel(parent) {}

    void setFullText(const QString &text)
    {
        m_fullText = text;
        updateElidedText();
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLabel::resizeEvent(event);
        updateElidedText();
    }

private:
    void updateElidedText()
    {
        QLabel::setText(fontMetrics().elidedText(m_fullText, Qt::ElideRight, width()));
    }

    QString m_fullText;
};

// 自绘的标题栏按钮：46x32 是 Win11 的标题栏按钮尺寸，悬停/按下用调色板推导出的
// 半透明遮罩，深浅色主题都不用额外样式表。关闭键悬停为系统红。
class TitleBarButton : public QAbstractButton
{
public:
    enum Type { Minimize, Maximize, Restore, Close };

    TitleBarButton(Type type, QWidget *parent) : QAbstractButton(parent), m_type(type)
    {
        setFixedSize(46, 32);
        setCursor(Qt::ArrowCursor);
        setFocusPolicy(Qt::NoFocus);
        // 用 Hover 事件而不是 enterEvent：Qt 5 与 Qt 6 的 enterEvent 签名不同。
        setAttribute(Qt::WA_Hover, true);
    }

    void setType(Type type)
    {
        if (m_type == type)
            return;
        m_type = type;
        update();
    }

    // 系统接管最大化按钮区域时 Qt 收不到 Enter/Leave，由 TitleBar 转进来。
    void setHovered(bool hovered)
    {
        if (m_hovered == hovered)
            return;
        m_hovered = hovered;
        update();
    }

protected:
    bool event(QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::HoverEnter:
        case QEvent::HoverLeave:
        case QEvent::HoverMove:
            update();
            break;
        default:
            break;
        }
        return QAbstractButton::event(event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);

        const bool dark = palette().color(QPalette::Window).lightness() < 128;
        const bool hovered = isEnabled() && (m_hovered || underMouse());
        const bool pressed = isEnabled() && isDown();

        QColor background(Qt::transparent);
        if (m_type == Close) {
            if (pressed)
                background = QColor(0xB2, 0x2A, 0x1B);
            else if (hovered)
                background = QColor(0xC4, 0x2B, 0x1C);
        } else if (pressed) {
            background = dark ? QColor(255, 255, 255, 45) : QColor(0, 0, 0, 30);
        } else if (hovered) {
            background = dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 16);
        }

        if (background.alpha() > 0)
            painter.fillRect(rect(), background);

        QColor glyph = palette().color(QPalette::WindowText);
        if (m_type == Close && (hovered || pressed))
            glyph = Qt::white;
        if (!isEnabled())
            glyph.setAlpha(90);
        painter.setPen(QPen(glyph, 1));

        const QPoint center = rect().center();
        const int cx = center.x();
        const int cy = center.y();

        switch (m_type) {
        case Minimize:
            painter.drawLine(cx - 5, cy, cx + 5, cy);
            break;
        case Maximize:
            painter.drawRect(QRect(cx - 5, cy - 5, 10, 10));
            break;
        case Restore:
            painter.drawRect(QRect(cx - 5, cy - 4, 8, 8));
            painter.drawLine(cx - 3, cy - 6, cx + 5, cy - 6);
            painter.drawLine(cx + 5, cy - 6, cx + 5, cy + 2);
            break;
        case Close:
            painter.drawLine(cx - 4, cy - 4, cx + 4, cy + 4);
            painter.drawLine(cx - 4, cy + 4, cx + 4, cy - 4);
            break;
        }
    }

private:
    Type m_type;
    bool m_hovered = false;
};

TitleBar::TitleBar(QWidget *parent) :
    QWidget(parent),
    m_iconLabel(new QLabel(this)),
    m_titleLabel(new TitleBarLabel(this)),
    m_minButton(new TitleBarButton(TitleBarButton::Minimize, this)),
    m_maxButton(new TitleBarButton(TitleBarButton::Maximize, this)),
    m_closeButton(new TitleBarButton(TitleBarButton::Close, this)),
    m_maximizeHovered(false),
    m_iconExplicit(false)
{
    setFixedHeight(32);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setAutoFillBackground(true);
    setFocusPolicy(Qt::NoFocus);

    m_iconLabel->setFixedSize(16, 16);
    m_iconLabel->setScaledContents(true);
    m_iconLabel->hide();

    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_titleLabel->setTextFormat(Qt::PlainText);

    // 走 tr() 让接入方可以用 .ts 翻译；硬编码字符串在中文界面下会被屏读器读成英文。
    m_minButton->setAccessibleName(tr("Minimize"));
    m_maxButton->setAccessibleName(tr("Maximize"));
    m_closeButton->setAccessibleName(tr("Close"));

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 0, 0, 0);
    layout->setSpacing(6);
    layout->addWidget(m_iconLabel);
    layout->addWidget(m_titleLabel, 1);
    layout->addWidget(m_minButton);
    layout->addWidget(m_maxButton);
    layout->addWidget(m_closeButton);

    connect(m_minButton, &QAbstractButton::clicked, this, [this]() {
        if (QWidget *host = window())
            host->showMinimized();
    });
    connect(m_maxButton, &QAbstractButton::clicked, this, &TitleBar::maximizeRequested);
    connect(m_closeButton, &QAbstractButton::clicked, this, [this]() {
        if (QWidget *host = window())
            host->close();
    });
}

void TitleBar::setTitle(const QString &title)
{
    m_title = title;
    m_titleLabel->setFullText(title);
}

QString TitleBar::title() const
{
    return m_title;
}

void TitleBar::setIcon(const QIcon &icon)
{
    // 空图标视为恢复自动跟随，避免"显式清空"变成无法回退的永久状态。
    m_iconExplicit = !icon.isNull();
    m_icon = icon;
    applyIcon(icon);
    if (!m_iconExplicit)
        updateIconFromWindow();
}

void TitleBar::applyIcon(const QIcon &icon)
{
    m_iconLabel->setVisible(!icon.isNull());
    if (icon.isNull())
        m_iconLabel->clear();
    else
        m_iconLabel->setPixmap(icon.pixmap(16, 16));
}

QIcon TitleBar::icon() const
{
    return m_icon;
}

QWidget *TitleBar::maximizeButton() const
{
    return m_maxButton;
}

QWidget *TitleBar::minimizeButton() const
{
    return m_minButton;
}

QWidget *TitleBar::closeButton() const
{
    return m_closeButton;
}

void TitleBar::setMinimizeButtonVisible(bool visible)
{
    m_minButton->setVisible(visible);
}

void TitleBar::setMaximizeButtonVisible(bool visible)
{
    m_maxButton->setVisible(visible);
}

void TitleBar::setCloseButtonVisible(bool visible)
{
    m_closeButton->setVisible(visible);
}

void TitleBar::setMaximizeEnabled(bool enabled)
{
    if (!enabled)
        setMaximizeButtonHovered(false);
    m_maxButton->setEnabled(enabled);
    m_maxButton->update();
}

bool TitleBar::isMaximizeEnabled() const
{
    return m_maxButton->isEnabled();
}

void TitleBar::setMaximizeButtonHovered(bool hovered)
{
    m_maximizeHovered = hovered;
    m_maxButton->setHovered(hovered);
}

bool TitleBar::isMaximizeButtonHovered() const
{
    return m_maximizeHovered;
}

void TitleBar::updateIconFromWindow()
{
    if (m_iconExplicit)
        return;

    // 自动模式：始终以宿主当前图标为准，宿主后续更换图标也能跟上。
    m_icon = window() ? window()->windowIcon() : QIcon();
    applyIcon(m_icon);
}

void TitleBar::updateMaximizeGlyph()
{
    QWidget *host = window();
    const bool maximized = host && host->isMaximized();
    m_maxButton->setType(maximized ? TitleBarButton::Restore : TitleBarButton::Maximize);
}

void TitleBar::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 最大化状态由宿主窗口持有，子控件收不到 WindowStateChange，挂一个过滤器同步字形。
    updateHostFilter();

    updateIconFromWindow();
    updateMaximizeGlyph();
}

bool TitleBar::event(QEvent *event)
{
    // 被放进另一个宿主窗口后，window() 已指向新窗口，旧过滤器不再对应任何状态。
    if (event->type() == QEvent::ParentChange)
        updateHostFilter();
    return QWidget::event(event);
}

void TitleBar::updateHostFilter()
{
    QWidget *host = window();
    if (m_filterHost.data() == host)
        return;

    if (QWidget *previous = m_filterHost.data()) {
        previous->removeEventFilter(this);
        disconnect(previous, &QWidget::windowIconChanged, this,
                   &TitleBar::updateIconFromWindow);
    }
    m_filterHost = host;
    if (host) {
        host->installEventFilter(this);
        // setWindowIcon() 会无条件发出该信号；QEvent::WindowIconChange 在 Windows 上
        // 不会派发到顶层控件，不能作为通知来源。
        connect(host, &QWidget::windowIconChanged, this,
                &TitleBar::updateIconFromWindow);
    }
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == window()) {
        if (event->type() == QEvent::WindowStateChange)
            updateMaximizeGlyph();
        else if (event->type() == QEvent::ApplicationWindowIconChange)
            updateIconFromWindow();   // 应用默认图标变化时 windowIcon() 也会变
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace winframeless

#include "stylepreviewcanvas.h"

#include <QEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>
#include <QVBoxLayout>

class StylePreviewCanvas::BoundsOverlay : public QWidget {
public:
    explicit BoundsOverlay(QWidget* parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }

    void setOverlay(const QColor& color, const QRect& bounds) {
        if (m_color == color && m_bounds == bounds)
            return;
        m_color = color;
        m_bounds = bounds;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (!m_color.isValid() || m_bounds.isEmpty())
            return;

        QPainter painter(this);
        QPen pen(m_color, 1.0, Qt::CustomDashLine);
        pen.setCosmetic(true);
        pen.setDashPattern({4.0, 3.0});
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(m_bounds).adjusted(0.5, 0.5, -0.5, -0.5));
    }

private:
    QColor m_color;
    QRect m_bounds;
};

StylePreviewCanvas::StylePreviewCanvas()
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint)
{
    createLayout();
}

void StylePreviewCanvas::createLayout() {
    setWindowTitle(QStringLiteral("Widget preview"));
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSizeConstraint(QLayout::SetNoConstraint);
    m_boundsOverlay = new BoundsOverlay(this);
}

void StylePreviewCanvas::addPreview(QWidget* preview) {
    if (m_preview)
        m_preview->removeEventFilter(this);

    m_preview = preview;
    if (m_preview) {
        m_layout->addWidget(m_preview, 0, Qt::AlignCenter);
        m_preview->installEventFilter(this);
    }
    updateBoundsOverlay();
}

void StylePreviewCanvas::setBackground(const QColor& color, const QColor& themeColor) {
    if (m_background == color && m_themeBackground == themeColor)
        return;

    m_background = color;
    m_themeBackground = themeColor;
    update();
}

void StylePreviewCanvas::setBoundsOverlay(bool visible, const QColor& color) {
    if (m_boundsVisible == visible && m_boundsColor == color)
        return;

    m_boundsVisible = visible;
    m_boundsColor = color;
    updateBoundsOverlay();
}

bool StylePreviewCanvas::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_preview) {
        switch (event->type()) {
            case QEvent::Move:
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::Hide:
                updateBoundsOverlay();
                break;
            case QEvent::Destroy:
                m_preview = nullptr;
                updateBoundsOverlay();
                break;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void StylePreviewCanvas::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateBoundsOverlay();
}

void StylePreviewCanvas::updateBoundsOverlay() {
    if (!m_boundsOverlay)
        return;

    m_boundsOverlay->setGeometry(rect());
    const bool active = m_boundsVisible && m_boundsColor.isValid()
        && m_preview && m_preview->isVisible() && !m_preview->geometry().isEmpty();
    m_boundsOverlay->setOverlay(m_boundsColor, active ? m_preview->geometry() : QRect());
    m_boundsOverlay->setVisible(active);
    if (active)
        m_boundsOverlay->raise();
}

void StylePreviewCanvas::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    const QRect dirty = event->rect();
    if (m_background.isValid() && m_background.alpha() == 255) {
        painter.fillRect(QRectF(dirty), m_background);
        return;
    }

    QColor base = m_themeBackground.isValid() ? m_themeBackground : palette().color(QPalette::Window);
    base.setAlpha(255);
    painter.fillRect(QRectF(dirty), base);

    constexpr int tileSize = 12;
    const QColor alternate = base.lightness() < 128 ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 20);
    const int firstColumn = dirty.left() / tileSize;
    const int lastColumn = dirty.right() / tileSize;
    const int lastRow = dirty.bottom() / tileSize;
    for (int row = dirty.top() / tileSize; row <= lastRow; ++row) {
        for (int column = firstColumn + (row + firstColumn) % 2; column <= lastColumn; column += 2)
            painter.fillRect(QRectF(column * tileSize, row * tileSize, tileSize, tileSize), alternate);
    }

    if (m_background.isValid())
        painter.fillRect(QRectF(dirty), m_background);
}

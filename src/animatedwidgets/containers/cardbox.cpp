#include "animatedwidgets/containers/cardbox.h"

#include "animatedwidgets/style/surfaceeffect.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QLayout>
#include <QPainter>

#include <memory>

namespace animatedwidgets {

struct CardBox::Private {
    explicit Private(CardBox* owner)
        : m_surfaceEffect(std::make_unique<SurfaceEffect>(owner))
    {
    }

    SurfaceFill m_backgroundFill = SurfaceFill::solid(Qt::white);
    SurfaceFillPainter::Cache m_fillCache;
    std::unique_ptr<SurfaceEffect> m_surfaceEffect;
    QColor m_borderColor = QColor(QStringLiteral("#e2e6ec"));
    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 12;
    int m_contentPadding = 16;
};

CardBox::CardBox(QWidget* parent)
    : ShadowWidget(parent)
    , d(new Private(this))
{
    setAutoExpandShadowSize(false);
    setAutoAdjustShadowPosition(false);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    ShadowWidget::shadowCornerRadius = d->m_cornerRadius;
    ShadowWidget::setShadowColor(QColor(15, 23, 42, 36));
    ShadowWidget::setShadowRadius(14);
    ShadowWidget::setShadowOffset(QPoint(0, 4));
    updateShadowLayoutMargins();
}

CardBox::~CardBox() = default;

QString CardBox::backgroundColor() const {
    return d->m_backgroundFill.toCssString();
}

QColor CardBox::backgroundColorValue() const {
    return d->m_backgroundFill.type() == SurfaceFill::Type::Solid ? d->m_backgroundFill.solidColor() : QColor();
}

void CardBox::setBackgroundColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setBackgroundFill(fill);
}

void CardBox::setBackgroundColor(const QColor& color) {
    setBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill CardBox::backgroundFill() const {
    return d->m_backgroundFill;
}

void CardBox::setBackgroundFill(const SurfaceFill& fill) {
    if (d->m_backgroundFill == fill)
        return;
    d->m_backgroundFill = fill;
    d->m_fillCache.clear();
    update();
}

QColor CardBox::borderColor() const {
    return d->m_borderColor;
}

void CardBox::setBorderColor(const QColor& color) {
    if (d->m_borderColor == color)
        return;
    d->m_borderColor = color;
    update();
}

int CardBox::borderWidth() const {
    return d->m_borderWidth;
}

void CardBox::setBorderWidth(int width) {
    const int bounded = qMax(0, width);
    if (d->m_borderWidth == bounded)
        return;
    d->m_borderWidth = bounded;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

bool CardBox::isBorderVisible() const {
    return d->m_borderVisible;
}

void CardBox::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

int CardBox::cornerRadius() const {
    return d->m_cornerRadius;
}

void CardBox::setCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (d->m_cornerRadius == bounded)
        return;
    d->m_cornerRadius = bounded;
    ShadowWidget::shadowCornerRadius = bounded;
    ShadowWidget::shadowImage = QImage();
    update();
}

int CardBox::contentPadding() const {
    return d->m_contentPadding;
}

void CardBox::setContentPadding(int padding) {
    const int bounded = qMax(0, padding);
    if (d->m_contentPadding == bounded)
        return;
    d->m_contentPadding = bounded;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

QColor CardBox::shadowColor() const {
    return ShadowWidget::shadowColor;
}

void CardBox::setShadowColor(const QColor& color) {
    ShadowWidget::setShadowColor(color);
}

int CardBox::shadowRadius() const {
    return ShadowWidget::shadowRadius;
}

void CardBox::setShadowRadius(int radius) {
    ShadowWidget::setShadowRadius(radius);
    updateGeometry();
}

int CardBox::shadowOffsetX() const {
    return shadowOffset().x();
}

void CardBox::setShadowOffsetX(int x) {
    setShadowOffset(QPoint(x, shadowOffset().y()));
}

int CardBox::shadowOffsetY() const {
    return shadowOffset().y();
}

void CardBox::setShadowOffsetY(int y) {
    setShadowOffset(QPoint(shadowOffset().x(), y));
}

SurfaceEffectStyle CardBox::surfaceEffectStyle() const {
    return d->m_surfaceEffect->effectStyle();
}

void CardBox::setSurfaceEffectStyle(const SurfaceEffectStyle& style) {
    d->m_surfaceEffect->setEffectStyle(style);
}

bool CardBox::isSheenEnabled() const {
    return d->m_surfaceEffect->isSheenEnabled();
}

void CardBox::setSheenEnabled(bool enabled) {
    d->m_surfaceEffect->setSheenEnabled(enabled);
}

SurfaceEffectStyle::SheenTrigger CardBox::sheenTrigger() const {
    return d->m_surfaceEffect->sheenTrigger();
}

void CardBox::setSheenTrigger(SurfaceEffectStyle::SheenTrigger trigger) {
    d->m_surfaceEffect->setSheenTrigger(trigger);
}

QColor CardBox::sheenColor() const {
    return d->m_surfaceEffect->sheenColor();
}

void CardBox::setSheenColor(const QColor& color) {
    d->m_surfaceEffect->setSheenColor(color);
}

double CardBox::sheenAngle() const {
    return d->m_surfaceEffect->sheenAngle();
}

void CardBox::setSheenAngle(double degrees) {
    d->m_surfaceEffect->setSheenAngle(degrees);
}

double CardBox::sheenWidth() const {
    return d->m_surfaceEffect->sheenWidth();
}

void CardBox::setSheenWidth(double normalizedWidth) {
    d->m_surfaceEffect->setSheenWidth(normalizedWidth);
}

int CardBox::sheenDuration() const {
    return d->m_surfaceEffect->sheenDuration();
}

void CardBox::setSheenDuration(int milliseconds) {
    d->m_surfaceEffect->setSheenDuration(milliseconds);
}

int CardBox::sheenInterval() const {
    return d->m_surfaceEffect->sheenInterval();
}

void CardBox::setSheenInterval(int milliseconds) {
    d->m_surfaceEffect->setSheenInterval(milliseconds);
}

bool CardBox::isSpotlightEnabled() const {
    return d->m_surfaceEffect->isSpotlightEnabled();
}

void CardBox::setSpotlightEnabled(bool enabled) {
    d->m_surfaceEffect->setSpotlightEnabled(enabled);
}

QColor CardBox::spotlightColor() const {
    return d->m_surfaceEffect->spotlightColor();
}

void CardBox::setSpotlightColor(const QColor& color) {
    d->m_surfaceEffect->setSpotlightColor(color);
}

double CardBox::spotlightRadius() const {
    return d->m_surfaceEffect->spotlightRadius();
}

void CardBox::setSpotlightRadius(double radius) {
    d->m_surfaceEffect->setSpotlightRadius(radius);
}

bool CardBox::spotlightBorderHighlight() const {
    return d->m_surfaceEffect->spotlightBorderHighlight();
}

void CardBox::setSpotlightBorderHighlight(bool enabled) {
    d->m_surfaceEffect->setSpotlightBorderHighlight(enabled);
}

QColor CardBox::spotlightBorderColor() const {
    return d->m_surfaceEffect->spotlightBorderColor();
}

void CardBox::setSpotlightBorderColor(const QColor& color) {
    d->m_surfaceEffect->setSpotlightBorderColor(color);
}

int CardBox::spotlightFadeDuration() const {
    return d->m_surfaceEffect->spotlightFadeDuration();
}

void CardBox::setSpotlightFadeDuration(int milliseconds) {
    d->m_surfaceEffect->setSpotlightFadeDuration(milliseconds);
}

SurfaceEffect* CardBox::surfaceEffect() const {
    return d->m_surfaceEffect.get();
}

void CardBox::playSheen() {
    d->m_surfaceEffect->playSheen();
}

void CardBox::stopSheen() {
    d->m_surfaceEffect->stopSheen();
}

QRect CardBox::contentRect() const {
    const QMargins margins = shadowMargins();
    return rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
}

QSize CardBox::sizeHint() const {
    if (layout())
        return ShadowWidget::sizeHint();
    const QMargins margins = effectiveContentsMargins();
    return QSize(220 + margins.left() + margins.right(), 140 + margins.top() + margins.bottom());
}

QSize CardBox::minimumSizeHint() const {
    if (layout())
        return ShadowWidget::minimumSizeHint();
    const QMargins margins = effectiveContentsMargins();
    return QSize(margins.left() + margins.right() + 2 * d->m_cornerRadius,
                 margins.top() + margins.bottom() + 2 * d->m_cornerRadius);
}

QMargins CardBox::effectiveContentsMargins() const {
    const QMargins shadow = shadowMargins();
    const int inset = d->m_contentPadding + (d->m_borderVisible ? d->m_borderWidth : 0);
    return QMargins(shadow.left() + inset, shadow.top() + inset, shadow.right() + inset, shadow.bottom() + inset);
}

qreal CardBox::glassEdgeHighlightBorderWidth() const {
    return d->m_borderVisible && d->m_borderWidth > 0 ? qreal(d->m_borderWidth) : 1.0;
}

void CardBox::drawContentBackground(QPainter& painter, const QRect& contentRect) {
    if (contentRect.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal strokeWidth = d->m_borderVisible ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, QRectF(contentRect), d->m_borderColor, strokeWidth);
    const qreal radius = qBound(0.0, qreal(d->m_cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
    if (!d->m_backgroundFill.isEmpty()
        && !(d->m_backgroundFill.type() == SurfaceFill::Type::Solid && d->m_backgroundFill.solidColor().alpha() == 0)) {
        SurfaceFillPainter::paint(painter, border.rect, d->m_backgroundFill, radius, false, &d->m_fillCache);
    }
    if (d->m_surfaceEffect && d->m_surfaceEffect->isActive())
        d->m_surfaceEffect->paintOverlay(painter, border.rect, radius);
    if (strokeWidth > 0.0 && border.pen.style() != Qt::NoPen) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(border.pen);
        painter.drawRoundedRect(border.rect, radius, radius);
    }
    if (d->m_surfaceEffect && d->m_surfaceEffect->isActive())
        d->m_surfaceEffect->paintBorderOverlay(painter, QRectF(contentRect), radius, strokeWidth > 0.0 ? strokeWidth : 1.0);
    painter.restore();
}

} // namespace animatedwidgets

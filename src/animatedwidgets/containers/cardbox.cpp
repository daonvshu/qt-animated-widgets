#include "animatedwidgets/containers/cardbox.h"

#include "animatedwidgets/effects/internal/pipelineeffectutils.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QLayout>
#include <QPainter>

namespace animatedwidgets {

struct CardBox::Private {
    SurfaceFill m_backgroundFill = SurfaceFill::solid(Qt::white);
    SurfaceFillPainter::Cache m_fillCache;
    QColor m_borderColor = QColor(QStringLiteral("#e2e6ec"));
    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 12;
    int m_contentPadding = 16;
};

CardBox::CardBox(QWidget* parent)
    : ShadowWidget(parent)
    , d(new Private)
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

bool CardBox::isSheenEnabled() const {
    return PipelineEffectUtils::isSheenEnabled(surfacePipeline());
}

void CardBox::setSheenEnabled(bool enabled) {
    PipelineEffectUtils::setSheenEnabled(surfacePipeline(), enabled);
}

SheenEffect::Trigger CardBox::sheenTrigger() const {
    return PipelineEffectUtils::sheenTrigger(surfacePipeline());
}

void CardBox::setSheenTrigger(SheenEffect::Trigger trigger) {
    PipelineEffectUtils::setSheenTrigger(surfacePipeline(), trigger);
}

QColor CardBox::sheenColor() const {
    return PipelineEffectUtils::sheenColor(surfacePipeline());
}

void CardBox::setSheenColor(const QColor& color) {
    PipelineEffectUtils::setSheenColor(surfacePipeline(), color);
}

double CardBox::sheenAngle() const {
    return PipelineEffectUtils::sheenAngle(surfacePipeline());
}

void CardBox::setSheenAngle(double degrees) {
    PipelineEffectUtils::setSheenAngle(surfacePipeline(), degrees);
}

double CardBox::sheenWidth() const {
    return PipelineEffectUtils::sheenWidth(surfacePipeline());
}

void CardBox::setSheenWidth(double normalizedWidth) {
    PipelineEffectUtils::setSheenWidth(surfacePipeline(), normalizedWidth);
}

int CardBox::sheenDuration() const {
    return PipelineEffectUtils::sheenDuration(surfacePipeline());
}

void CardBox::setSheenDuration(int milliseconds) {
    PipelineEffectUtils::setSheenDuration(surfacePipeline(), milliseconds);
}

int CardBox::sheenInterval() const {
    return PipelineEffectUtils::sheenInterval(surfacePipeline());
}

void CardBox::setSheenInterval(int milliseconds) {
    PipelineEffectUtils::setSheenInterval(surfacePipeline(), milliseconds);
}

bool CardBox::isSpotlightEnabled() const {
    return PipelineEffectUtils::isSpotlightEnabled(surfacePipeline());
}

void CardBox::setSpotlightEnabled(bool enabled) {
    PipelineEffectUtils::setSpotlightEnabled(surfacePipeline(), enabled);
}

QColor CardBox::spotlightColor() const {
    return PipelineEffectUtils::spotlightColor(surfacePipeline());
}

void CardBox::setSpotlightColor(const QColor& color) {
    PipelineEffectUtils::setSpotlightColor(surfacePipeline(), color);
}

double CardBox::spotlightRadius() const {
    return PipelineEffectUtils::spotlightRadius(surfacePipeline());
}

void CardBox::setSpotlightRadius(double radius) {
    PipelineEffectUtils::setSpotlightRadius(surfacePipeline(), radius);
}

bool CardBox::spotlightBorderHighlight() const {
    return PipelineEffectUtils::spotlightBorderHighlight(surfacePipeline());
}

void CardBox::setSpotlightBorderHighlight(bool enabled) {
    PipelineEffectUtils::setSpotlightBorderHighlight(surfacePipeline(), enabled);
}

QColor CardBox::spotlightBorderColor() const {
    return PipelineEffectUtils::spotlightBorderColor(surfacePipeline());
}

void CardBox::setSpotlightBorderColor(const QColor& color) {
    PipelineEffectUtils::setSpotlightBorderColor(surfacePipeline(), color);
}

int CardBox::spotlightFadeDuration() const {
    return PipelineEffectUtils::spotlightFadeDuration(surfacePipeline());
}

void CardBox::setSpotlightFadeDuration(int milliseconds) {
    PipelineEffectUtils::setSpotlightFadeDuration(surfacePipeline(), milliseconds);
}

void CardBox::playSheen() {
    PipelineEffectUtils::playSheen(surfacePipeline());
}

void CardBox::stopSheen() {
    PipelineEffectUtils::stopSheen(surfacePipeline());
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

SurfaceGeometry CardBox::contentSurfaceGeometry(const QPainter& painter, const QRect& contentRect) const {
    if (contentRect.isEmpty())
        return {};
    const qreal strokeWidth = d->m_borderVisible ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, QRectF(contentRect), d->m_borderColor, strokeWidth);
    const qreal radius = qBound(0.0, qreal(d->m_cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
    return SurfaceGeometry::fromRect(QRectF(contentRect), radius, false, strokeWidth, border.rect);
}

void CardBox::drawContentBackground(QPainter& painter, const QRect& contentRect) {
    if (contentRect.isEmpty())
        return;
    if (d->m_backgroundFill.isEmpty()
        || (d->m_backgroundFill.type() == SurfaceFill::Type::Solid && d->m_backgroundFill.solidColor().alpha() == 0)) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal strokeWidth = d->m_borderVisible ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, QRectF(contentRect), d->m_borderColor, strokeWidth);
    const qreal radius = qBound(0.0, qreal(d->m_cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
    SurfaceFillPainter::paint(painter, border.rect, d->m_backgroundFill, radius, false, &d->m_fillCache);
    painter.restore();
}

void CardBox::drawContentBorder(QPainter& painter, const QRect& contentRect) {
    if (contentRect.isEmpty() || !d->m_borderVisible || d->m_borderWidth <= 0)
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto border = PaintUtils::borderStroke(painter, QRectF(contentRect), d->m_borderColor, qreal(d->m_borderWidth));
    if (border.pen.style() != Qt::NoPen) {
        const qreal radius = qBound(0.0, qreal(d->m_cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(border.pen);
        painter.drawRoundedRect(border.rect, radius, radius);
    }
    painter.restore();
}

} // namespace animatedwidgets

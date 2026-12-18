#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/paintutils.h"

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/utils/icontextlayout.h"
#include "animatedwidgets/utils/icontextpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"
#include "animatedwidgets/utils/widgetresources.h"

#include <QEvent>
#include <QPainter>
#include <QResizeEvent>

#include <memory>

namespace animatedwidgets {

struct TagWidget::Private {
    explicit Private(TagWidget* owner)
        : m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
    }

    IconTextOptions contentOptions(const TagWidget& owner) const {
        IconTextOptions options;
        options.icon = m_icon;
        options.iconSize = m_style.iconSize;
        options.text = m_text;
        options.font = owner.font();
        options.spacing = m_style.iconSpacing;
        options.iconVisible = m_iconVisible;
        options.direction = owner.layoutDirection();
        if (options.direction == Qt::RightToLeft)
            options.placement = IconTextOptions::Placement::AfterText;
        return options;
    }

    IconSpin m_iconSpin;
    double m_iconRotation = 0.0;
    bool m_iconVisible = true;

    TagStyle m_style;
    SurfaceFillPainter::Cache m_fillCache;
    QString m_text;
    QIcon m_icon;
    HoverIconButton* m_closeButton = nullptr;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    const SurfaceGeometry* m_activePaintGeometry = nullptr;
};

TagWidget::TagWidget(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    WidgetResources::initializeInputs();
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    d->m_closeButton = new HoverIconButton(this);
    d->m_closeButton->setFocusPolicy(Qt::NoFocus);
    d->m_closeButton->setCursor(Qt::PointingHandCursor);
    d->m_closeButton->setAnimateContentColor(true);
    connect(d->m_closeButton, &QPushButton::clicked, this, &TagWidget::closeRequested);
    applyStyle();
}

TagWidget::~TagWidget() = default;

double TagWidget::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void TagWidget::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool TagWidget::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void TagWidget::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !d->m_icon.isNull());
}

bool TagWidget::iconVisible() const {
    return d->m_iconVisible;
}

void TagWidget::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double TagWidget::iconRotation() const {
    return d->m_iconRotation;
}

void TagWidget::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

QString TagWidget::text() const {
    return d->m_text;
}

void TagWidget::setText(const QString& text) {
    d->m_text = text;
    setAccessibleName(text);
    d->m_closeButton->setAccessibleName(tr("Remove %1").arg(text));
    updateGeometry();
    update();
}

QIcon TagWidget::icon() const {
    return d->m_icon;
}

void TagWidget::setIcon(const QIcon& icon) {
    d->m_icon = icon;
    updateGeometry();
    update();
}

bool TagWidget::iconHint() const {
    return d->m_style.iconHint;
}

void TagWidget::setIconHint(bool enabled) {
    if (d->m_style.iconHint == enabled)
        return;
    d->m_style.iconHint = enabled;
    applyStyle();
}

TagStyle TagWidget::tagStyle() const {
    return d->m_style;
}

void TagWidget::setTagStyle(const TagStyle& style) {
    d->m_style = style;
    d->m_style.borderWidth = qMax(0, style.borderWidth);
    d->m_style.cornerRadius = qMax(0, style.cornerRadius);
    d->m_style.contentPadding = qMax(0, style.contentPadding);
    d->m_style.iconSize = QSize(qMax(1, style.iconSize.width()), qMax(1, style.iconSize.height()));
    d->m_style.iconSpacing = qMax(0, style.iconSpacing);
    d->m_style.closeIconSize = QSize(qMax(1, style.closeIconSize.width()), qMax(1, style.closeIconSize.height()));
    d->m_style.closeButtonSize = qMax(1, style.closeButtonSize);
    d->m_fillCache.clear();
    applyStyle();
}

QString TagWidget::background() const {
    return d->m_style.resolvedBackgroundFill().toCssString();
}

QColor TagWidget::backgroundColor() const {
    const SurfaceFill fill = d->m_style.resolvedBackgroundFill();
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void TagWidget::setBackground(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setBackgroundFill(fill);
}

void TagWidget::setBackground(const QColor& color) {
    setBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill TagWidget::backgroundFill() const {
    return d->m_style.resolvedBackgroundFill();
}

void TagWidget::setBackgroundFill(const SurfaceFill& fill) {
    d->m_style.setBackgroundFillValue(fill);
    d->m_fillCache.clear();
    applyStyle();
}

QColor TagWidget::border() const {
    return d->m_style.border;
}

void TagWidget::setBorder(const QColor& color) {
    d->m_style.border = color;
    applyStyle();
}

QColor TagWidget::content() const {
    return d->m_style.content;
}

void TagWidget::setContent(const QColor& color) {
    d->m_style.content = color;
    applyStyle();
}

QColor TagWidget::disabledContent() const {
    return d->m_style.disabledContent;
}

void TagWidget::setDisabledContent(const QColor& color) {
    d->m_style.disabledContent = color;
    applyStyle();
}

int TagWidget::borderWidth() const {
    return d->m_style.borderWidth;
}

void TagWidget::setBorderWidth(int width) {
    d->m_style.borderWidth = qMax(0, width);
    applyStyle();
}

int TagWidget::cornerRadius() const {
    return d->m_style.cornerRadius;
}

void TagWidget::setCornerRadius(int radius) {
    d->m_style.cornerRadius = qMax(0, radius);
    applyStyle();
}

int TagWidget::contentPadding() const {
    return d->m_style.contentPadding;
}

void TagWidget::setContentPadding(int padding) {
    d->m_style.contentPadding = qMax(0, padding);
    applyStyle();
}

QSize TagWidget::iconSize() const {
    return d->m_style.iconSize;
}

void TagWidget::setIconSize(const QSize& size) {
    d->m_style.iconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    applyStyle();
}

int TagWidget::iconSpacing() const {
    return d->m_style.iconSpacing;
}

void TagWidget::setIconSpacing(int spacing) {
    d->m_style.iconSpacing = qMax(0, spacing);
    applyStyle();
}

QIcon TagWidget::closeIcon() const {
    return d->m_style.closeIcon;
}

void TagWidget::setCloseIcon(const QIcon& icon) {
    d->m_style.closeIcon = icon;
    applyStyle();
}

QSize TagWidget::closeIconSize() const {
    return d->m_style.closeIconSize;
}

void TagWidget::setCloseIconSize(const QSize& size) {
    d->m_style.closeIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    applyStyle();
}

int TagWidget::closeButtonSize() const {
    return d->m_style.closeButtonSize;
}

void TagWidget::setCloseButtonSize(int size) {
    d->m_style.closeButtonSize = qMax(1, size);
    applyStyle();
}

bool TagWidget::closeButtonVisible() const {
    return d->m_style.closeButtonVisible;
}

void TagWidget::setCloseButtonVisible(bool visible) {
    d->m_style.closeButtonVisible = visible;
    applyStyle();
}

GlassStyle TagWidget::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void TagWidget::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool TagWidget::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void TagWidget::setGlassEnabled(bool enabled) {
    PipelineGlassUtils::setGlassEnabled(d->m_pipeline.get(), enabled);
}

double TagWidget::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void TagWidget::setGlassBlurRadius(double radius) {
    PipelineGlassUtils::setBlurRadius(d->m_pipeline.get(), radius);
}

double TagWidget::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void TagWidget::setGlassDownsampleRatio(double ratio) {
    PipelineGlassUtils::setDownsampleRatio(d->m_pipeline.get(), ratio);
}

QColor TagWidget::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void TagWidget::setGlassTint(const QColor& color) {
    PipelineGlassUtils::setTint(d->m_pipeline.get(), color);
}

double TagWidget::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void TagWidget::setGlassSaturation(double saturation) {
    PipelineGlassUtils::setSaturation(d->m_pipeline.get(), saturation);
}

double TagWidget::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void TagWidget::setGlassBrightness(double brightness) {
    PipelineGlassUtils::setBrightness(d->m_pipeline.get(), brightness);
}

double TagWidget::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void TagWidget::setGlassHue(double degrees) {
    PipelineGlassUtils::setHueDegrees(d->m_pipeline.get(), degrees);
}

bool TagWidget::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void TagWidget::setGlassEdgeHighlight(bool enabled) {
    PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled);
}

QColor TagWidget::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void TagWidget::setGlassEdgeHighlightColor(const QColor& color) {
    PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color);
}

bool TagWidget::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void TagWidget::setGlassRealtime(bool realtime) {
    PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime);
}

GlassSurface* TagWidget::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* TagWidget::surfacePipeline() const {
    return d->m_pipeline.get();
}

void TagWidget::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize TagWidget::sizeHint() const {
    QSize size = IconTextLayout::sizeHint(d->contentOptions(*this));
    if (d->m_style.closeButtonVisible) {
        size.rwidth() += d->m_style.iconSpacing + d->m_style.closeButtonSize;
        size.setHeight(qMax(size.height(), d->m_style.closeButtonSize));
    }
    const QSize baseSize = size + QSize(2 * (d->m_style.contentPadding + d->m_style.borderWidth), 2 * (3 + d->m_style.borderWidth));
    return WidgetMarginUtils::expandByMargins(baseSize, WidgetMarginUtils::contentMargins(*this));
}

QSize TagWidget::minimumSizeHint() const {
    return sizeHint();
}

void TagWidget::applyStyle() {
    d->m_closeButton->setIcon(d->m_style.closeIcon.isNull() ? QIcon(QStringLiteral(":/animatedwidgets/inputs/clear.svg")) : d->m_style.closeIcon);
    d->m_closeButton->setIconSize(d->m_style.closeIconSize);
    d->m_closeButton->setIconHint(d->m_style.iconHint);
    d->m_closeButton->setVisible(d->m_style.closeButtonVisible);
    d->m_closeButton->setContentNormal(d->m_style.content);
    d->m_closeButton->setContentHover(d->m_style.content);
    d->m_closeButton->setContentDisabled(d->m_style.disabledContent);
    d->m_closeButton->setBackgroundHover(QColor(0, 0, 0, 16));
    updateCloseGeometry();
    updateGeometry();
    update();
}

void TagWidget::updateCloseGeometry() {
    const QRect inner = WidgetMarginUtils::contentRect(*this);
    const int inset = d->m_style.contentPadding + d->m_style.borderWidth;
    const int x = layoutDirection() == Qt::LeftToRight ? inner.right() + 1 - inset - d->m_style.closeButtonSize : inner.left() + inset;
    const int y = inner.top() + (inner.height() - d->m_style.closeButtonSize) / 2;
    d->m_closeButton->setGeometry(x, y, d->m_style.closeButtonSize, d->m_style.closeButtonSize);
}

bool TagWidget::event(QEvent* event) {
    const bool handled = QWidget::event(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange
        || event->type() == QEvent::StyleChange || event->type() == QEvent::ContentsRectChange) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
    return handled;
}

void TagWidget::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !d->m_icon.isNull());
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF surfaceRect(rect());
    const qreal strokeWidth = d->m_style.borderWidth > 0 ? qreal(d->m_style.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, surfaceRect, d->m_style.border, strokeWidth);
    const qreal radius = qBound(0.0, qreal(d->m_style.cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
    const SurfaceGeometry geometry = SurfaceGeometry::fromRect(surfaceRect, radius, false, strokeWidth, border.rect);

    d->m_activePaintGeometry = &geometry;
    drawSurface(painter, surfaceRect);
    d->m_activePaintGeometry = nullptr;

    const int padding = d->m_style.contentPadding + d->m_style.borderWidth;
    QRect bounds = WidgetMarginUtils::contentRect(*this).adjusted(padding, 3, -padding, -3);
    if (d->m_style.closeButtonVisible) {
        const int reserved = d->m_style.closeButtonSize + d->m_style.iconSpacing;
        if (layoutDirection() == Qt::LeftToRight)
            bounds.adjust(0, 0, -reserved, 0);
        else
            bounds.adjust(reserved, 0, 0, 0);
    }
    drawContent(painter, QRectF(bounds));

    if (d->m_pipeline && !geometry.isEmpty())
        d->m_pipeline->paintAfterContent(painter, geometry);
}

void TagWidget::drawSurface(QPainter& painter, const QRectF& rect) {
    if (rect.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal strokeWidth = d->m_style.borderWidth > 0 ? qreal(d->m_style.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, rect, d->m_style.border, strokeWidth);
    const qreal radius = qBound(0.0, qreal(d->m_style.cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);
    const SurfaceGeometry geometry = (d->m_activePaintGeometry && d->m_activePaintGeometry->outerRect() == rect)
        ? *d->m_activePaintGeometry
        : SurfaceGeometry::fromRect(rect, radius, false, strokeWidth, border.rect);

    d->m_pipeline->paintBeforeContent(
        painter, geometry,
        [this, &geometry](QPainter& targetPainter) {
            const SurfaceFill fill = d->m_style.resolvedBackgroundFill();
            if (!fill.isEmpty() && !(fill.type() == SurfaceFill::Type::Solid && fill.solidColor().alpha() == 0))
                SurfaceFillPainter::paint(targetPainter, geometry.effectiveFillRect(), fill, geometry.cornerRadius, false, &d->m_fillCache);
        },
        [&border, strokeWidth, &geometry](QPainter& targetPainter) {
            if (strokeWidth > 0.0 && border.pen.style() != Qt::NoPen) {
                targetPainter.setBrush(Qt::NoBrush);
                targetPainter.setPen(border.pen);
                targetPainter.drawRoundedRect(geometry.effectiveFillRect(), geometry.cornerRadius, geometry.cornerRadius);
            }
        });
    painter.restore();
}

void TagWidget::drawContent(QPainter& painter, const QRectF& contentRect) {
    auto options = d->contentOptions(*this);
    options.enabled = isEnabled();
    options.color = options.enabled ? d->m_style.content : d->m_style.disabledContent;
    options.iconHint = d->m_style.iconHint;
    options.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
    IconTextPainter::draw(painter, contentRect, options);
}

void TagWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateCloseGeometry();
}

} // namespace animatedwidgets

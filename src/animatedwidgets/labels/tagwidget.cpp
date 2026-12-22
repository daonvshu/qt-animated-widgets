#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/labels/internal/tagstylepainter.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/iconspin.h"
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
    RendererPtr m_renderer;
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

void TagWidget::setTagRenderer(const RendererPtr& renderer) {
    const auto previous = tagRenderer();
    d->m_renderer = renderer;
    if (previous != tagRenderer()) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
}

TagWidget::RendererPtr TagWidget::tagRenderer() const {
    return d->m_renderer ? d->m_renderer : TagStylePainter::defaultRenderer();
}

void TagWidget::resetTagRenderer() {
    setTagRenderer({});
}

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
    const auto renderer = tagRenderer();
    TagLayoutOption option;
    initLayoutOption(option);
    return TagStylePainter::sizeHint(*this, option, *renderer);
}

QSize TagWidget::minimumSizeHint() const {
    return sizeHint();
}

QMargins TagWidget::rendererInsets() const {
    const auto renderer = tagRenderer();
    TagLayoutOption option;
    initLayoutOption(option);
    return TagStylePainter::roundedInsets(TagStylePainter::contentInsets(option, *renderer));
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
    const QMargins extra = rendererInsets();
    const QRect inner = WidgetMarginUtils::contentRect(*this).adjusted(
        extra.left(), extra.top(), -extra.right(), -extra.bottom());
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

void TagWidget::initLayoutOption(TagLayoutOption& option) const {
    option.content = d->contentOptions(*this);
    option.borderWidth = d->m_style.borderWidth;
    option.cornerRadius = d->m_style.cornerRadius;
    option.contentPadding = d->m_style.contentPadding;
    option.closeButtonVisible = d->m_style.closeButtonVisible;
    option.closeButtonSize = d->m_style.closeButtonSize;
}

void TagWidget::initPaintOption(TagPaintOption& option) const {
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.enabled = isEnabled();
    option.surface.backgroundFill = d->m_style.resolvedBackgroundFill();
    option.surface.border = d->m_style.border;
    option.surface.drawBorder = d->m_style.borderWidth > 0;
    option.content.enabled = option.enabled;
    option.content.color = option.enabled ? d->m_style.content : d->m_style.disabledContent;
    option.content.iconHint = d->m_style.iconHint;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

void TagWidget::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !d->m_icon.isNull());
    const auto renderer = tagRenderer();
    TagPaintOption option;
    initLayoutOption(option);
    option.contentInsets = TagStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const TagPaintResources resources{*this, *d->m_pipeline, &d->m_fillCache};
    TagStylePainter::draw(painter, option, *renderer, resources);
}

void TagWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateCloseGeometry();
}

} // namespace animatedwidgets

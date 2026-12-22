#include "animatedwidgets/shadow/shadowwidget.h"

#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/shadow/internal/shadowsurfacestylepainter.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <memory>

namespace animatedwidgets {

struct ShadowWidget::Private {
    explicit Private(ShadowWidget* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                const QMargins margins = owner->shadowMargins();
                return QRectF(owner->rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
            });
        });
    }

    void configureShadowEffect(DropShadowEffect& effect) const {
        ShadowWidget* owner = m_owner;
        effect.setShapePathProvider([owner](const SurfaceGeometry& geometry) {
            QPainterPath path = geometry.outerClipPath();
            if (owner && owner->isArrowVisible()) {
                const QPainterPath arrow = owner->createArrowPath();
                if (!arrow.isEmpty())
                    path.addPath(arrow);
            }
            return path;
        });
    }

    DropShadowEffect* ensureShadowEffect(bool enableIfCreated) const {
        if (auto* existing = m_pipeline->effect<DropShadowEffect>())
            return existing;

        auto created = std::make_unique<DropShadowEffect>();
        configureShadowEffect(*created);
        created->setEnabled(enableIfCreated);
        return qobject_cast<DropShadowEffect*>(m_pipeline->addEffect(std::move(created)));
    }

    ShadowWidget* m_owner = nullptr;
    int m_shadowCornerRadius = 8;
    bool m_showArrow = false;
    bool m_autoExpandShadowSize = true;
    bool m_autoAdjustShadowPosition = true;
    bool m_shadowSizeExpanded = false;
    QMargins m_expandedShadowMargins;
    QMargins m_lastShadowMargins;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;
};

ShadowWidget::ShadowWidget(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    d->ensureShadowEffect(true);
    d->m_lastShadowMargins = shadowMargins();
    setContentsMargins(d->m_lastShadowMargins);
    connect(d->m_pipeline.get(), &SurfacePipeline::effectsChanged, this, &ShadowWidget::syncShadowLayout);
}

ShadowWidget::~ShadowWidget() = default;

void ShadowWidget::setSurfaceRenderer(const RendererPtr& renderer) {
    const auto previous = surfaceRenderer();
    d->m_renderer = renderer;
    if (previous != surfaceRenderer()) {
        updateShadowLayoutMargins();
        update();
    }
}

ShadowWidget::RendererPtr ShadowWidget::surfaceRenderer() const {
    return d->m_renderer ? d->m_renderer : ShadowSurfaceStylePainter::defaultRenderer();
}

void ShadowWidget::resetSurfaceRenderer() {
    setSurfaceRenderer({});
}

QColor ShadowWidget::shadowColor() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->color() : DropShadowEffect::defaultColor();
}

void ShadowWidget::setShadowColor(const QColor& color) {
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setColor(color);
}

int ShadowWidget::shadowRadius() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? qRound(effect->blurRadius()) : 0;
}

void ShadowWidget::setShadowRadius(int radius) {
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setBlurRadius(qMax(0, radius));
}

bool ShadowWidget::isShadowVisible() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect && effect->isEnabled();
}

void ShadowWidget::setShadowVisible(bool visible) {
    if (visible) {
        if (DropShadowEffect* effect = ensureDropShadowEffect(true))
            effect->setEnabled(true);
        return;
    }

    if (DropShadowEffect* effect = dropShadowEffect())
        effect->setEnabled(false);
}

QPoint ShadowWidget::shadowOffset() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->offset().toPoint() : QPoint();
}

void ShadowWidget::setShadowOffset(const QPoint& offset) {
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setOffset(QPointF(offset));
}

int ShadowWidget::shadowCornerRadius() const {
    return d->m_shadowCornerRadius;
}

void ShadowWidget::setShadowCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (d->m_shadowCornerRadius == bounded)
        return;

    d->m_shadowCornerRadius = bounded;
    updateShadowLayoutMargins();
    update();
}

Qt::Edges ShadowWidget::shadowEdges() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->edges() : Qt::Edges();
}

DropShadowEffect* ShadowWidget::dropShadowEffect() const {
    return d->m_pipeline->effect<DropShadowEffect>();
}

GlassStyle ShadowWidget::glassStyle() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->glassStyle() : GlassStyle{};
}

void ShadowWidget::setGlassStyle(const GlassStyle& style) {
    if (!d->m_pipeline->hasGlass() && style == GlassStyle{})
        return;
    d->m_pipeline->glass(true)->setGlassStyle(style);
}

bool ShadowWidget::isGlassEnabled() const {
    return d->m_pipeline->isGlassEnabled();
}

void ShadowWidget::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double ShadowWidget::glassBlurRadius() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->blurRadius() : GlassStyle{}.blurRadius;
}

void ShadowWidget::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double ShadowWidget::glassDownsampleRatio() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->downsampleRatio() : GlassStyle{}.downsampleRatio;
}

void ShadowWidget::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor ShadowWidget::glassTint() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->tint() : GlassStyle{}.tint;
}

void ShadowWidget::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double ShadowWidget::glassSaturation() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->saturation() : GlassStyle{}.saturation;
}

void ShadowWidget::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double ShadowWidget::glassBrightness() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->brightness() : GlassStyle{}.brightness;
}

void ShadowWidget::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double ShadowWidget::glassHue() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->hueDegrees() : GlassStyle{}.hueDegrees;
}

void ShadowWidget::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool ShadowWidget::glassEdgeHighlight() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlight() : GlassStyle{}.edgeHighlight;
}

void ShadowWidget::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor ShadowWidget::glassEdgeHighlightColor() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlightColor() : GlassStyle{}.edgeHighlightColor;
}

void ShadowWidget::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool ShadowWidget::isGlassRealtime() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->isRealtime() : GlassStyle{}.realtime;
}

void ShadowWidget::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* ShadowWidget::glassSurface() const {
    return d->m_pipeline->glass(true);
}

SurfacePipeline* ShadowWidget::surfacePipeline() const {
    return d->m_pipeline.get();
}

QWidget* ShadowWidget::glassBackdropOwner() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->backdropOwner() : nullptr;
}

void ShadowWidget::setGlassBackdropOwner(QWidget* owner) {
    if (!owner && !d->m_pipeline->hasGlass())
        return;
    d->m_pipeline->glass(true)->setBackdropOwner(owner);
}

void ShadowWidget::refreshGlassBackdrop() {
    if (GlassSurface* glass = d->m_pipeline->glass(false))
        glass->refreshBackdrop();
}

bool ShadowWidget::isArrowVisible() const {
    return d->m_showArrow;
}

void ShadowWidget::showArrow(bool show) {
    if (d->m_showArrow == show)
        return;

    d->m_showArrow = show;
    updateShadowLayoutMargins();
    if (DropShadowEffect* effect = dropShadowEffect())
        effect->invalidateCache();
    else
        update();
}

void ShadowWidget::resizeContent(int width, int height) {
    resize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedSize(int width, int height) {
    setFixedSize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedWidth(int width) {
    setFixedWidth(outerSizeForContent(QSize(width, 0)).width());
}

void ShadowWidget::setContentFixedHeight(int height) {
    setFixedHeight(outerSizeForContent(QSize(0, height)).height());
}

void ShadowWidget::setShadowEdges(Qt::Edges edges) {
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setEdges(edges);
}

void ShadowWidget::setAutoExpandShadowSize(bool enabled) {
    d->m_autoExpandShadowSize = enabled;
}

void ShadowWidget::setAutoAdjustShadowPosition(bool enabled) {
    d->m_autoAdjustShadowPosition = enabled;
}

void ShadowWidget::updateShadowLayoutMargins() {
    setContentsMargins(effectiveContentsMargins());
    if (!d->m_autoExpandShadowSize)
        updateGeometry();
}

QMargins ShadowWidget::effectiveContentsMargins() const {
    return shadowMargins() + rendererInsets();
}

qreal ShadowWidget::glassEdgeHighlightBorderWidth() const {
    return 1.0;
}

bool ShadowWidget::event(QEvent* event) {
    if (d && event->type() == QEvent::Show)
        ensureShadowSizeExpanded();
    const bool handled = QWidget::event(event);
    if (d && event->type() == QEvent::LayoutDirectionChange) {
        updateShadowLayoutMargins();
        update();
    }
    return handled;
}

void ShadowWidget::paintEvent(QPaintEvent*) {
    const auto renderer = surfaceRenderer();
    ShadowSurfacePaintOption option;
    initLayoutOption(option);
    option.contentInsets = ShadowSurfaceStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    const QPainterPath arrow = option.arrowVisible ? createArrowPath() : QPainterPath();
    QPainter painter(this);
    const ShadowSurfacePaintResources resources{
        *this,
        *d->m_pipeline,
        surfaceFillCache(),
        arrow.isEmpty() ? nullptr : &arrow,
        glassEdgeHighlightBorderWidth()
    };
    ShadowSurfaceStylePainter::draw(painter, option, *renderer, resources);
}

void ShadowWidget::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    option.kind = ShadowSurfaceKind::Plain;
    option.borderWidth = 0;
    option.borderVisible = false;
    option.cornerRadius = d->m_shadowCornerRadius;
    option.contentPadding = 0;
    option.arrowVisible = d->m_showArrow;
    option.arrowEdge = arrowEdgeAlign;
    option.arrowAlignment = arrowPosAlign;
    option.direction = layoutDirection();
}

void ShadowWidget::initPaintOption(ShadowSurfacePaintOption& option) const {
    const QMargins margins = shadowMargins();
    option.rect = QRectF(rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
    const QMargins baseMargins = effectiveContentsMargins() - ShadowSurfaceStylePainter::roundedInsets(option.contentInsets);
    option.contentRect = QRectF(rect().marginsRemoved(baseMargins));
    option.surface.useSurfaceFill = false;
    option.surface.drawBorder = false;
    option.surface.arrowColor = arrowFilledColor;
}

SurfaceFillPainter::Cache* ShadowWidget::surfaceFillCache() const {
    return nullptr;
}

QPainterPath ShadowWidget::createArrowPath() const {
    QPainterPath path;
    if (!d->m_showArrow)
        return path;

    const QMargins margins = shadowMargins();
    const QRectF content = QRectF(rect()).adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    const qreal inset = d->m_shadowCornerRadius + 12;
    const qreal halfWidth = 7;
    const qreal tipRadius = 2;
    QPointF base;

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
    case Qt::BottomEdge:
        base.setY(arrowEdgeAlign == Qt::TopEdge ? content.top() : content.bottom());
        base.setX(arrowPosAlign & Qt::AlignLeft ? content.left() + inset
                  : arrowPosAlign & Qt::AlignRight ? content.right() - inset : content.center().x());
        break;
    case Qt::LeftEdge:
    case Qt::RightEdge:
        base.setX(arrowEdgeAlign == Qt::LeftEdge ? content.left() : content.right());
        base.setY(arrowPosAlign & Qt::AlignTop ? content.top() + inset
                  : arrowPosAlign & Qt::AlignBottom ? content.bottom() - inset : content.center().y());
        break;
    }

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() - halfWidth + tipRadius);
        path.quadTo(base.x(), base.y() - halfWidth, base.x() + tipRadius, base.y() - halfWidth + tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::BottomEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() + halfWidth - tipRadius);
        path.quadTo(base.x(), base.y() + halfWidth, base.x() + tipRadius, base.y() + halfWidth - tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::LeftEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() - halfWidth + tipRadius, base.y());
        path.quadTo(base.x() - halfWidth, base.y(), base.x() - halfWidth + tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    case Qt::RightEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() + halfWidth - tipRadius, base.y());
        path.quadTo(base.x() + halfWidth, base.y(), base.x() + halfWidth - tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    }
    path.closeSubpath();
    return path;
}

QMargins ShadowWidget::shadowMargins() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->requiredMargins() : QMargins();
}

QMargins ShadowWidget::rendererInsets() const {
    const auto renderer = surfaceRenderer();
    ShadowSurfaceLayoutOption option;
    initLayoutOption(option);
    return ShadowSurfaceStylePainter::roundedInsets(ShadowSurfaceStylePainter::contentInsets(option, *renderer));
}

DropShadowEffect* ShadowWidget::ensureDropShadowEffect(bool enableIfCreated) const {
    return d->ensureShadowEffect(enableIfCreated);
}

void ShadowWidget::syncShadowLayout() {
    const QMargins newMargins = shadowMargins();
    if (newMargins == d->m_lastShadowMargins)
        return;

    const QMargins oldMargins = d->m_expandedShadowMargins;
    d->m_lastShadowMargins = newMargins;
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    if (GlassSurface* glass = d->m_pipeline->glass(false); glass && glass->isEnabled())
        glass->refreshBackdrop();
}

QSize ShadowWidget::outerSizeForContent(const QSize& contentSize) const {
    if (!d->m_shadowSizeExpanded)
        return contentSize;
    return contentSize + QSize(d->m_expandedShadowMargins.left() + d->m_expandedShadowMargins.right(),
                               d->m_expandedShadowMargins.top() + d->m_expandedShadowMargins.bottom());
}

void ShadowWidget::adjustSizeForShadowMargins(const QMargins& oldMargins, const QMargins& newMargins) {
    const QSize delta(newMargins.left() + newMargins.right() - oldMargins.left() - oldMargins.right(),
                      newMargins.top() + newMargins.bottom() - oldMargins.top() - oldMargins.bottom());
    const QPoint positionDelta(newMargins.left() - oldMargins.left(), newMargins.top() - oldMargins.top());
    if (delta.isNull() && positionDelta.isNull())
        return;

    const QSize oldSize = size();
    const QPoint oldPosition = pos();
    const QSize oldMinimum = minimumSize();
    const QSize oldMaximum = maximumSize();
    const QSize newMinimum(qBound(0, oldMinimum.width() + delta.width(), QWIDGETSIZE_MAX),
                           qBound(0, oldMinimum.height() + delta.height(), QWIDGETSIZE_MAX));
    const QSize newMaximum(oldMaximum.width() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.width(), oldMaximum.width() + delta.width(), QWIDGETSIZE_MAX),
                           oldMaximum.height() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.height(), oldMaximum.height() + delta.height(), QWIDGETSIZE_MAX));
    setMinimumSize(newMinimum);
    setMaximumSize(newMaximum);
    resize(qMax(newMinimum.width(), oldSize.width() + delta.width()),
           qMax(newMinimum.height(), oldSize.height() + delta.height()));
    if (d->m_autoAdjustShadowPosition)
        move(oldPosition - positionDelta);
}

void ShadowWidget::ensureShadowSizeExpanded() {
    if (d->m_shadowSizeExpanded || !d->m_autoExpandShadowSize)
        return;
    d->m_expandedShadowMargins = shadowMargins();
    d->m_shadowSizeExpanded = true;
    adjustSizeForShadowMargins(QMargins(), d->m_expandedShadowMargins);
}

} // namespace animatedwidgets

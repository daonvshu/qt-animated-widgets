#include "animatedwidgets/inputs/internal/multilineinputappearance.h"

#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QStyle>
#include <QTimer>
#include <QtMath>

#include <utility>

namespace animatedwidgets {

MultilineInputAppearance::MultilineInputAppearance(QAbstractScrollArea* owner, std::function<void(const QMargins&)> applyMargin)
    : m_owner(owner)
    , m_applyMargin(std::move(applyMargin))
    , m_backgroundFill(owner, [this] {
        if (!m_owner)
            return;
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    })
    , m_pipeline(std::make_unique<SurfacePipeline>(owner))
{
    QObject::connect(m_pipeline.get(), &SurfacePipeline::updated, &m_connections, [this] {
        if (!m_owner)
            return;
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    });
}

MultilineInputAppearance::~MultilineInputAppearance() = default;

void MultilineInputAppearance::initialize() {
    m_owner->setFrameShape(QFrame::NoFrame);
    m_owner->setAttribute(Qt::WA_Hover, true);
    QSizePolicy policy = m_owner->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    policy.setVerticalPolicy(QSizePolicy::Preferred);
    m_owner->setSizePolicy(policy);
    m_owner->setAutoFillBackground(false);
    m_owner->viewport()->setAutoFillBackground(false);
    m_owner->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);

    initializeScrollBars();
    updateContentMargins();
    ColorTransitionUtils::configure(m_borderTransition);
    m_borderTransition.setDuration(m_animationDuration);
    m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(&m_borderTransition, &ValueTransition::valueChanged, &m_connections, [this] {
        m_owner->update();
        m_owner->viewport()->update();
    });
    m_backgroundFill.setAnimationDuration(m_animationDuration);

    updateTextPalette();
    refreshInputState(true);
}

void MultilineInputAppearance::initializeScrollBars() {
    // QPlainTextEdit connects page actions directly to its original vertical scrollbar.
    if (!qobject_cast<QPlainTextEdit*>(m_owner))
        m_owner->setVerticalScrollBar(new ScrollBar(Qt::Vertical, m_owner));

    m_owner->setHorizontalScrollBar(new ScrollBar(Qt::Horizontal, m_owner));

    // Qt lays out the scrollbar containers outside the viewport margins.
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar)) {
            scrollBar->setManagedByMultilineInput();
            QObject::connect(scrollBar, &ScrollBar::scrollBarStyleChanged, &m_connections, [this] { updateScrollBarStyles(); });
        }

        auto* container = bar->parentWidget();
        if (container && container != m_owner && container != m_owner->viewport())
            makeScrollSurfaceTransparent(container);
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::updateScrollBarStyles() {
    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    bool extentChanged = false;
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        const auto* scrollBar = qobject_cast<ScrollBar*>(bar);
        // The native vertical bar in QPlainTextEdit shares the theme of the custom horizontal bar.
        if (!scrollBar && bar->orientation() == Qt::Vertical)
            scrollBar = horizontal;

        const ScrollBarStyle& style = scrollBar ? scrollBar->scrollBarStyle() : m_scrollBarStyle;
        const Qt::Orientation orientation = bar->orientation();
        const QSize oldSizeHint = bar->sizeHint();
        ScrollBar::applyStyleSheet(*bar, fitScrollBarStyle(style, orientation));
        const QSize newSizeHint = bar->sizeHint();
        extentChanged |= orientation == Qt::Vertical ? oldSizeHint.width() != newSizeHint.width() : oldSizeHint.height() != newSizeHint.height();
    }

    if (extentChanged)
        QCoreApplication::postEvent(m_owner, new QEvent(QEvent::LayoutRequest));
}

void MultilineInputAppearance::syncHiddenScrollBarTheme(bool repolish) {
    if (qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    if (!horizontal)
        return;

    if (repolish && !horizontal->isVisible() && horizontal->testAttribute(Qt::WA_WState_Polished)) {
        if (auto* widgetStyle = horizontal->style()) {
            widgetStyle->unpolish(horizontal);
            widgetStyle->polish(horizontal);
        }
    } else {
        horizontal->ensurePolished();
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::scheduleHiddenScrollBarThemeSync() {
    if (m_hiddenScrollBarSyncPending || qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    m_hiddenScrollBarSyncPending = true;
    QTimer::singleShot(0, &m_connections, [this] {
        m_hiddenScrollBarSyncPending = false;
        syncHiddenScrollBarTheme(true);
    });
}

ScrollBarStyle MultilineInputAppearance::fitScrollBarStyle(const ScrollBarStyle& style, Qt::Orientation orientation) const {
    const QSize size = m_owner->size();
    if (size.isEmpty())
        return style;

    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int availableBorder = qMax(0, (qMin(size.width(), size.height()) - thickness) / 2);
    const int border = m_borderVisible ? qMin(availableBorder, m_borderWidth) : 0;
    const int minimumSideInset = qMin(availableBorder, border + (m_cornerRadius > 0 ? 1 : 0));

    ScrollBarStyle effectiveStyle = style;
    effectiveStyle.extent = qMax(extent, thickness + 2 * minimumSideInset);
    effectiveStyle.handleThickness = thickness;
    const int sideInset = (effectiveStyle.extent - thickness) / 2;

    const qreal innerRadiusX = qMax<qreal>(0, qMin<qreal>(m_cornerRadius, (size.width() - border) / 2.0) - border / 2.0);
    const qreal innerRadiusY = qMax<qreal>(0, qMin<qreal>(m_cornerRadius, (size.height() - border) / 2.0) - border / 2.0);
    const qreal innerRadius = qMin(innerRadiusX, innerRadiusY);
    const int minimumLength = qMax(1, style.minimumHandleLength);
    const int handleRadius = qBound(0, style.cornerRadius, qMin(thickness, minimumLength) / 2);

    // Shrink the corner ellipse to find the safe region for the center of the thumb's rounded end.
    constexpr int cornerClearance = 2;
    const qreal thumbRadius = qMin<qreal>(handleRadius, innerRadius);
    const qreal scale = innerRadius > 0 ? (innerRadius - thumbRadius) / innerRadius : 0;
    const qreal sideRadius = orientation == Qt::Vertical ? innerRadiusX : innerRadiusY;
    const qreal endRadius = orientation == Qt::Vertical ? innerRadiusY : innerRadiusX;
    const qreal sideDistance = qMax<qreal>(0, border + sideRadius - sideInset - thumbRadius);
    const qreal safeSideRadius = sideRadius * scale;
    const qreal fraction = safeSideRadius > 0 ? qMin<qreal>(1, sideDistance / safeSideRadius) : 1;
    const qreal safeEnd = border + endRadius - thumbRadius - endRadius * scale * qSqrt(1 - fraction * fraction);

    const int safeEndInset = qCeil(safeEnd);
    effectiveStyle.endInset = qMax(style.endInset, safeEndInset);
    if (m_cornerRadius > 0 && safeEndInset > style.endInset)
        effectiveStyle.endInset += cornerClearance;

    return effectiveStyle;
}

void MultilineInputAppearance::makeScrollSurfaceTransparent(QWidget* widget) {
    widget->setProperty("awScrollBarSurface", true);
    widget->setStyleSheet(QStringLiteral(R"(
QWidget[awScrollBarSurface="true"] {
    background: transparent;
    border: none;
}
)"));
    widget->setAutoFillBackground(false);
    widget->setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void MultilineInputAppearance::setInputRenderer(const RendererPtr& renderer) {
    const auto previous = inputRenderer();
    m_renderer = renderer;
    if (previous != inputRenderer()) {
        updateContentMargins();
        m_owner->updateGeometry();
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    }
}

MultilineInputAppearance::RendererPtr MultilineInputAppearance::inputRenderer() const {
    return m_renderer ? m_renderer : InputStylePainter::defaultRenderer();
}

void MultilineInputAppearance::resetInputRenderer() {
    setInputRenderer({});
}

void MultilineInputAppearance::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::Multiline;
    option.borderWidth = m_borderWidth;
    option.borderVisible = m_borderVisible;
    option.cornerRadius = m_cornerRadius;
    option.contentPadding = m_contentPadding;
    option.direction = m_owner ? m_owner->layoutDirection() : Qt::LeftToRight;
}

void MultilineInputAppearance::initPaintOption(InputPaintOption& option) const {
    option.rect = m_owner ? QRectF(m_owner->rect()) : QRectF();
    option.contentRect = m_owner ? WidgetMarginUtils::contentRectF(*m_owner) : QRectF();
    const bool enabled = m_owner && m_owner->isEnabled();
    const bool focused = m_owner && m_owner->hasFocus();
    option.state = InputStylePainter::resolveState(enabled, m_hasError, focused, m_hovered);
    option.surface.border = currentBorderColor();
    option.surface.drawBorder = m_borderVisible;
}

QMargins MultilineInputAppearance::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

bool MultilineInputAppearance::hasError() const {
    return m_hasError;
}

bool MultilineInputAppearance::setHasError(bool error) {
    if (m_hasError == error)
        return false;

    m_hasError = error;
    refreshInputState();
    return true;
}

QColor MultilineInputAppearance::borderNormal() const {
    return m_normalBorderColor;
}

void MultilineInputAppearance::setBorderNormal(const QColor& color) {
    m_normalBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderHover() const {
    return m_hoverBorderColor;
}

void MultilineInputAppearance::setBorderHover(const QColor& color) {
    m_hoverBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderFocus() const {
    return m_focusBorderColor;
}

void MultilineInputAppearance::setBorderFocus(const QColor& color) {
    m_focusBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderError() const {
    return m_errorBorderColor;
}

void MultilineInputAppearance::setBorderError(const QColor& color) {
    m_errorBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderDisabled() const {
    return m_disabledBorderColor;
}

void MultilineInputAppearance::setBorderDisabled(const QColor& color) {
    m_disabledBorderColor = color;
    refreshInputState();
}

QString MultilineInputAppearance::backgroundNormal() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void MultilineInputAppearance::setBackgroundNormal(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Normal, css))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundNormal(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Normal, color))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundNormal(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundHover() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void MultilineInputAppearance::setBackgroundHover(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Hover, css))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundHover(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Hover, color))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundHover(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundFocus() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void MultilineInputAppearance::setBackgroundFocus(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Focus, css))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundFocus(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Focus, color))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundFocus(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundError() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void MultilineInputAppearance::setBackgroundError(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Error, css))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundError(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Error, color))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundError(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundDisabled() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void MultilineInputAppearance::setBackgroundDisabled(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Disabled, css))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundDisabled(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Disabled, color))
        refreshInputState();
}

void MultilineInputAppearance::setBackgroundDisabled(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshInputState();
}

QColor MultilineInputAppearance::textColor() const {
    return m_textColor;
}

void MultilineInputAppearance::setTextColor(const QColor& color) {
    m_textColor = color;
    updateTextPalette();
}

QColor MultilineInputAppearance::disabledTextColor() const {
    return m_disabledTextColor;
}

void MultilineInputAppearance::setDisabledTextColor(const QColor& color) {
    m_disabledTextColor = color;
    updateTextPalette();
}

int MultilineInputAppearance::borderWidth() const {
    return m_borderWidth;
}

void MultilineInputAppearance::setBorderWidth(int width) {
    m_borderWidth = qMax(0, width);
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

bool MultilineInputAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void MultilineInputAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

int MultilineInputAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void MultilineInputAppearance::setCornerRadius(int radius) {
    m_cornerRadius = qMax(0, radius);
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

int MultilineInputAppearance::contentPadding() const {
    return m_contentPadding;
}

void MultilineInputAppearance::setContentPadding(int padding) {
    m_contentPadding = qMax(0, padding);
    updateContentMargins();
    m_owner->updateGeometry();
}

int MultilineInputAppearance::animationDuration() const {
    return m_animationDuration;
}

void MultilineInputAppearance::setAnimationDuration(int duration) {
    m_animationDuration = qMax(0, duration);
    m_borderTransition.setDuration(m_animationDuration);
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    if (m_animationDuration == 0)
        refreshInputState(true);
}

const ScrollBarStyle& MultilineInputAppearance::scrollBarStyle() const {
    return m_scrollBarStyle;
}

void MultilineInputAppearance::setScrollBarStyle(const ScrollBarStyle& style) {
    m_scrollBarStyle = style;
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar))
            scrollBar->setScrollBarStyle(style);
    }

    updateScrollBarStyles();
}

GlassStyle MultilineInputAppearance::glassStyle() const {
    return PipelineGlassUtils::glassStyle(m_pipeline.get());
}

void MultilineInputAppearance::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(m_pipeline.get(), style);
    if (m_owner) {
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    }
}

GlassSurface* MultilineInputAppearance::glassSurface() const {
    return PipelineGlassUtils::glassSurface(m_pipeline.get());
}

SurfacePipeline* MultilineInputAppearance::surfacePipeline() const {
    return m_pipeline.get();
}

void MultilineInputAppearance::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
}

QColor MultilineInputAppearance::targetBorderColor() const {
    if (!m_owner->isEnabled())
        return m_disabledBorderColor;
    if (m_hasError)
        return m_errorBorderColor;
    if (m_owner->hasFocus())
        return m_focusBorderColor;
    if (m_hovered)
        return m_hoverBorderColor;
    return m_normalBorderColor;
}

void MultilineInputAppearance::refreshInputState(bool immediate) {
    ColorTransitionUtils::setTarget(m_borderTransition, targetBorderColor(), immediate || !m_owner->isVisible());
    m_backgroundFill.refresh(m_owner->isEnabled(), m_hasError, m_owner->hasFocus(), m_hovered, immediate);
}

void MultilineInputAppearance::updateTextPalette() {
    QPalette colors = m_owner->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, m_disabledTextColor);
    m_owner->setPalette(colors);
    m_owner->viewport()->setPalette(colors);
}

void MultilineInputAppearance::updateContentMargins() {
    const int base = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins extra = rendererInsets();
    m_applyMargin(QMargins(base + extra.left(), base + extra.top(), base + extra.right(), base + extra.bottom()));
}

void MultilineInputAppearance::handleEvent(QEvent* event) {
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
            m_hovered = event->type() == QEvent::Enter;
            refreshInputState();
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshInputState();
            break;
        case QEvent::LayoutDirectionChange:
            updateContentMargins();
            m_owner->updateGeometry();
            break;
        case QEvent::Resize:
            updateScrollBarStyles();
            break;
        case QEvent::Polish:
            updateTextPalette();
            syncHiddenScrollBarTheme(false);
            break;
        case QEvent::StyleChange:
            updateTextPalette();
            scheduleHiddenScrollBarThemeSync();
            break;
        default:
            break;
    }
}

void MultilineInputAppearance::paintFrame(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const {
    if (!m_owner || option.rect.isEmpty())
        return;

    // Paint the scroll area's frame and corner as one surface without reserving a corner widget.
    const InputPaintResources resources{*m_owner, *m_pipeline, m_backgroundFill};
    InputStylePainter::draw(painter, option, renderer, resources);
}

void MultilineInputAppearance::paintViewportBackground(QPainter& painter, const QRect& rect) const {
    // Skip re-filling the viewport when non-solid, translucent, glass-backed, custom-rendered, or layered with active visual effects.
    if (m_renderer || m_pipeline->isGlassEnabled() || m_pipeline->hasActiveEffects() || !m_backgroundFill.isOpaqueSolid())
        return;
    painter.fillRect(rect, currentBackgroundColor());
}

QColor MultilineInputAppearance::currentBorderColor() const {
    return m_borderTransition.current().value<QColor>();
}

QColor MultilineInputAppearance::currentBackgroundColor() const {
    return m_backgroundFill.currentSolidColor();
}

QSize MultilineInputAppearance::sizeHint(const QSize& baseHint, const QString& text, const QString& placeholder) const {
    const QString& source = !text.isEmpty() ? text : placeholder;
    int textWidth = 0;
    if (!source.isEmpty()) {
        const QFontMetrics metrics(m_owner->font());
        const QStringList lines = source.split(QLatin1Char('\n'));
        for (const QString& line : lines)
            textWidth = qMax(textWidth, metrics.horizontalAdvance(line));
    }
    const QMargins extra = rendererInsets();
    const int frameInset = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = textWidth + 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

QSize MultilineInputAppearance::minimumSizeHint(const QSize& baseHint) const {
    const QMargins extra = rendererInsets();
    const int frameInset = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

} // namespace animatedwidgets

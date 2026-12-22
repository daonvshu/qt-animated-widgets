#include "animatedwidgets/scrollbars/scrollbar.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h"
#include "animatedwidgets/scrollbars/internal/scrollbarstylepainter.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QTimer>

#include <memory>
#include <typeinfo>

namespace animatedwidgets {

namespace {

bool hasNativeHandleSelector(const QString& customStyleSheet) {
    static const QRegularExpression handleSelector(QStringLiteral(R"(::\s*handle\b)"), QRegularExpression::CaseInsensitiveOption);
    return handleSelector.match(customStyleSheet).hasMatch();
}

} // namespace

struct ScrollBar::Private {
    explicit Private(ScrollBar* owner)
        : m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return QRectF(owner->rect());
            });
        });
    }

    ScrollBarStyle m_scrollBarStyle;
    QString m_customStyleSheet;
    QString m_generatedStyleSheet;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;
    bool m_managedByMultilineInput = false;
    bool m_styleUpdatePending = false;
};

ScrollBar::ScrollBar(QWidget* parent)
    : ScrollBar(Qt::Vertical, parent)
{
}

ScrollBar::ScrollBar(Qt::Orientation orientation, QWidget* parent)
    : QScrollBar(orientation, parent)
    , d(new Private(this))
{
    connect(d->m_pipeline.get(), &SurfacePipeline::effectsChanged, this, [this] {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    });
    applyStyleSheet(*this, d->m_scrollBarStyle);
}

ScrollBar::~ScrollBar() = default;

void ScrollBar::setScrollBarRenderer(const RendererPtr& renderer) {
    const auto previous = scrollBarRenderer();
    d->m_renderer = renderer;
    if (previous != scrollBarRenderer()) {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    }
}

ScrollBar::RendererPtr ScrollBar::scrollBarRenderer() const {
    return d->m_renderer ? d->m_renderer : ScrollBarStylePainter::defaultRenderer();
}

void ScrollBar::resetScrollBarRenderer() {
    setScrollBarRenderer({});
}

SurfacePipeline* ScrollBar::surfacePipeline() const {
    return d->m_pipeline.get();
}

void ScrollBar::setManagedByMultilineInput() {
    d->m_managedByMultilineInput = true;
}

void ScrollBar::syncHandleAnimation() {
    ScrollBarHandleAnimation::apply(*this, d->m_scrollBarStyle, hasNativeHandleSelector(d->m_customStyleSheet),
                                    scrollBarRenderer(), d->m_pipeline.get());
}

const ScrollBarStyle& ScrollBar::scrollBarStyle() const {
    return d->m_scrollBarStyle;
}

void ScrollBar::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_scrollBarStyle = style;
    d->m_scrollBarStyle.idleOpacity = qBound(0.0, style.idleOpacity, 1.0);
    if (d->m_managedByMultilineInput) {
        scheduleStyleUpdate();
        return;
    }

    applyStyleSheet(*this, d->m_scrollBarStyle);
    emit scrollBarStyleChanged();
}

QString ScrollBar::handleNormal() const {
    return d->m_scrollBarStyle.handleNormalCss();
}

void ScrollBar::setHandleNormal(const QString& css) {
    setHandleNormalFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleNormal(const QColor& color) {
    setHandleNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleNormalFill() const {
    return d->m_scrollBarStyle.resolvedHandleNormalFill();
}

void ScrollBar::setHandleNormalFill(const SurfaceFill& fill) {
    if (d->m_scrollBarStyle.resolvedHandleNormalFill() == fill && d->m_scrollBarStyle.hasHandleNormalFill)
        return;

    d->m_scrollBarStyle.setHandleNormalFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handleHover() const {
    return d->m_scrollBarStyle.handleHoverCss();
}

void ScrollBar::setHandleHover(const QString& css) {
    setHandleHoverFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleHover(const QColor& color) {
    setHandleHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleHoverFill() const {
    return d->m_scrollBarStyle.resolvedHandleHoverFill();
}

void ScrollBar::setHandleHoverFill(const SurfaceFill& fill) {
    if (d->m_scrollBarStyle.resolvedHandleHoverFill() == fill && d->m_scrollBarStyle.hasHandleHoverFill)
        return;

    d->m_scrollBarStyle.setHandleHoverFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handlePressed() const {
    return d->m_scrollBarStyle.handlePressedCss();
}

void ScrollBar::setHandlePressed(const QString& css) {
    setHandlePressedFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandlePressed(const QColor& color) {
    setHandlePressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handlePressedFill() const {
    return d->m_scrollBarStyle.resolvedHandlePressedFill();
}

void ScrollBar::setHandlePressedFill(const SurfaceFill& fill) {
    if (d->m_scrollBarStyle.resolvedHandlePressedFill() == fill && d->m_scrollBarStyle.hasHandlePressedFill)
        return;

    d->m_scrollBarStyle.setHandlePressedFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handleDisabled() const {
    return d->m_scrollBarStyle.handleDisabledCss();
}

void ScrollBar::setHandleDisabled(const QString& css) {
    setHandleDisabledFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleDisabled(const QColor& color) {
    setHandleDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleDisabledFill() const {
    return d->m_scrollBarStyle.resolvedHandleDisabledFill();
}

void ScrollBar::setHandleDisabledFill(const SurfaceFill& fill) {
    if (d->m_scrollBarStyle.resolvedHandleDisabledFill() == fill && d->m_scrollBarStyle.hasHandleDisabledFill)
        return;

    d->m_scrollBarStyle.setHandleDisabledFillValue(fill);
    scheduleStyleUpdate();
}

int ScrollBar::extent() const {
    return d->m_scrollBarStyle.extent;
}

void ScrollBar::setExtent(int value) {
    setStyleValue(d->m_scrollBarStyle.extent, value);
}

int ScrollBar::handleThickness() const {
    return d->m_scrollBarStyle.handleThickness;
}

void ScrollBar::setHandleThickness(int value) {
    setStyleValue(d->m_scrollBarStyle.handleThickness, value);
}

int ScrollBar::minimumHandleLength() const {
    return d->m_scrollBarStyle.minimumHandleLength;
}

void ScrollBar::setMinimumHandleLength(int value) {
    setStyleValue(d->m_scrollBarStyle.minimumHandleLength, value);
}

int ScrollBar::cornerRadius() const {
    return d->m_scrollBarStyle.cornerRadius;
}

void ScrollBar::setCornerRadius(int value) {
    setStyleValue(d->m_scrollBarStyle.cornerRadius, value);
}

int ScrollBar::endInset() const {
    return d->m_scrollBarStyle.endInset;
}

void ScrollBar::setEndInset(int value) {
    setStyleValue(d->m_scrollBarStyle.endInset, value);
}

int ScrollBar::animationDuration() const {
    return d->m_scrollBarStyle.animationDuration;
}

void ScrollBar::setAnimationDuration(int duration) {
    setStyleValue(d->m_scrollBarStyle.animationDuration, qMax(0, duration));
}

bool ScrollBar::isAutoHideEnabled() const {
    return d->m_scrollBarStyle.autoHideEnabled;
}

void ScrollBar::setAutoHideEnabled(bool enabled) {
    setStyleValue(d->m_scrollBarStyle.autoHideEnabled, enabled);
}

int ScrollBar::autoHideDelay() const {
    return d->m_scrollBarStyle.autoHideDelay;
}

void ScrollBar::setAutoHideDelay(int delay) {
    setStyleValue(d->m_scrollBarStyle.autoHideDelay, qMax(0, delay));
}

int ScrollBar::autoHideAnimationDuration() const {
    return d->m_scrollBarStyle.autoHideAnimationDuration;
}

void ScrollBar::setAutoHideAnimationDuration(int duration) {
    setStyleValue(d->m_scrollBarStyle.autoHideAnimationDuration, qMax(0, duration));
}

double ScrollBar::idleOpacity() const {
    return d->m_scrollBarStyle.idleOpacity;
}

void ScrollBar::setIdleOpacity(double opacity) {
    setStyleValue(d->m_scrollBarStyle.idleOpacity, qBound(0.0, opacity, 1.0));
}

void ScrollBar::setCustomStyleSheet(const QString& styleSheet) {
    if (d->m_customStyleSheet == styleSheet && this->styleSheet() == d->m_generatedStyleSheet + d->m_customStyleSheet)
        return;

    d->m_customStyleSheet = styleSheet;
    if (d->m_managedByMultilineInput) {
        scheduleStyleUpdate();
        return;
    }

    applyStyleSheet(*this, d->m_scrollBarStyle);
    emit scrollBarStyleChanged();
}

bool ScrollBar::event(QEvent* event) {
    const bool handled = QScrollBar::event(event);
    if ((event->type() == QEvent::StyleChange || event->type() == QEvent::Polish)
        && styleSheet() != d->m_generatedStyleSheet + d->m_customStyleSheet) {
        // The Style Editor appends user rules to the current stylesheet before the first polish.
        const QString incoming = styleSheet();
        d->m_customStyleSheet = incoming.startsWith(d->m_generatedStyleSheet) ? incoming.mid(d->m_generatedStyleSheet.size()) : incoming;
        scheduleStyleUpdate();
    }
    return handled;
}

void ScrollBar::initLayoutOption(ScrollBarLayoutOption& option) const {
    option.orientation = orientation();
    option.extent = d->m_scrollBarStyle.extent;
    option.handleThickness = d->m_scrollBarStyle.handleThickness;
    option.minimumHandleLength = d->m_scrollBarStyle.minimumHandleLength;
    option.cornerRadius = d->m_scrollBarStyle.cornerRadius;
    option.endInset = d->m_scrollBarStyle.endInset;
    option.direction = layoutDirection();
}

void ScrollBar::initPaintOption(ScrollBarPaintOption&) const {
}

void ScrollBar::scheduleStyleUpdate() {
    if (d->m_styleUpdatePending)
        return;

    // Qt writes qproperties during polish. Defer replacing the generated stylesheet until polish is finished.
    d->m_styleUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_styleUpdatePending = false;
        if (!d->m_managedByMultilineInput)
            applyStyleSheet(*this, d->m_scrollBarStyle);
        emit scrollBarStyleChanged();
    });
}

void ScrollBar::installOn(QAbstractScrollArea& area, Qt::Orientations orientations) {
    auto* itemView = qobject_cast<QAbstractItemView*>(&area);
    for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
        if (!orientations.testFlag(orientation))
            continue;

        const bool vertical = orientation == Qt::Vertical;
        // QPlainTextEdit's original vertical bar is wired to its page navigation.
        if (vertical && qobject_cast<QPlainTextEdit*>(&area))
            continue;

        auto* current = vertical ? area.verticalScrollBar() : area.horizontalScrollBar();
        if (typeid(*current) != typeid(QScrollBar))
            continue;

        auto* bar = new ScrollBar(orientation, &area);
        bar->setObjectName(current->objectName());
        bar->setCustomStyleSheet(current->styleSheet());
        if (vertical)
            area.setVerticalScrollBar(bar);
        else
            area.setHorizontalScrollBar(bar);

        if (itemView) {
            // QAbstractScrollArea restores its own connections only after replacing a bar.
            connect(bar, SIGNAL(actionTriggered(int)), itemView, vertical ? SLOT(verticalScrollbarAction(int)) : SLOT(horizontalScrollbarAction(int)));
            connect(bar, SIGNAL(valueChanged(int)), itemView, vertical ? SLOT(verticalScrollbarValueChanged(int)) : SLOT(horizontalScrollbarValueChanged(int)));
        }

        connect(bar, &ScrollBar::scrollBarStyleChanged, &area, [&area] {
            QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
        });
        QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
    }
}

void ScrollBar::applyStyle(QScrollBar& bar, const ScrollBarStyle& style) {
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar))
        scrollBar->setScrollBarStyle(style);
    else
        applyStyleSheet(bar, style);
}

void ScrollBar::applyStyleSheet(QScrollBar& bar, const ScrollBarStyle& style) {
    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int handleInset = extent - thickness;
    const int leadingInset = handleInset / 2;
    const int trailingInset = handleInset - leadingInset;

    const auto fallbackCssColor = [](const SurfaceFill& fill, const QColor& fallback) {
        if (fill.type() == SurfaceFill::Type::Solid && fill.solidColor().isValid()) {
            QColor color = fill.solidColor();
            if (fill.opacity() < 1.0 - 1e-4)
                color.setAlpha(qBound(0, qRound(color.alpha() * fill.opacity()), 255));
            return color.name(QColor::HexArgb);
        }
        return fallback.isValid() ? fallback.name(QColor::HexArgb) : QStringLiteral("transparent");
    };
    const SurfaceFill normalFill = style.resolvedHandleNormalFill();
    const SurfaceFill explicitHover = style.resolvedHandleHoverFill();
    const SurfaceFill explicitPressed = style.resolvedHandlePressedFill();
    const SurfaceFill explicitDisabled = style.resolvedHandleDisabledFill();
    const SurfaceFill hoverFill = !explicitHover.isEmpty()
        ? explicitHover
        : (!normalFill.isEmpty() ? normalFill.adjusted(112) : SurfaceFill::none());
    const SurfaceFill pressedFill = !explicitPressed.isEmpty()
        ? explicitPressed
        : (!explicitHover.isEmpty() ? explicitHover.adjusted(112)
                                    : (!normalFill.isEmpty() ? normalFill.adjusted(124) : SurfaceFill::none()));
    const SurfaceFill disabledFill = !explicitDisabled.isEmpty()
        ? explicitDisabled
        : (!normalFill.isEmpty() ? normalFill.adjusted(100, 0.45) : SurfaceFill::none());

    QString sheet = QStringLiteral(R"(
QScrollBar {
    background: transparent;
    border: none;
}
QScrollBar:vertical {
    width: %1px;
    margin: %2px 0;
}
QScrollBar:horizontal {
    height: %1px;
    margin: 0 %2px;
}
QScrollBar::handle {
    background: %3;
    border: none;
    border-radius: %4px;
}
QScrollBar::handle:vertical {
    min-height: %5px;
    margin: 0 %6px 0 %7px;
}
QScrollBar::handle:horizontal {
    min-width: %5px;
    margin: %7px 0 %6px 0;
}
QScrollBar::handle:hover {
    background: %8;
}
QScrollBar::handle:pressed {
    background: %9;
}
QScrollBar::handle:disabled {
    background: %10;
}
QScrollBar::add-page,
QScrollBar::sub-page {
    background: transparent;
}
QScrollBar::add-line,
QScrollBar::sub-line {
    width: 0;
    height: 0;
    background: transparent;
    border: none;
}
)")
                              .arg(extent)
                              .arg(qMax(0, style.endInset))
                              .arg(fallbackCssColor(normalFill, style.handleNormal))
                              .arg(qBound(0, style.cornerRadius, thickness / 2))
                              .arg(qMax(1, style.minimumHandleLength))
                              .arg(trailingInset)
                              .arg(leadingInset)
                              .arg(fallbackCssColor(hoverFill, style.handleHover))
                              .arg(fallbackCssColor(pressedFill, style.handlePressed))
                              .arg(fallbackCssColor(disabledFill, style.handleDisabled));
    bool useNativeHandle = false;
    RendererPtr renderer = ScrollBarStylePainter::defaultRenderer();
    SurfacePipeline* pipeline = nullptr;
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar)) {
        useNativeHandle = hasNativeHandleSelector(scrollBar->d->m_customStyleSheet);
        renderer = scrollBar->scrollBarRenderer();
        pipeline = scrollBar->surfacePipeline();
        scrollBar->d->m_generatedStyleSheet = sheet;
        sheet += scrollBar->d->m_customStyleSheet;
    }

    if (bar.styleSheet() != sheet) {
        bar.setStyleSheet(sheet);
        bar.setAttribute(Qt::WA_OpaquePaintEvent, false);
        bar.updateGeometry();
    }
    ScrollBarHandleAnimation::apply(bar, style, useNativeHandle, renderer, pipeline);
}

} // namespace animatedwidgets

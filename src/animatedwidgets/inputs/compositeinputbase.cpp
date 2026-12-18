#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"

#include <QApplication>
#include <QPointer>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>

#include <array>
#include <memory>

#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"
#include <QVBoxLayout>

namespace animatedwidgets {

struct CompositeInputBase::Private {
    struct SlotData {
        QWidget* host = nullptr;
        QBoxLayout* layout = nullptr;
        QWidget* divider = nullptr;
        QPointer<QWidget> widget;
    };

    explicit Private(CompositeInputBase* owner)
        : m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
    }

    static constexpr size_t slotIndex(Slot slot) {
        return static_cast<size_t>(slot);
    }

    SlotData& slotData(Slot slot) {
        return m_slots[slotIndex(slot)];
    }

    const SlotData& slotData(Slot slot) const {
        return m_slots[slotIndex(slot)];
    }

    QVBoxLayout* m_layout = nullptr;
    QHBoxLayout* m_middleLayout = nullptr;
    QWidget* m_middleHost = nullptr;
    QWidget* m_editorHost = nullptr;
    QWidget* m_editorWidget = nullptr;
    std::array<SlotData, 4> m_slots;

    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    const SurfaceGeometry* m_activePaintGeometry = nullptr;

    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));

    int m_borderWidth = 1;
    int m_horizontalFrameInset = 0;
    int m_cornerRadius = 6;
    int m_animationDuration = 300;
    bool m_borderVisible = true;
    bool m_drawInputLeftBorder = false;
    bool m_drawInputRightBorder = false;
    bool m_drawInputTopBorder = false;
    bool m_drawInputBottomBorder = false;
    bool m_hasError = false;
    bool m_hovered = false;
};

CompositeInputBase::CompositeInputBase(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    setAttribute(Qt::WA_Hover, true);
    d->m_layout = new QVBoxLayout(this);
    d->m_layout->setSpacing(0);

    const auto makeHost = [this] {
        auto* host = new QWidget(this);
        auto* layout = new QHBoxLayout(host);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        return host;
    };

    const auto makeDivider = [this] {
        auto* divider = new QWidget(this);
        divider->setAttribute(Qt::WA_TransparentForMouseEvents);
        divider->hide();
        return divider;
    };

    const auto initSlot = [&](Slot slot, bool compactHorizontal) -> Private::SlotData& {
        auto& data = d->slotData(slot);
        data.host = makeHost();
        data.layout = static_cast<QBoxLayout*>(data.host->layout());
        if (compactHorizontal)
            data.host->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        data.host->hide();
        data.divider = makeDivider();
        return data;
    };

    auto& topSlot = initSlot(Slot::Top, false);
    d->m_layout->addWidget(topSlot.host);
    d->m_layout->addWidget(topSlot.divider);

    d->m_middleHost = new QWidget(this);
    d->m_middleLayout = new QHBoxLayout(d->m_middleHost);
    d->m_middleLayout->setContentsMargins(0, 0, 0, 0);
    d->m_middleLayout->setSpacing(0);

    auto& leadingSlot = initSlot(Slot::Leading, true);
    d->m_editorHost = makeHost();
    auto& trailingSlot = initSlot(Slot::Trailing, true);

    d->m_middleLayout->addWidget(leadingSlot.host);
    d->m_middleLayout->addWidget(leadingSlot.divider);
    d->m_middleLayout->addWidget(d->m_editorHost);
    d->m_middleLayout->addWidget(trailingSlot.divider);
    d->m_middleLayout->addWidget(trailingSlot.host);
    d->m_layout->addWidget(d->m_middleHost, 1);

    auto& bottomSlot = initSlot(Slot::Bottom, false);
    d->m_layout->addWidget(bottomSlot.divider);
    d->m_layout->addWidget(bottomSlot.host);

    updateFrameMargins();
    updateDividers();

    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);

    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this,
            [this] { emit currentBorderColorChanged(currentBorderColor()); });
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* current) {
        if ((old && isAncestorOf(old)) || (current && isAncestorOf(current)))
            refreshState();
    });
    refreshState(true);
}

CompositeInputBase::~CompositeInputBase() {
    disconnect(qApp, nullptr, this, nullptr);
}

QWidget* CompositeInputBase::topWidget() const {
    return slotWidget(Slot::Top);
}

QWidget* CompositeInputBase::bottomWidget() const {
    return slotWidget(Slot::Bottom);
}

QWidget* CompositeInputBase::leadingWidget() const {
    return slotWidget(Slot::Leading);
}

QWidget* CompositeInputBase::trailingWidget() const {
    return slotWidget(Slot::Trailing);
}

void CompositeInputBase::setTopWidget(QWidget* widget) {
    setSlotWidget(Slot::Top, widget);
}

void CompositeInputBase::setBottomWidget(QWidget* widget) {
    setSlotWidget(Slot::Bottom, widget);
}

void CompositeInputBase::setLeadingWidget(QWidget* widget) {
    setSlotWidget(Slot::Leading, widget);
}

void CompositeInputBase::setTrailingWidget(QWidget* widget) {
    setSlotWidget(Slot::Trailing, widget);
}

QWidget* CompositeInputBase::slotWidget(Slot slot) const {
    return d->slotData(slot).widget;
}

QWidget* CompositeInputBase::slotHost(Slot slot) const {
    return d->slotData(slot).host;
}

QBoxLayout* CompositeInputBase::slotLayout(Slot slot) const {
    return d->slotData(slot).layout;
}

void CompositeInputBase::setSlotWidget(Slot slot, QWidget* widget) {
    auto& target = d->slotData(slot);
    QWidget* previous = target.widget;
    if (widget == previous)
        return;

    if (widget) {
        if (widget == this || widget == d->m_editorWidget || widget == d->m_editorHost
            || widget == d->m_middleHost || widget->isAncestorOf(this))
            return;

        for (size_t i = 0; i < d->m_slots.size(); ++i) {
            const auto& entry = d->m_slots[i];
            if (widget == entry.host || widget == entry.divider)
                return;
            if (i != Private::slotIndex(slot) && widget == entry.widget)
                return;
        }
    }

    if (widget) {
        if (widget->parentWidget() && widget->parentWidget()->layout())
            widget->parentWidget()->layout()->removeWidget(widget);
        widget->setParent(target.host);
    }

    if (previous) {
        target.layout->removeWidget(previous);
        previous->hide();
        previous->deleteLater();
    }

    target.widget = widget;

    if (widget) {
        target.layout->addWidget(widget);
        widget->show();
    }

    target.host->setVisible(widget != nullptr);
    updateDividers();
    updateGeometry();
    refreshState();
}

void CompositeInputBase::setEditorWidget(QWidget* editor) {
    if (!editor || d->m_editorWidget)
        return;
    d->m_editorWidget = editor;
    editor->setParent(d->m_editorHost);
    d->m_editorHost->layout()->addWidget(editor);
    updateGeometry();
}

void CompositeInputBase::setSlotMargins(const QMargins& top, const QMargins& bottom) {
    d->slotData(Slot::Top).layout->setContentsMargins(top);
    d->slotData(Slot::Bottom).layout->setContentsMargins(bottom);
    updateGeometry();
}

void CompositeInputBase::setHorizontalFrameInset(int extra) {
    d->m_horizontalFrameInset = qMax(0, extra);
    updateFrameMargins();
}

bool CompositeInputBase::hasError() const {
    return d->m_hasError;
}

void CompositeInputBase::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    refreshState();
    emit hasErrorChanged(error);
}

QColor CompositeInputBase::borderNormal() const {
    return d->m_normalBorderColor;
}

void CompositeInputBase::setBorderNormal(const QColor& color) {
    d->m_normalBorderColor = color;
    refreshState();
}

QColor CompositeInputBase::borderHover() const {
    return d->m_hoverBorderColor;
}

void CompositeInputBase::setBorderHover(const QColor& color) {
    d->m_hoverBorderColor = color;
    refreshState();
}

QColor CompositeInputBase::borderFocus() const {
    return d->m_focusBorderColor;
}

void CompositeInputBase::setBorderFocus(const QColor& color) {
    d->m_focusBorderColor = color;
    refreshState();
}

QColor CompositeInputBase::borderError() const {
    return d->m_errorBorderColor;
}

void CompositeInputBase::setBorderError(const QColor& color) {
    d->m_errorBorderColor = color;
    refreshState();
}

QColor CompositeInputBase::borderDisabled() const {
    return d->m_disabledBorderColor;
}

void CompositeInputBase::setBorderDisabled(const QColor& color) {
    d->m_disabledBorderColor = color;
    refreshState();
}

QColor CompositeInputBase::currentBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QString CompositeInputBase::backgroundNormal() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void CompositeInputBase::setBackgroundNormal(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Normal, css))
        refreshState();
}

void CompositeInputBase::setBackgroundNormal(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Normal, color))
        refreshState();
}

void CompositeInputBase::setBackgroundNormal(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshState();
}

QString CompositeInputBase::backgroundHover() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void CompositeInputBase::setBackgroundHover(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Hover, css))
        refreshState();
}

void CompositeInputBase::setBackgroundHover(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Hover, color))
        refreshState();
}

void CompositeInputBase::setBackgroundHover(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshState();
}

QString CompositeInputBase::backgroundFocus() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void CompositeInputBase::setBackgroundFocus(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Focus, css))
        refreshState();
}

void CompositeInputBase::setBackgroundFocus(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Focus, color))
        refreshState();
}

void CompositeInputBase::setBackgroundFocus(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshState();
}

QString CompositeInputBase::backgroundError() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void CompositeInputBase::setBackgroundError(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Error, css))
        refreshState();
}

void CompositeInputBase::setBackgroundError(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Error, color))
        refreshState();
}

void CompositeInputBase::setBackgroundError(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshState();
}

QString CompositeInputBase::backgroundDisabled() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void CompositeInputBase::setBackgroundDisabled(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Disabled, css))
        refreshState();
}

void CompositeInputBase::setBackgroundDisabled(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Disabled, color))
        refreshState();
}

void CompositeInputBase::setBackgroundDisabled(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshState();
}

int CompositeInputBase::borderWidth() const {
    return d->m_borderWidth;
}

void CompositeInputBase::setBorderWidth(int width) {
    d->m_borderWidth = qMax(0, width);
    updateFrameMargins();
    updateDividers();
    update();
}

bool CompositeInputBase::isBorderVisible() const {
    return d->m_borderVisible;
}

void CompositeInputBase::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateFrameMargins();
    updateDividers();
    update();
}

int CompositeInputBase::cornerRadius() const {
    return d->m_cornerRadius;
}

void CompositeInputBase::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

bool CompositeInputBase::drawInputLeftBorder() const {
    return d->m_drawInputLeftBorder;
}

void CompositeInputBase::setDrawInputLeftBorder(bool draw) {
    d->m_drawInputLeftBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputRightBorder() const {
    return d->m_drawInputRightBorder;
}

void CompositeInputBase::setDrawInputRightBorder(bool draw) {
    d->m_drawInputRightBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputTopBorder() const {
    return d->m_drawInputTopBorder;
}

void CompositeInputBase::setDrawInputTopBorder(bool draw) {
    d->m_drawInputTopBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputBottomBorder() const {
    return d->m_drawInputBottomBorder;
}

void CompositeInputBase::setDrawInputBottomBorder(bool draw) {
    d->m_drawInputBottomBorder = draw;
    updateDividers();
}

int CompositeInputBase::spacing() const {
    return d->m_layout->spacing();
}

void CompositeInputBase::setSpacing(int spacing) {
    const int value = qMax(0, spacing);
    d->m_layout->setSpacing(value);
    d->m_middleLayout->setSpacing(value);
}

int CompositeInputBase::animationDuration() const {
    return d->m_animationDuration;
}

void CompositeInputBase::setAnimationDuration(int duration) {
    d->m_animationDuration = qMax(0, duration);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshState(true);
}

GlassStyle CompositeInputBase::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void CompositeInputBase::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool CompositeInputBase::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void CompositeInputBase::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double CompositeInputBase::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void CompositeInputBase::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double CompositeInputBase::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void CompositeInputBase::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor CompositeInputBase::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void CompositeInputBase::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double CompositeInputBase::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void CompositeInputBase::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double CompositeInputBase::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void CompositeInputBase::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double CompositeInputBase::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void CompositeInputBase::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool CompositeInputBase::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void CompositeInputBase::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor CompositeInputBase::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void CompositeInputBase::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool CompositeInputBase::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void CompositeInputBase::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* CompositeInputBase::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* CompositeInputBase::surfacePipeline() const {
    return d->m_pipeline.get();
}

void CompositeInputBase::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QColor CompositeInputBase::targetBorderColor() const {
    if (!isEnabled())
        return d->m_disabledBorderColor;
    if (d->m_hasError)
        return d->m_errorBorderColor;
    QWidget* focused = QApplication::focusWidget();
    if (focused && isAncestorOf(focused))
        return d->m_focusBorderColor;
    if (d->m_hovered)
        return d->m_hoverBorderColor;
    return d->m_normalBorderColor;
}

QColor CompositeInputBase::targetBackgroundColor() const {
    QWidget* focused = QApplication::focusWidget();
    const bool hasChildFocus = focused && isAncestorOf(focused);
    const SurfaceFill fill = d->m_backgroundFill.resolve(isEnabled(), d->m_hasError, hasChildFocus, d->m_hovered);
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void CompositeInputBase::refreshState(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, targetBorderColor(), immediate || !isVisible());
    QWidget* focused = QApplication::focusWidget();
    const bool hasChildFocus = focused && isAncestorOf(focused);
    d->m_backgroundFill.refresh(isEnabled(), d->m_hasError, hasChildFocus, d->m_hovered, immediate);
}

void CompositeInputBase::updateFrameMargins() {
    const int frame = d->m_borderVisible ? d->m_borderWidth : 0;
    const QMargins styled = WidgetMarginUtils::styleMargins(*this);
    d->m_layout->setContentsMargins(frame + d->m_horizontalFrameInset + styled.left(),
                                    frame + styled.top(),
                                    frame + d->m_horizontalFrameInset + styled.right(),
                                    frame + styled.bottom());
    updateGeometry();
}

void CompositeInputBase::updateDividers() {
    const bool visible = d->m_borderVisible && d->m_borderWidth > 0;
    const bool leftToRight = layoutDirection() == Qt::LeftToRight;
    auto& leading = d->slotData(Slot::Leading);
    auto& trailing = d->slotData(Slot::Trailing);
    auto& top = d->slotData(Slot::Top);
    auto& bottom = d->slotData(Slot::Bottom);

    leading.divider->setFixedWidth(d->m_borderWidth);
    trailing.divider->setFixedWidth(d->m_borderWidth);
    top.divider->setFixedHeight(d->m_borderWidth);
    bottom.divider->setFixedHeight(d->m_borderWidth);

    leading.divider->setVisible(visible && leading.widget && (leftToRight ? d->m_drawInputLeftBorder : d->m_drawInputRightBorder));
    trailing.divider->setVisible(visible && trailing.widget && (leftToRight ? d->m_drawInputRightBorder : d->m_drawInputLeftBorder));
    top.divider->setVisible(visible && top.widget && d->m_drawInputTopBorder);
    bottom.divider->setVisible(visible && bottom.widget && d->m_drawInputBottomBorder);

    updateGeometry();
    update();
}

bool CompositeInputBase::event(QEvent* event) {
    if (event->type() == QEvent::Enter)
        d->m_hovered = true;
    if (event->type() == QEvent::Leave)
        d->m_hovered = false;
    const bool handled = QWidget::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::EnabledChange:
            refreshState();
            break;
        case QEvent::LayoutDirectionChange:
            updateDividers();
            break;
        case QEvent::StyleChange:
            updateFrameMargins();
            update();
            break;
        default:
            break;
    }
    return handled;
}

void CompositeInputBase::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const QRectF bounds(rect());
    const qreal strokeWidth = (d->m_borderVisible && d->m_borderWidth > 0) ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, bounds, currentBorderColor(), strokeWidth);
    const SurfaceGeometry geometry = SurfaceGeometry::fromRect(bounds, d->m_cornerRadius, false, strokeWidth, border.rect);

    d->m_activePaintGeometry = &geometry;
    drawFrame(painter, bounds);
    d->m_activePaintGeometry = nullptr;

    if (d->m_borderVisible && d->m_borderWidth > 0)
        drawDividers(painter);

    if (d->m_pipeline && !geometry.isEmpty())
        d->m_pipeline->paintAfterContent(painter, geometry);
}

void CompositeInputBase::drawFrame(QPainter& painter, const QRectF& rect) {
    if (rect.isEmpty())
        return;

    painter.setRenderHint(QPainter::Antialiasing);
    const qreal strokeWidth = (d->m_borderVisible && d->m_borderWidth > 0) ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, rect, currentBorderColor(), strokeWidth);
    const SurfaceGeometry geometry = (d->m_activePaintGeometry && d->m_activePaintGeometry->outerRect() == rect)
        ? *d->m_activePaintGeometry
        : SurfaceGeometry::fromRect(rect, d->m_cornerRadius, false, strokeWidth, border.rect);

    d->m_pipeline->paintBeforeContent(
        painter, geometry,
        [this, &geometry](QPainter& targetPainter) {
            d->m_backgroundFill.paint(targetPainter, geometry.effectiveFillRect(), d->m_cornerRadius);
        },
        [this, &border, &geometry](QPainter& targetPainter) {
            if (border.pen.style() != Qt::NoPen) {
                targetPainter.setBrush(Qt::NoBrush);
                targetPainter.setPen(border.pen);
                targetPainter.drawRoundedRect(geometry.effectiveFillRect(), d->m_cornerRadius, d->m_cornerRadius);
            }
        });
}

void CompositeInputBase::drawDividers(QPainter& painter) {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(currentBorderColor(), d->m_borderWidth));

    for (const Slot slot : {Slot::Leading, Slot::Trailing}) {
        const QWidget* divider = d->slotData(slot).divider;
        if (divider->isHidden())
            continue;
        const QPoint origin = divider->mapTo(this, QPoint(0, 0));
        const qreal x = origin.x() + divider->width() / 2.0;
        const qreal top = d->m_middleHost->mapTo(this, QPoint(0, 0)).y();
        painter.drawLine(QPointF(x, top), QPointF(x, top + d->m_middleHost->height()));
    }

    for (const Slot slot : {Slot::Top, Slot::Bottom}) {
        const QWidget* divider = d->slotData(slot).divider;
        if (divider->isHidden())
            continue;
        const QPoint origin = divider->mapTo(this, QPoint(0, 0));
        const qreal y = origin.y() + divider->height() / 2.0;
        painter.drawLine(QPointF(origin.x(), y), QPointF(origin.x() + divider->width(), y));
    }
}

QColor CompositeInputBase::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

} // namespace animatedwidgets

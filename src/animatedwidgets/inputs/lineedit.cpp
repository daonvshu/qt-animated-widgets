#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/utils/inputcontextmenu.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>

#include <memory>

#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

namespace animatedwidgets {

struct LineEdit::Private {
    explicit Private(LineEdit* owner)
        : m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_glass(std::make_unique<GlassSurface>(owner))
    {
    }

    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<GlassSurface> m_glass;
    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));
    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));
    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    bool m_hasError = false;
    bool m_hovered = false;
};

LineEdit::LineEdit(QWidget* parent)
    : QLineEdit(parent)
    , d(new Private(this))
{
    setFrame(false);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::ClickFocus);
    setAttribute(Qt::WA_Hover, true);
    QSizePolicy policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    setSizePolicy(policy);
    LineEdit::updateContentMargins();
    InputContextMenu::install(this);
    connect(this, &QLineEdit::returnPressed, this, &QLineEdit::clearFocus, Qt::QueuedConnection);
    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    updateTextPalette();
    refreshInputState(true);
}

LineEdit::~LineEdit() = default;

bool LineEdit::hasError() const {
    return d->m_hasError;
}

void LineEdit::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    refreshInputState();
    emit hasErrorChanged(error);
}

QColor LineEdit::borderNormal() const {
    return d->m_normalBorderColor;
}

void LineEdit::setBorderNormal(const QColor& color) {
    d->m_normalBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderHover() const {
    return d->m_hoverBorderColor;
}

void LineEdit::setBorderHover(const QColor& color) {
    d->m_hoverBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderFocus() const {
    return d->m_focusBorderColor;
}

void LineEdit::setBorderFocus(const QColor& color) {
    d->m_focusBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderError() const {
    return d->m_errorBorderColor;
}

void LineEdit::setBorderError(const QColor& color) {
    d->m_errorBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderDisabled() const {
    return d->m_disabledBorderColor;
}

void LineEdit::setBorderDisabled(const QColor& color) {
    d->m_disabledBorderColor = color;
    refreshInputState();
}

QString LineEdit::backgroundNormal() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void LineEdit::setBackgroundNormal(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Normal, css))
        refreshInputState();
}

void LineEdit::setBackgroundNormal(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Normal, color))
        refreshInputState();
}

void LineEdit::setBackgroundNormal(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshInputState();
}

QString LineEdit::backgroundHover() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void LineEdit::setBackgroundHover(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Hover, css))
        refreshInputState();
}

void LineEdit::setBackgroundHover(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Hover, color))
        refreshInputState();
}

void LineEdit::setBackgroundHover(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshInputState();
}

QString LineEdit::backgroundFocus() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void LineEdit::setBackgroundFocus(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Focus, css))
        refreshInputState();
}

void LineEdit::setBackgroundFocus(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Focus, color))
        refreshInputState();
}

void LineEdit::setBackgroundFocus(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshInputState();
}

QString LineEdit::backgroundError() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void LineEdit::setBackgroundError(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Error, css))
        refreshInputState();
}

void LineEdit::setBackgroundError(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Error, color))
        refreshInputState();
}

void LineEdit::setBackgroundError(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshInputState();
}

QString LineEdit::backgroundDisabled() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void LineEdit::setBackgroundDisabled(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Disabled, css))
        refreshInputState();
}

void LineEdit::setBackgroundDisabled(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Disabled, color))
        refreshInputState();
}

void LineEdit::setBackgroundDisabled(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshInputState();
}

QColor LineEdit::textColor() const {
    return d->m_textColor;
}

void LineEdit::setTextColor(const QColor& color) {
    d->m_textColor = color;
    updateTextPalette();
}

QColor LineEdit::disabledTextColor() const {
    return d->m_disabledTextColor;
}

void LineEdit::setDisabledTextColor(const QColor& color) {
    d->m_disabledTextColor = color;
    updateTextPalette();
}

int LineEdit::borderWidth() const {
    return d->m_borderWidth;
}

void LineEdit::setBorderWidth(int width) {
    d->m_borderWidth = qMax(0, width);
    updateGeometry();
    update();
}

bool LineEdit::isBorderVisible() const {
    return d->m_borderVisible;
}

void LineEdit::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateGeometry();
    update();
}

int LineEdit::cornerRadius() const {
    return d->m_cornerRadius;
}

void LineEdit::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

int LineEdit::contentPadding() const {
    return d->m_contentPadding;
}

void LineEdit::setContentPadding(int padding) {
    d->m_contentPadding = qMax(0, padding);
    updateContentMargins();
    updateGeometry();
}

void LineEdit::updateContentMargins() {
    setTextMargins(d->m_contentPadding, 0, d->m_contentPadding, 0);
}

int LineEdit::animationDuration() const {
    return d->m_animationDuration;
}

void LineEdit::setAnimationDuration(int duration) {
    d->m_animationDuration = qMax(0, duration);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshInputState(true);
}

GlassStyle LineEdit::glassStyle() const {
    return d->m_glass->glassStyle();
}

void LineEdit::setGlassStyle(const GlassStyle& style) {
    d->m_glass->setGlassStyle(style);
}

bool LineEdit::isGlassEnabled() const {
    return d->m_glass->isEnabled();
}

void LineEdit::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double LineEdit::glassBlurRadius() const {
    return d->m_glass->blurRadius();
}

void LineEdit::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double LineEdit::glassDownsampleRatio() const {
    return d->m_glass->downsampleRatio();
}

void LineEdit::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor LineEdit::glassTint() const {
    return d->m_glass->tint();
}

void LineEdit::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double LineEdit::glassSaturation() const {
    return d->m_glass->saturation();
}

void LineEdit::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double LineEdit::glassBrightness() const {
    return d->m_glass->brightness();
}

void LineEdit::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double LineEdit::glassHue() const {
    return d->m_glass->hueDegrees();
}

void LineEdit::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool LineEdit::glassEdgeHighlight() const {
    return d->m_glass->edgeHighlight();
}

void LineEdit::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor LineEdit::glassEdgeHighlightColor() const {
    return d->m_glass->edgeHighlightColor();
}

void LineEdit::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool LineEdit::isGlassRealtime() const {
    return d->m_glass->isRealtime();
}

void LineEdit::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* LineEdit::glassSurface() const {
    return d->m_glass.get();
}

void LineEdit::refreshGlassBackdrop() {
    d->m_glass->refreshBackdrop();
}

QSize LineEdit::sizeHint() const {
    const QString content = !text().isEmpty() ? displayText() : placeholderText();
    const int textWidth = content.isEmpty() ? 0 : QFontMetrics(font()).horizontalAdvance(content);
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = textWidth + textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    return QSize(qMax(1, width), QLineEdit::sizeHint().height());
}

QSize LineEdit::minimumSizeHint() const {
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    return QSize(qMax(1, width), QLineEdit::minimumSizeHint().height());
}

QColor LineEdit::targetBorderColor() const {
    if (!isEnabled())
        return d->m_disabledBorderColor;
    if (d->m_hasError)
        return d->m_errorBorderColor;
    if (hasFocus())
        return d->m_focusBorderColor;
    if (d->m_hovered)
        return d->m_hoverBorderColor;
    return d->m_normalBorderColor;
}

QColor LineEdit::targetBackgroundColor() const {
    const SurfaceFill fill = d->m_backgroundFill.resolve(isEnabled(), d->m_hasError, hasFocus(), d->m_hovered);
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void LineEdit::refreshInputState(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, targetBorderColor(), immediate || !isVisible());
    d->m_backgroundFill.refresh(isEnabled(), d->m_hasError, hasFocus(), d->m_hovered, immediate);
}

void LineEdit::updateTextPalette() {
    QPalette colors = palette();
    const QColor transparent(0, 0, 0, 0);
    colors.setColor(QPalette::Active, QPalette::Base, transparent);
    colors.setColor(QPalette::Inactive, QPalette::Base, transparent);
    colors.setColor(QPalette::Disabled, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, d->m_disabledTextColor);
    setPalette(colors);
}

bool LineEdit::event(QEvent* event) {
    if (event->type() == QEvent::Enter)
        d->m_hovered = true;
    if (event->type() == QEvent::Leave)
        d->m_hovered = false;
    const bool handled = QLineEdit::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshInputState();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            updateTextPalette();
            break;
        default:
            break;
    }
    return handled;
}

void LineEdit::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    drawFrame(painter, QRectF(rect()));
    painter.end();
    QLineEdit::paintEvent(event);
}

void LineEdit::drawFrame(QPainter& painter, const QRectF& rect) {
    painter.setRenderHint(QPainter::Antialiasing);
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->paintBackdrop(painter, rect, d->m_cornerRadius);
    const auto border = PaintUtils::borderStroke(painter, rect, animatedBorderColor(), d->m_borderVisible ? d->m_borderWidth : 0);
    d->m_backgroundFill.paint(painter, border.rect, d->m_cornerRadius);
    if (border.pen.style() != Qt::NoPen) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(border.pen);
        painter.drawRoundedRect(border.rect, d->m_cornerRadius, d->m_cornerRadius);
    }
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->paintEdgeHighlight(painter, rect, d->m_cornerRadius, d->m_borderVisible && d->m_borderWidth > 0 ? d->m_borderWidth : 1.0);
}

QColor LineEdit::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor LineEdit::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

} // namespace animatedwidgets

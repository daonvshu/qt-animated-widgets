#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/multilineinputappearance.h"
#include "animatedwidgets/utils/inputcontextmenu.h"

#include <QMargins>
#include <QPaintEvent>
#include <QPainter>
#include <QTextDocument>

#include <utility>

namespace animatedwidgets {

struct PlainTextEdit::Private {
    explicit Private(PlainTextEdit* owner, std::function<void(const QMargins&)> applyMargin)
        : m_appearance(owner, std::move(applyMargin))
    {
    }

    MultilineInputAppearance m_appearance;
};

PlainTextEdit::PlainTextEdit(QWidget* parent)
    : QPlainTextEdit(parent)
    , d(new Private(this, [this](const QMargins& margins) {
        setViewportMargins(margins);
        document()->setDocumentMargin(0);
    }))
{
    setFocusPolicy(Qt::ClickFocus);
    d->m_appearance.initialize();
    InputContextMenu::install(this);
}

PlainTextEdit::~PlainTextEdit() = default;

void PlainTextEdit::setInputRenderer(const RendererPtr& renderer) {
    d->m_appearance.setInputRenderer(renderer);
}

PlainTextEdit::RendererPtr PlainTextEdit::inputRenderer() const {
    return d->m_appearance.inputRenderer();
}

void PlainTextEdit::resetInputRenderer() {
    d->m_appearance.resetInputRenderer();
}

QString PlainTextEdit::styleRole() const {
    return d->m_appearance.styleRole();
}

void PlainTextEdit::setStyleRole(const QString& role) {
    d->m_appearance.setStyleRole(role);
}

ThemeContext* PlainTextEdit::themeContext() const {
    return d->m_appearance.themeContext();
}

void PlainTextEdit::setThemeContext(ThemeContext* context) {
    d->m_appearance.setThemeContext(context);
}

const ThemeBinding* PlainTextEdit::themeBinding() const {
    return d->m_appearance.themeBinding();
}

void PlainTextEdit::resetThemeOverrides() {
    d->m_appearance.resetThemeOverrides();
}

void PlainTextEdit::clearCornerRadiusOverride() {
    d->m_appearance.clearCornerRadiusOverride();
}

void PlainTextEdit::clearBorderWidthOverride() {
    d->m_appearance.clearBorderWidthOverride();
}

void PlainTextEdit::clearAnimationDurationOverride() {
    d->m_appearance.clearAnimationDurationOverride();
}

void PlainTextEdit::clearGlassOverride() {
    d->m_appearance.clearGlassOverride();
}

void PlainTextEdit::clearRendererOverride() {
    d->m_appearance.clearRendererOverride();
}

void PlainTextEdit::resetEffectOverrides(const QString& effectId) {
    d->m_appearance.resetEffectOverrides(effectId);
}

bool PlainTextEdit::hasError() const {
    return d->m_appearance.hasError();
}

void PlainTextEdit::setHasError(bool error) {
    if (d->m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor PlainTextEdit::borderNormal() const {
    return d->m_appearance.borderNormal();
}

void PlainTextEdit::setBorderNormal(const QColor& color) {
    d->m_appearance.setBorderNormal(color);
}

QColor PlainTextEdit::borderHover() const {
    return d->m_appearance.borderHover();
}

void PlainTextEdit::setBorderHover(const QColor& color) {
    d->m_appearance.setBorderHover(color);
}

QColor PlainTextEdit::borderFocus() const {
    return d->m_appearance.borderFocus();
}

void PlainTextEdit::setBorderFocus(const QColor& color) {
    d->m_appearance.setBorderFocus(color);
}

QColor PlainTextEdit::borderError() const {
    return d->m_appearance.borderError();
}

void PlainTextEdit::setBorderError(const QColor& color) {
    d->m_appearance.setBorderError(color);
}

QColor PlainTextEdit::borderDisabled() const {
    return d->m_appearance.borderDisabled();
}

void PlainTextEdit::setBorderDisabled(const QColor& color) {
    d->m_appearance.setBorderDisabled(color);
}

QString PlainTextEdit::backgroundNormal() const {
    return d->m_appearance.backgroundNormal();
}

void PlainTextEdit::setBackgroundNormal(const QString& css) {
    d->m_appearance.setBackgroundNormal(css);
}

void PlainTextEdit::setBackgroundNormal(const QColor& color) {
    d->m_appearance.setBackgroundNormal(color);
}

void PlainTextEdit::setBackgroundNormal(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundNormal(fill);
}

QString PlainTextEdit::backgroundHover() const {
    return d->m_appearance.backgroundHover();
}

void PlainTextEdit::setBackgroundHover(const QString& css) {
    d->m_appearance.setBackgroundHover(css);
}

void PlainTextEdit::setBackgroundHover(const QColor& color) {
    d->m_appearance.setBackgroundHover(color);
}

void PlainTextEdit::setBackgroundHover(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundHover(fill);
}

QString PlainTextEdit::backgroundFocus() const {
    return d->m_appearance.backgroundFocus();
}

void PlainTextEdit::setBackgroundFocus(const QString& css) {
    d->m_appearance.setBackgroundFocus(css);
}

void PlainTextEdit::setBackgroundFocus(const QColor& color) {
    d->m_appearance.setBackgroundFocus(color);
}

void PlainTextEdit::setBackgroundFocus(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundFocus(fill);
}

QString PlainTextEdit::backgroundError() const {
    return d->m_appearance.backgroundError();
}

void PlainTextEdit::setBackgroundError(const QString& css) {
    d->m_appearance.setBackgroundError(css);
}

void PlainTextEdit::setBackgroundError(const QColor& color) {
    d->m_appearance.setBackgroundError(color);
}

void PlainTextEdit::setBackgroundError(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundError(fill);
}

QString PlainTextEdit::backgroundDisabled() const {
    return d->m_appearance.backgroundDisabled();
}

void PlainTextEdit::setBackgroundDisabled(const QString& css) {
    d->m_appearance.setBackgroundDisabled(css);
}

void PlainTextEdit::setBackgroundDisabled(const QColor& color) {
    d->m_appearance.setBackgroundDisabled(color);
}

void PlainTextEdit::setBackgroundDisabled(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundDisabled(fill);
}

QColor PlainTextEdit::textColor() const {
    return d->m_appearance.textColor();
}

void PlainTextEdit::setTextColor(const QColor& color) {
    d->m_appearance.setTextColor(color);
}

QColor PlainTextEdit::disabledTextColor() const {
    return d->m_appearance.disabledTextColor();
}

void PlainTextEdit::setDisabledTextColor(const QColor& color) {
    d->m_appearance.setDisabledTextColor(color);
}

int PlainTextEdit::borderWidth() const {
    return d->m_appearance.borderWidth();
}

void PlainTextEdit::setBorderWidth(int width) {
    d->m_appearance.setBorderWidth(width);
}

bool PlainTextEdit::isBorderVisible() const {
    return d->m_appearance.isBorderVisible();
}

void PlainTextEdit::setBorderVisible(bool visible) {
    d->m_appearance.setBorderVisible(visible);
}

int PlainTextEdit::cornerRadius() const {
    return d->m_appearance.cornerRadius();
}

void PlainTextEdit::setCornerRadius(int radius) {
    d->m_appearance.setCornerRadius(radius);
}

int PlainTextEdit::contentPadding() const {
    return d->m_appearance.contentPadding();
}

void PlainTextEdit::setContentPadding(int padding) {
    d->m_appearance.setContentPadding(padding);
}

int PlainTextEdit::animationDuration() const {
    return d->m_appearance.animationDuration();
}

void PlainTextEdit::setAnimationDuration(int duration) {
    d->m_appearance.setAnimationDuration(duration);
}

const ScrollBarStyle& PlainTextEdit::scrollBarStyle() const {
    return d->m_appearance.scrollBarStyle();
}

void PlainTextEdit::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_appearance.setScrollBarStyle(style);
}

QString PlainTextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void PlainTextEdit::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void PlainTextEdit::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PlainTextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void PlainTextEdit::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void PlainTextEdit::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PlainTextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void PlainTextEdit::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void PlainTextEdit::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PlainTextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void PlainTextEdit::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void PlainTextEdit::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void PlainTextEdit::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void PlainTextEdit::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void PlainTextEdit::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void PlainTextEdit::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void PlainTextEdit::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void PlainTextEdit::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool PlainTextEdit::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void PlainTextEdit::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void PlainTextEdit::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void PlainTextEdit::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double PlainTextEdit::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void PlainTextEdit::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

GlassStyle PlainTextEdit::glassStyle() const {
    return d->m_appearance.glassStyle();
}

void PlainTextEdit::setGlassStyle(const GlassStyle& style) {
    d->m_appearance.setGlassStyle(style);
}

bool PlainTextEdit::isGlassEnabled() const {
    return d->m_appearance.isGlassEnabled();
}

void PlainTextEdit::setGlassEnabled(bool enabled) {
    d->m_appearance.setGlassEnabled(enabled);
}

double PlainTextEdit::glassBlurRadius() const {
    return d->m_appearance.glassBlurRadius();
}

void PlainTextEdit::setGlassBlurRadius(double radius) {
    d->m_appearance.setGlassBlurRadius(radius);
}

double PlainTextEdit::glassDownsampleRatio() const {
    return d->m_appearance.glassDownsampleRatio();
}

void PlainTextEdit::setGlassDownsampleRatio(double ratio) {
    d->m_appearance.setGlassDownsampleRatio(ratio);
}

QColor PlainTextEdit::glassTint() const {
    return d->m_appearance.glassTint();
}

void PlainTextEdit::setGlassTint(const QColor& color) {
    d->m_appearance.setGlassTint(color);
}

double PlainTextEdit::glassSaturation() const {
    return d->m_appearance.glassSaturation();
}

void PlainTextEdit::setGlassSaturation(double saturation) {
    d->m_appearance.setGlassSaturation(saturation);
}

double PlainTextEdit::glassBrightness() const {
    return d->m_appearance.glassBrightness();
}

void PlainTextEdit::setGlassBrightness(double brightness) {
    d->m_appearance.setGlassBrightness(brightness);
}

double PlainTextEdit::glassHue() const {
    return d->m_appearance.glassHue();
}

void PlainTextEdit::setGlassHue(double degrees) {
    d->m_appearance.setGlassHue(degrees);
}

bool PlainTextEdit::glassEdgeHighlight() const {
    return d->m_appearance.glassEdgeHighlight();
}

void PlainTextEdit::setGlassEdgeHighlight(bool enabled) {
    d->m_appearance.setGlassEdgeHighlight(enabled);
}

QColor PlainTextEdit::glassEdgeHighlightColor() const {
    return d->m_appearance.glassEdgeHighlightColor();
}

void PlainTextEdit::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_appearance.setGlassEdgeHighlightColor(color);
}

bool PlainTextEdit::isGlassRealtime() const {
    return d->m_appearance.isGlassRealtime();
}

void PlainTextEdit::setGlassRealtime(bool realtime) {
    d->m_appearance.setGlassRealtime(realtime);
}

GlassSurface* PlainTextEdit::glassSurface() const {
    return d->m_appearance.glassSurface();
}

SurfacePipeline* PlainTextEdit::surfacePipeline() const {
    return d->m_appearance.surfacePipeline();
}

void PlainTextEdit::refreshGlassBackdrop() {
    d->m_appearance.refreshGlassBackdrop();
}

QSize PlainTextEdit::sizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.sizeHint(QPlainTextEdit::sizeHint(), toPlainText(), placeholderText());
}

QSize PlainTextEdit::minimumSizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.minimumSizeHint(QPlainTextEdit::minimumSizeHint());
}

bool PlainTextEdit::event(QEvent* event) {
    if (event->type() == QEvent::Paint) {
        const auto renderer = inputRenderer();
        InputPaintOption option;
        initLayoutOption(option);
        option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
        initPaintOption(option);

        QPainter painter(this);
        d->m_appearance.paintFrame(painter, option, *renderer);
        return true;
    }

    const bool handled = QPlainTextEdit::event(event);
    d->m_appearance.handleEvent(event);
    return handled;
}

void PlainTextEdit::paintEvent(QPaintEvent* event) {
    QPainter painter(viewport());
    d->m_appearance.paintViewportBackground(painter, event->rect());
    painter.end();
    QPlainTextEdit::paintEvent(event);
}

void PlainTextEdit::initLayoutOption(InputLayoutOption& option) const {
    d->m_appearance.initLayoutOption(option);
}

void PlainTextEdit::initPaintOption(InputPaintOption& option) const {
    d->m_appearance.initPaintOption(option);
}

QColor PlainTextEdit::animatedBorderColor() const {
    return d->m_appearance.currentBorderColor();
}

QColor PlainTextEdit::animatedBackgroundColor() const {
    return d->m_appearance.currentBackgroundColor();
}

} // namespace animatedwidgets

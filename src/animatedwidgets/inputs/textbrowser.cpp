#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/multilineinputappearance.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QMargins>
#include <QPaintEvent>
#include <QPainter>
#include <QTextDocument>

#include <utility>

namespace animatedwidgets {

struct TextBrowser::Private {
    explicit Private(TextBrowser* owner, std::function<void(const QMargins&)> applyMargin)
        : m_appearance(owner, std::move(applyMargin))
    {
    }

    MultilineInputAppearance m_appearance;
};

TextBrowser::TextBrowser(QWidget* parent)
    : QTextBrowser(parent)
    , d(new Private(this, [this](const QMargins& margins) {
        setViewportMargins(margins);
    }))
{
    document()->setDocumentMargin(0);
    d->m_appearance.initialize();
    SmoothScrolling::install(this);
}

TextBrowser::~TextBrowser() = default;

void TextBrowser::setInputRenderer(const RendererPtr& renderer) {
    d->m_appearance.setInputRenderer(renderer);
}

TextBrowser::RendererPtr TextBrowser::inputRenderer() const {
    return d->m_appearance.inputRenderer();
}

void TextBrowser::resetInputRenderer() {
    d->m_appearance.resetInputRenderer();
}

QString TextBrowser::styleRole() const {
    return d->m_appearance.styleRole();
}

void TextBrowser::setStyleRole(const QString& role) {
    d->m_appearance.setStyleRole(role);
}

ThemeContext* TextBrowser::themeContext() const {
    return d->m_appearance.themeContext();
}

void TextBrowser::setThemeContext(ThemeContext* context) {
    d->m_appearance.setThemeContext(context);
}

const ThemeBinding* TextBrowser::themeBinding() const {
    return d->m_appearance.themeBinding();
}

void TextBrowser::resetThemeOverrides() {
    d->m_appearance.resetThemeOverrides();
}

void TextBrowser::clearCornerRadiusOverride() {
    d->m_appearance.clearCornerRadiusOverride();
}

void TextBrowser::clearBorderWidthOverride() {
    d->m_appearance.clearBorderWidthOverride();
}

void TextBrowser::clearAnimationDurationOverride() {
    d->m_appearance.clearAnimationDurationOverride();
}

void TextBrowser::clearGlassOverride() {
    d->m_appearance.clearGlassOverride();
}

void TextBrowser::clearRendererOverride() {
    d->m_appearance.clearRendererOverride();
}

void TextBrowser::resetEffectOverrides(const QString& effectId) {
    d->m_appearance.resetEffectOverrides(effectId);
}

bool TextBrowser::hasError() const {
    return d->m_appearance.hasError();
}

void TextBrowser::setHasError(bool error) {
    if (d->m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor TextBrowser::borderNormal() const {
    return d->m_appearance.borderNormal();
}

void TextBrowser::setBorderNormal(const QColor& color) {
    d->m_appearance.setBorderNormal(color);
}

QColor TextBrowser::borderHover() const {
    return d->m_appearance.borderHover();
}

void TextBrowser::setBorderHover(const QColor& color) {
    d->m_appearance.setBorderHover(color);
}

QColor TextBrowser::borderFocus() const {
    return d->m_appearance.borderFocus();
}

void TextBrowser::setBorderFocus(const QColor& color) {
    d->m_appearance.setBorderFocus(color);
}

QColor TextBrowser::borderError() const {
    return d->m_appearance.borderError();
}

void TextBrowser::setBorderError(const QColor& color) {
    d->m_appearance.setBorderError(color);
}

QColor TextBrowser::borderDisabled() const {
    return d->m_appearance.borderDisabled();
}

void TextBrowser::setBorderDisabled(const QColor& color) {
    d->m_appearance.setBorderDisabled(color);
}

QString TextBrowser::backgroundNormal() const {
    return d->m_appearance.backgroundNormal();
}

void TextBrowser::setBackgroundNormal(const QString& css) {
    d->m_appearance.setBackgroundNormal(css);
}

void TextBrowser::setBackgroundNormal(const QColor& color) {
    d->m_appearance.setBackgroundNormal(color);
}

void TextBrowser::setBackgroundNormal(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundNormal(fill);
}

QString TextBrowser::backgroundHover() const {
    return d->m_appearance.backgroundHover();
}

void TextBrowser::setBackgroundHover(const QString& css) {
    d->m_appearance.setBackgroundHover(css);
}

void TextBrowser::setBackgroundHover(const QColor& color) {
    d->m_appearance.setBackgroundHover(color);
}

void TextBrowser::setBackgroundHover(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundHover(fill);
}

QString TextBrowser::backgroundFocus() const {
    return d->m_appearance.backgroundFocus();
}

void TextBrowser::setBackgroundFocus(const QString& css) {
    d->m_appearance.setBackgroundFocus(css);
}

void TextBrowser::setBackgroundFocus(const QColor& color) {
    d->m_appearance.setBackgroundFocus(color);
}

void TextBrowser::setBackgroundFocus(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundFocus(fill);
}

QString TextBrowser::backgroundError() const {
    return d->m_appearance.backgroundError();
}

void TextBrowser::setBackgroundError(const QString& css) {
    d->m_appearance.setBackgroundError(css);
}

void TextBrowser::setBackgroundError(const QColor& color) {
    d->m_appearance.setBackgroundError(color);
}

void TextBrowser::setBackgroundError(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundError(fill);
}

QString TextBrowser::backgroundDisabled() const {
    return d->m_appearance.backgroundDisabled();
}

void TextBrowser::setBackgroundDisabled(const QString& css) {
    d->m_appearance.setBackgroundDisabled(css);
}

void TextBrowser::setBackgroundDisabled(const QColor& color) {
    d->m_appearance.setBackgroundDisabled(color);
}

void TextBrowser::setBackgroundDisabled(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundDisabled(fill);
}

QColor TextBrowser::defaultTextColor() const {
    return d->m_appearance.textColor();
}

void TextBrowser::setDefaultTextColor(const QColor& color) {
    d->m_appearance.setTextColor(color);
}

QColor TextBrowser::disabledTextColor() const {
    return d->m_appearance.disabledTextColor();
}

void TextBrowser::setDisabledTextColor(const QColor& color) {
    d->m_appearance.setDisabledTextColor(color);
}

int TextBrowser::borderWidth() const {
    return d->m_appearance.borderWidth();
}

void TextBrowser::setBorderWidth(int width) {
    d->m_appearance.setBorderWidth(width);
}

bool TextBrowser::isBorderVisible() const {
    return d->m_appearance.isBorderVisible();
}

void TextBrowser::setBorderVisible(bool visible) {
    d->m_appearance.setBorderVisible(visible);
}

int TextBrowser::cornerRadius() const {
    return d->m_appearance.cornerRadius();
}

void TextBrowser::setCornerRadius(int radius) {
    d->m_appearance.setCornerRadius(radius);
}

int TextBrowser::contentPadding() const {
    return d->m_appearance.contentPadding();
}

void TextBrowser::setContentPadding(int padding) {
    d->m_appearance.setContentPadding(padding);
}

int TextBrowser::animationDuration() const {
    return d->m_appearance.animationDuration();
}

void TextBrowser::setAnimationDuration(int duration) {
    d->m_appearance.setAnimationDuration(duration);
}

const ScrollBarStyle& TextBrowser::scrollBarStyle() const {
    return d->m_appearance.scrollBarStyle();
}

void TextBrowser::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_appearance.setScrollBarStyle(style);
}

QString TextBrowser::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void TextBrowser::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void TextBrowser::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextBrowser::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void TextBrowser::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void TextBrowser::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextBrowser::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void TextBrowser::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void TextBrowser::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextBrowser::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void TextBrowser::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void TextBrowser::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void TextBrowser::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void TextBrowser::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void TextBrowser::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void TextBrowser::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void TextBrowser::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void TextBrowser::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool TextBrowser::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void TextBrowser::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void TextBrowser::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int TextBrowser::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void TextBrowser::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double TextBrowser::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void TextBrowser::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

GlassStyle TextBrowser::glassStyle() const {
    return d->m_appearance.glassStyle();
}

void TextBrowser::setGlassStyle(const GlassStyle& style) {
    d->m_appearance.setGlassStyle(style);
}

bool TextBrowser::isGlassEnabled() const {
    return d->m_appearance.isGlassEnabled();
}

void TextBrowser::setGlassEnabled(bool enabled) {
    d->m_appearance.setGlassEnabled(enabled);
}

double TextBrowser::glassBlurRadius() const {
    return d->m_appearance.glassBlurRadius();
}

void TextBrowser::setGlassBlurRadius(double radius) {
    d->m_appearance.setGlassBlurRadius(radius);
}

double TextBrowser::glassDownsampleRatio() const {
    return d->m_appearance.glassDownsampleRatio();
}

void TextBrowser::setGlassDownsampleRatio(double ratio) {
    d->m_appearance.setGlassDownsampleRatio(ratio);
}

QColor TextBrowser::glassTint() const {
    return d->m_appearance.glassTint();
}

void TextBrowser::setGlassTint(const QColor& color) {
    d->m_appearance.setGlassTint(color);
}

double TextBrowser::glassSaturation() const {
    return d->m_appearance.glassSaturation();
}

void TextBrowser::setGlassSaturation(double saturation) {
    d->m_appearance.setGlassSaturation(saturation);
}

double TextBrowser::glassBrightness() const {
    return d->m_appearance.glassBrightness();
}

void TextBrowser::setGlassBrightness(double brightness) {
    d->m_appearance.setGlassBrightness(brightness);
}

double TextBrowser::glassHue() const {
    return d->m_appearance.glassHue();
}

void TextBrowser::setGlassHue(double degrees) {
    d->m_appearance.setGlassHue(degrees);
}

bool TextBrowser::glassEdgeHighlight() const {
    return d->m_appearance.glassEdgeHighlight();
}

void TextBrowser::setGlassEdgeHighlight(bool enabled) {
    d->m_appearance.setGlassEdgeHighlight(enabled);
}

QColor TextBrowser::glassEdgeHighlightColor() const {
    return d->m_appearance.glassEdgeHighlightColor();
}

void TextBrowser::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_appearance.setGlassEdgeHighlightColor(color);
}

bool TextBrowser::isGlassRealtime() const {
    return d->m_appearance.isGlassRealtime();
}

void TextBrowser::setGlassRealtime(bool realtime) {
    d->m_appearance.setGlassRealtime(realtime);
}

GlassSurface* TextBrowser::glassSurface() const {
    return d->m_appearance.glassSurface();
}

SurfacePipeline* TextBrowser::surfacePipeline() const {
    return d->m_appearance.surfacePipeline();
}

void TextBrowser::refreshGlassBackdrop() {
    d->m_appearance.refreshGlassBackdrop();
}

QSize TextBrowser::sizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.sizeHint(QTextBrowser::sizeHint(), toPlainText(), placeholderText());
}

QSize TextBrowser::minimumSizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.minimumSizeHint(QTextBrowser::minimumSizeHint());
}

bool TextBrowser::event(QEvent* event) {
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

    const bool handled = QTextBrowser::event(event);
    d->m_appearance.handleEvent(event);
    return handled;
}

void TextBrowser::paintEvent(QPaintEvent* event) {
    QPainter painter(viewport());
    d->m_appearance.paintViewportBackground(painter, event->rect());
    painter.end();
    QTextBrowser::paintEvent(event);
}

void TextBrowser::initLayoutOption(InputLayoutOption& option) const {
    d->m_appearance.initLayoutOption(option);
}

void TextBrowser::initPaintOption(InputPaintOption& option) const {
    d->m_appearance.initPaintOption(option);
}

QColor TextBrowser::animatedBorderColor() const {
    return d->m_appearance.currentBorderColor();
}

QColor TextBrowser::animatedBackgroundColor() const {
    return d->m_appearance.currentBackgroundColor();
}

} // namespace animatedwidgets

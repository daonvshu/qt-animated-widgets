#include "animatedwidgets/inputs/textedit.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/multilineinputappearance.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QMargins>
#include <QPaintEvent>
#include <QPainter>
#include <QTextDocument>

#include <utility>

namespace animatedwidgets {

struct TextEdit::Private {
    explicit Private(TextEdit* owner, std::function<void(const QMargins&)> applyMargin)
        : m_appearance(owner, std::move(applyMargin))
    {
    }

    MultilineInputAppearance m_appearance;
};

TextEdit::TextEdit(QWidget* parent)
    : QTextEdit(parent)
    , d(new Private(this, [this](const QMargins& margins) {
        setViewportMargins(margins);
    }))
{
    setFocusPolicy(Qt::ClickFocus);
    document()->setDocumentMargin(0);
    d->m_appearance.initialize();
    InputContextMenu::install(this);
    SmoothScrolling::install(this);
}

TextEdit::~TextEdit() = default;

void TextEdit::setInputRenderer(const RendererPtr& renderer) {
    d->m_appearance.setInputRenderer(renderer);
}

TextEdit::RendererPtr TextEdit::inputRenderer() const {
    return d->m_appearance.inputRenderer();
}

void TextEdit::resetInputRenderer() {
    d->m_appearance.resetInputRenderer();
}

QString TextEdit::styleRole() const {
    return d->m_appearance.styleRole();
}

void TextEdit::setStyleRole(const QString& role) {
    d->m_appearance.setStyleRole(role);
}

ThemeContext* TextEdit::themeContext() const {
    return d->m_appearance.themeContext();
}

void TextEdit::setThemeContext(ThemeContext* context) {
    d->m_appearance.setThemeContext(context);
}

const ThemeBinding* TextEdit::themeBinding() const {
    return d->m_appearance.themeBinding();
}

void TextEdit::resetThemeOverrides() {
    d->m_appearance.resetThemeOverrides();
}

void TextEdit::clearCornerRadiusOverride() {
    d->m_appearance.clearCornerRadiusOverride();
}

void TextEdit::clearBorderWidthOverride() {
    d->m_appearance.clearBorderWidthOverride();
}

void TextEdit::clearAnimationDurationOverride() {
    d->m_appearance.clearAnimationDurationOverride();
}

void TextEdit::clearGlassOverride() {
    d->m_appearance.clearGlassOverride();
}

void TextEdit::clearRendererOverride() {
    d->m_appearance.clearRendererOverride();
}

void TextEdit::resetEffectOverrides(const QString& effectId) {
    d->m_appearance.resetEffectOverrides(effectId);
}

bool TextEdit::hasError() const {
    return d->m_appearance.hasError();
}

void TextEdit::setHasError(bool error) {
    if (d->m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor TextEdit::borderNormal() const {
    return d->m_appearance.borderNormal();
}

void TextEdit::setBorderNormal(const QColor& color) {
    d->m_appearance.setBorderNormal(color);
}

QColor TextEdit::borderHover() const {
    return d->m_appearance.borderHover();
}

void TextEdit::setBorderHover(const QColor& color) {
    d->m_appearance.setBorderHover(color);
}

QColor TextEdit::borderFocus() const {
    return d->m_appearance.borderFocus();
}

void TextEdit::setBorderFocus(const QColor& color) {
    d->m_appearance.setBorderFocus(color);
}

QColor TextEdit::borderError() const {
    return d->m_appearance.borderError();
}

void TextEdit::setBorderError(const QColor& color) {
    d->m_appearance.setBorderError(color);
}

QColor TextEdit::borderDisabled() const {
    return d->m_appearance.borderDisabled();
}

void TextEdit::setBorderDisabled(const QColor& color) {
    d->m_appearance.setBorderDisabled(color);
}

QString TextEdit::backgroundNormal() const {
    return d->m_appearance.backgroundNormal();
}

void TextEdit::setBackgroundNormal(const QString& css) {
    d->m_appearance.setBackgroundNormal(css);
}

void TextEdit::setBackgroundNormal(const QColor& color) {
    d->m_appearance.setBackgroundNormal(color);
}

void TextEdit::setBackgroundNormal(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundNormal(fill);
}

QString TextEdit::backgroundHover() const {
    return d->m_appearance.backgroundHover();
}

void TextEdit::setBackgroundHover(const QString& css) {
    d->m_appearance.setBackgroundHover(css);
}

void TextEdit::setBackgroundHover(const QColor& color) {
    d->m_appearance.setBackgroundHover(color);
}

void TextEdit::setBackgroundHover(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundHover(fill);
}

QString TextEdit::backgroundFocus() const {
    return d->m_appearance.backgroundFocus();
}

void TextEdit::setBackgroundFocus(const QString& css) {
    d->m_appearance.setBackgroundFocus(css);
}

void TextEdit::setBackgroundFocus(const QColor& color) {
    d->m_appearance.setBackgroundFocus(color);
}

void TextEdit::setBackgroundFocus(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundFocus(fill);
}

QString TextEdit::backgroundError() const {
    return d->m_appearance.backgroundError();
}

void TextEdit::setBackgroundError(const QString& css) {
    d->m_appearance.setBackgroundError(css);
}

void TextEdit::setBackgroundError(const QColor& color) {
    d->m_appearance.setBackgroundError(color);
}

void TextEdit::setBackgroundError(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundError(fill);
}

QString TextEdit::backgroundDisabled() const {
    return d->m_appearance.backgroundDisabled();
}

void TextEdit::setBackgroundDisabled(const QString& css) {
    d->m_appearance.setBackgroundDisabled(css);
}

void TextEdit::setBackgroundDisabled(const QColor& color) {
    d->m_appearance.setBackgroundDisabled(color);
}

void TextEdit::setBackgroundDisabled(const SurfaceFill& fill) {
    d->m_appearance.setBackgroundDisabled(fill);
}

QColor TextEdit::defaultTextColor() const {
    return d->m_appearance.textColor();
}

void TextEdit::setDefaultTextColor(const QColor& color) {
    d->m_appearance.setTextColor(color);
}

QColor TextEdit::disabledTextColor() const {
    return d->m_appearance.disabledTextColor();
}

void TextEdit::setDisabledTextColor(const QColor& color) {
    d->m_appearance.setDisabledTextColor(color);
}

int TextEdit::borderWidth() const {
    return d->m_appearance.borderWidth();
}

void TextEdit::setBorderWidth(int width) {
    d->m_appearance.setBorderWidth(width);
}

bool TextEdit::isBorderVisible() const {
    return d->m_appearance.isBorderVisible();
}

void TextEdit::setBorderVisible(bool visible) {
    d->m_appearance.setBorderVisible(visible);
}

int TextEdit::cornerRadius() const {
    return d->m_appearance.cornerRadius();
}

void TextEdit::setCornerRadius(int radius) {
    d->m_appearance.setCornerRadius(radius);
}

int TextEdit::contentPadding() const {
    return d->m_appearance.contentPadding();
}

void TextEdit::setContentPadding(int padding) {
    d->m_appearance.setContentPadding(padding);
}

int TextEdit::animationDuration() const {
    return d->m_appearance.animationDuration();
}

void TextEdit::setAnimationDuration(int duration) {
    d->m_appearance.setAnimationDuration(duration);
}

const ScrollBarStyle& TextEdit::scrollBarStyle() const {
    return d->m_appearance.scrollBarStyle();
}

void TextEdit::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_appearance.setScrollBarStyle(style);
}

QString TextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void TextEdit::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void TextEdit::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void TextEdit::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void TextEdit::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void TextEdit::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void TextEdit::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString TextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void TextEdit::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void TextEdit::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int TextEdit::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void TextEdit::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void TextEdit::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void TextEdit::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void TextEdit::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void TextEdit::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void TextEdit::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool TextEdit::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void TextEdit::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int TextEdit::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void TextEdit::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int TextEdit::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void TextEdit::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double TextEdit::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void TextEdit::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

GlassStyle TextEdit::glassStyle() const {
    return d->m_appearance.glassStyle();
}

void TextEdit::setGlassStyle(const GlassStyle& style) {
    d->m_appearance.setGlassStyle(style);
}

bool TextEdit::isGlassEnabled() const {
    return d->m_appearance.isGlassEnabled();
}

void TextEdit::setGlassEnabled(bool enabled) {
    d->m_appearance.setGlassEnabled(enabled);
}

double TextEdit::glassBlurRadius() const {
    return d->m_appearance.glassBlurRadius();
}

void TextEdit::setGlassBlurRadius(double radius) {
    d->m_appearance.setGlassBlurRadius(radius);
}

double TextEdit::glassDownsampleRatio() const {
    return d->m_appearance.glassDownsampleRatio();
}

void TextEdit::setGlassDownsampleRatio(double ratio) {
    d->m_appearance.setGlassDownsampleRatio(ratio);
}

QColor TextEdit::glassTint() const {
    return d->m_appearance.glassTint();
}

void TextEdit::setGlassTint(const QColor& color) {
    d->m_appearance.setGlassTint(color);
}

double TextEdit::glassSaturation() const {
    return d->m_appearance.glassSaturation();
}

void TextEdit::setGlassSaturation(double saturation) {
    d->m_appearance.setGlassSaturation(saturation);
}

double TextEdit::glassBrightness() const {
    return d->m_appearance.glassBrightness();
}

void TextEdit::setGlassBrightness(double brightness) {
    d->m_appearance.setGlassBrightness(brightness);
}

double TextEdit::glassHue() const {
    return d->m_appearance.glassHue();
}

void TextEdit::setGlassHue(double degrees) {
    d->m_appearance.setGlassHue(degrees);
}

bool TextEdit::glassEdgeHighlight() const {
    return d->m_appearance.glassEdgeHighlight();
}

void TextEdit::setGlassEdgeHighlight(bool enabled) {
    d->m_appearance.setGlassEdgeHighlight(enabled);
}

QColor TextEdit::glassEdgeHighlightColor() const {
    return d->m_appearance.glassEdgeHighlightColor();
}

void TextEdit::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_appearance.setGlassEdgeHighlightColor(color);
}

bool TextEdit::isGlassRealtime() const {
    return d->m_appearance.isGlassRealtime();
}

void TextEdit::setGlassRealtime(bool realtime) {
    d->m_appearance.setGlassRealtime(realtime);
}

GlassSurface* TextEdit::glassSurface() const {
    return d->m_appearance.glassSurface();
}

SurfacePipeline* TextEdit::surfacePipeline() const {
    return d->m_appearance.surfacePipeline();
}

void TextEdit::refreshGlassBackdrop() {
    d->m_appearance.refreshGlassBackdrop();
}

QSize TextEdit::sizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.sizeHint(QTextEdit::sizeHint(), toPlainText(), placeholderText());
}

QSize TextEdit::minimumSizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    return d->m_appearance.minimumSizeHint(QTextEdit::minimumSizeHint());
}

bool TextEdit::event(QEvent* event) {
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

    const bool handled = QTextEdit::event(event);
    d->m_appearance.handleEvent(event);
    return handled;
}

void TextEdit::paintEvent(QPaintEvent* event) {
    QPainter painter(viewport());
    d->m_appearance.paintViewportBackground(painter, event->rect());
    painter.end();
    QTextEdit::paintEvent(event);
}

void TextEdit::initLayoutOption(InputLayoutOption& option) const {
    d->m_appearance.initLayoutOption(option);
}

void TextEdit::initPaintOption(InputPaintOption& option) const {
    d->m_appearance.initPaintOption(option);
}

QColor TextEdit::animatedBorderColor() const {
    return d->m_appearance.currentBorderColor();
}

QColor TextEdit::animatedBackgroundColor() const {
    return d->m_appearance.currentBackgroundColor();
}

} // namespace animatedwidgets

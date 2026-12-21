#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/spinboxappearance.h"

#include "animatedwidgets/buttons/hovericonbutton.h"

#include <QLineEdit>
#include <QPainter>
#include <QResizeEvent>

namespace animatedwidgets {

struct SpinBox::Private {
    explicit Private(SpinBox* owner)
        : appearance(owner)
    {
    }

    SpinBoxAppearance appearance;

    HoverIconButton* m_upButton = nullptr;
    HoverIconButton* m_downButton = nullptr;
    QSize m_stepButtonSize = QSize(22, 15);
    int m_stepButtonSpacing = 0;
    int m_stepButtonRightMargin = 4;
    bool m_stepButtonsVisible = true;
};

SpinBox::SpinBox(QWidget* parent)
    : QSpinBox(parent)
    , d(new Private(this))
{
    setFrame(false);
    setButtonSymbols(QAbstractSpinBox::NoButtons);
    setFocusPolicy(Qt::ClickFocus);
    setAttribute(Qt::WA_Hover, true);
    d->appearance.setEditor(lineEdit());
    d->appearance.setTrailingControlWidth(d->m_stepButtonSize.width() + d->m_stepButtonRightMargin);

    d->m_upButton = new HoverIconButton(this);
    d->m_downButton = new HoverIconButton(this);
    d->m_upButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/stepup.svg")));
    d->m_downButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/stepdown.svg")));
    for (auto* button : {d->m_upButton, d->m_downButton}) {
        button->setIconSize(QSize(12, 12));
        button->setCornerRadius(3);
        button->setBackgroundHover(QColor(QStringLiteral("#e9f1ff")));
        button->setAnimateContentColor(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
        button->setAutoRepeatDelay(350);
        button->setAutoRepeatInterval(80);
    }

    connect(d->m_upButton, &QPushButton::clicked, this, [this] { stepUp(); });
    connect(d->m_downButton, &QPushButton::clicked, this, [this] { stepDown(); });
    connect(this, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] { updateStepButtons(); });
    updateStepButtons();
}

SpinBox::~SpinBox() = default;

void SpinBox::setInputRenderer(const RendererPtr& renderer) {
    d->appearance.setInputRenderer(renderer);
    updateStepButtonGeometry();
}

SpinBox::RendererPtr SpinBox::inputRenderer() const {
    return d->appearance.inputRenderer();
}

void SpinBox::resetInputRenderer() {
    setInputRenderer({});
}

bool SpinBox::hasError() const {
    return d->appearance.hasError();
}

QColor SpinBox::borderNormal() const {
    return d->appearance.borderNormal();
}

void SpinBox::setBorderNormal(const QColor& color) {
    d->appearance.setBorderNormal(color);
}

QColor SpinBox::borderHover() const {
    return d->appearance.borderHover();
}

void SpinBox::setBorderHover(const QColor& color) {
    d->appearance.setBorderHover(color);
}

QColor SpinBox::borderFocus() const {
    return d->appearance.borderFocus();
}

void SpinBox::setBorderFocus(const QColor& color) {
    d->appearance.setBorderFocus(color);
}

QColor SpinBox::borderError() const {
    return d->appearance.borderError();
}

void SpinBox::setBorderError(const QColor& color) {
    d->appearance.setBorderError(color);
}

QColor SpinBox::borderDisabled() const {
    return d->appearance.borderDisabled();
}

void SpinBox::setBorderDisabled(const QColor& color) {
    d->appearance.setBorderDisabled(color);
}

QString SpinBox::backgroundNormal() const {
    return d->appearance.backgroundNormal();
}

void SpinBox::setBackgroundNormal(const QString& css) {
    d->appearance.setBackgroundNormal(css);
}

void SpinBox::setBackgroundNormal(const QColor& color) {
    d->appearance.setBackgroundNormal(color);
}

void SpinBox::setBackgroundNormal(const SurfaceFill& fill) {
    d->appearance.setBackgroundNormal(fill);
}

QString SpinBox::backgroundHover() const {
    return d->appearance.backgroundHover();
}

void SpinBox::setBackgroundHover(const QString& css) {
    d->appearance.setBackgroundHover(css);
}

void SpinBox::setBackgroundHover(const QColor& color) {
    d->appearance.setBackgroundHover(color);
}

void SpinBox::setBackgroundHover(const SurfaceFill& fill) {
    d->appearance.setBackgroundHover(fill);
}

QString SpinBox::backgroundFocus() const {
    return d->appearance.backgroundFocus();
}

void SpinBox::setBackgroundFocus(const QString& css) {
    d->appearance.setBackgroundFocus(css);
}

void SpinBox::setBackgroundFocus(const QColor& color) {
    d->appearance.setBackgroundFocus(color);
}

void SpinBox::setBackgroundFocus(const SurfaceFill& fill) {
    d->appearance.setBackgroundFocus(fill);
}

QString SpinBox::backgroundError() const {
    return d->appearance.backgroundError();
}

void SpinBox::setBackgroundError(const QString& css) {
    d->appearance.setBackgroundError(css);
}

void SpinBox::setBackgroundError(const QColor& color) {
    d->appearance.setBackgroundError(color);
}

void SpinBox::setBackgroundError(const SurfaceFill& fill) {
    d->appearance.setBackgroundError(fill);
}

QString SpinBox::backgroundDisabled() const {
    return d->appearance.backgroundDisabled();
}

void SpinBox::setBackgroundDisabled(const QString& css) {
    d->appearance.setBackgroundDisabled(css);
}

void SpinBox::setBackgroundDisabled(const QColor& color) {
    d->appearance.setBackgroundDisabled(color);
}

void SpinBox::setBackgroundDisabled(const SurfaceFill& fill) {
    d->appearance.setBackgroundDisabled(fill);
}

QColor SpinBox::textColor() const {
    return d->appearance.textColor();
}

void SpinBox::setTextColor(const QColor& color) {
    d->appearance.setTextColor(color);
}

QColor SpinBox::disabledTextColor() const {
    return d->appearance.disabledTextColor();
}

void SpinBox::setDisabledTextColor(const QColor& color) {
    d->appearance.setDisabledTextColor(color);
}

int SpinBox::borderWidth() const {
    return d->appearance.borderWidth();
}

void SpinBox::setBorderWidth(int width) {
    d->appearance.setBorderWidth(width);
    updateStepButtonGeometry();
}

bool SpinBox::isBorderVisible() const {
    return d->appearance.isBorderVisible();
}

void SpinBox::setBorderVisible(bool visible) {
    d->appearance.setBorderVisible(visible);
    updateStepButtonGeometry();
}

int SpinBox::cornerRadius() const {
    return d->appearance.cornerRadius();
}

void SpinBox::setCornerRadius(int radius) {
    d->appearance.setCornerRadius(radius);
    updateStepButtonGeometry();
}

int SpinBox::contentPadding() const {
    return d->appearance.contentPadding();
}

void SpinBox::setContentPadding(int padding) {
    d->appearance.setContentPadding(padding);
}

int SpinBox::animationDuration() const {
    return d->appearance.animationDuration();
}

void SpinBox::setHasError(bool error) {
    if (hasError() == error)
        return;
    d->appearance.setHasError(error);
    emit hasErrorChanged(error);
}

QSize SpinBox::stepButtonSize() const {
    return d->m_stepButtonSize;
}

void SpinBox::setStepButtonSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_stepButtonSize == bounded)
        return;
    d->m_stepButtonSize = bounded;
    d->appearance.setTrailingControlWidth(d->m_stepButtonsVisible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateStepButtonGeometry();
}

int SpinBox::stepButtonSpacing() const {
    return d->m_stepButtonSpacing;
}

void SpinBox::setStepButtonSpacing(int spacing) {
    d->m_stepButtonSpacing = qMax(0, spacing);
    updateGeometry();
    updateStepButtonGeometry();
}

int SpinBox::stepButtonRightMargin() const {
    return d->m_stepButtonRightMargin;
}

void SpinBox::setStepButtonRightMargin(int margin) {
    d->m_stepButtonRightMargin = qMax(0, margin);
    d->appearance.setTrailingControlWidth(d->m_stepButtonsVisible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateStepButtonGeometry();
}

QSize SpinBox::stepIconSize() const {
    return d->m_upButton->iconSize();
}

void SpinBox::setStepIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    d->m_upButton->setIconSize(bounded);
    d->m_downButton->setIconSize(bounded);
}

QIcon SpinBox::stepUpIcon() const {
    return d->m_upButton->icon();
}

void SpinBox::setStepUpIcon(const QIcon& icon) {
    d->m_upButton->setIcon(icon);
}

QIcon SpinBox::stepDownIcon() const {
    return d->m_downButton->icon();
}

void SpinBox::setStepDownIcon(const QIcon& icon) {
    d->m_downButton->setIcon(icon);
}

bool SpinBox::iconHint() const {
    return d->m_upButton->iconHint() && d->m_downButton->iconHint();
}

void SpinBox::setIconHint(bool enabled) {
    d->m_upButton->setIconHint(enabled);
    d->m_downButton->setIconHint(enabled);
}

bool SpinBox::stepButtonsVisible() const {
    return d->m_stepButtonsVisible;
}

void SpinBox::setStepButtonsVisible(bool visible) {
    if (d->m_stepButtonsVisible == visible)
        return;
    d->m_stepButtonsVisible = visible;
    d->m_upButton->setVisible(visible);
    d->m_downButton->setVisible(visible);
    d->appearance.setTrailingControlWidth(visible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateGeometry();
}

QColor SpinBox::stepButtonNormalColor() const {
    return d->m_upButton->contentNormal();
}

void SpinBox::setStepButtonNormalColor(const QColor& color) {
    d->m_upButton->setContentNormal(color);
    d->m_downButton->setContentNormal(color);
}

QColor SpinBox::stepButtonHoverColor() const {
    return d->m_upButton->contentHover();
}

void SpinBox::setStepButtonHoverColor(const QColor& color) {
    d->m_upButton->setContentHover(color);
    d->m_downButton->setContentHover(color);
}

QColor SpinBox::stepButtonPressedColor() const {
    return d->m_upButton->contentPressed();
}

void SpinBox::setStepButtonPressedColor(const QColor& color) {
    d->m_upButton->setContentPressed(color);
    d->m_downButton->setContentPressed(color);
}

QColor SpinBox::stepButtonDisabledColor() const {
    return d->m_upButton->contentDisabled();
}

void SpinBox::setStepButtonDisabledColor(const QColor& color) {
    d->m_upButton->setContentDisabled(color);
    d->m_downButton->setContentDisabled(color);
}

QColor SpinBox::stepButtonBackgroundHover() const {
    return d->m_upButton->backgroundColor(ButtonState::Hover);
}

void SpinBox::setStepButtonBackgroundHover(const QColor& color) {
    d->m_upButton->setBackgroundHover(color);
    d->m_downButton->setBackgroundHover(color);
}

QColor SpinBox::stepButtonBackgroundPressed() const {
    return d->m_upButton->backgroundColor(ButtonState::Pressed);
}

void SpinBox::setStepButtonBackgroundPressed(const QColor& color) {
    d->m_upButton->setBackgroundPressed(color);
    d->m_downButton->setBackgroundPressed(color);
}

QColor SpinBox::stepButtonBackgroundDisabled() const {
    const QColor color = d->m_upButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void SpinBox::setStepButtonBackgroundDisabled(const QColor& color) {
    if (!color.isValid() || color.alpha() == 0) {
        d->m_upButton->clearBackgroundFill(ButtonState::Disabled);
        d->m_downButton->clearBackgroundFill(ButtonState::Disabled);
    } else {
        d->m_upButton->setBackgroundDisabled(color);
        d->m_downButton->setBackgroundDisabled(color);
    }
}

HoverIconButton* SpinBox::stepUpButton() const {
    return d->m_upButton;
}

HoverIconButton* SpinBox::stepDownButton() const {
    return d->m_downButton;
}

void SpinBox::setAnimationDuration(int duration) {
    d->appearance.setAnimationDuration(duration);
    d->m_upButton->setAnimationDuration(animationDuration());
    d->m_downButton->setAnimationDuration(animationDuration());
}

GlassStyle SpinBox::glassStyle() const {
    return d->appearance.glassStyle();
}

void SpinBox::setGlassStyle(const GlassStyle& style) {
    d->appearance.setGlassStyle(style);
}

bool SpinBox::isGlassEnabled() const {
    return glassStyle().enabled;
}

void SpinBox::setGlassEnabled(bool enabled) {
    auto style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double SpinBox::glassBlurRadius() const {
    return glassStyle().blurRadius;
}

void SpinBox::setGlassBlurRadius(double radius) {
    auto style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double SpinBox::glassDownsampleRatio() const {
    return glassStyle().downsampleRatio;
}

void SpinBox::setGlassDownsampleRatio(double ratio) {
    auto style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor SpinBox::glassTint() const {
    return glassStyle().tint;
}

void SpinBox::setGlassTint(const QColor& color) {
    auto style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double SpinBox::glassSaturation() const {
    return glassStyle().saturation;
}

void SpinBox::setGlassSaturation(double saturation) {
    auto style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double SpinBox::glassBrightness() const {
    return glassStyle().brightness;
}

void SpinBox::setGlassBrightness(double brightness) {
    auto style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double SpinBox::glassHue() const {
    return glassStyle().hueDegrees;
}

void SpinBox::setGlassHue(double degrees) {
    auto style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool SpinBox::glassEdgeHighlight() const {
    return glassStyle().edgeHighlight;
}

void SpinBox::setGlassEdgeHighlight(bool enabled) {
    auto style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor SpinBox::glassEdgeHighlightColor() const {
    return glassStyle().edgeHighlightColor;
}

void SpinBox::setGlassEdgeHighlightColor(const QColor& color) {
    auto style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool SpinBox::isGlassRealtime() const {
    return glassStyle().realtime;
}

void SpinBox::setGlassRealtime(bool realtime) {
    auto style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* SpinBox::glassSurface() const {
    return d->appearance.glassSurface();
}

SurfacePipeline* SpinBox::surfacePipeline() const {
    return d->appearance.surfacePipeline();
}

void SpinBox::refreshGlassBackdrop() {
    d->appearance.refreshGlassBackdrop();
}

QSize SpinBox::sizeHint() const {
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.sizeHintWithControls(QSpinBox::sizeHint(), stepButtonsHeight);
}

QSize SpinBox::minimumSizeHint() const {
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.minimumSizeHintWithControls(QSpinBox::minimumSizeHint(), stepButtonsHeight);
}

bool SpinBox::event(QEvent* event) {
    const bool handled = QSpinBox::event(event);
    d->appearance.handleEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange)
        updateStepButtonGeometry();
    return handled;
}

void SpinBox::paintEvent(QPaintEvent*) {
    updateStepButtons();
    const auto renderer = inputRenderer();
    InputPaintOption option;
    initLayoutOption(option);
    option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    d->appearance.paint(painter, option, *renderer);
}

void SpinBox::initLayoutOption(InputLayoutOption& option) const {
    d->appearance.initLayoutOption(option);
}

void SpinBox::initPaintOption(InputPaintOption& option) const {
    d->appearance.initPaintOption(option);
}

QColor SpinBox::animatedBorderColor() const {
    return d->appearance.currentBorderColor();
}

QColor SpinBox::animatedBackgroundColor() const {
    return d->appearance.currentBackgroundColor();
}

void SpinBox::resizeEvent(QResizeEvent* event) {
    QSpinBox::resizeEvent(event);
    updateStepButtonGeometry();
}

void SpinBox::updateStepButtonGeometry() {
    if (!d->m_upButton)
        return;

    const QMargins extra = d->appearance.rendererInsets();
    const int availableWidth = qMax(0, width() - d->m_stepButtonRightMargin - extra.right());
    const int buttonWidth = qMin(d->m_stepButtonSize.width(), availableWidth);
    const int innerTop = extra.top();
    const int innerHeight = qMax(0, height() - extra.top() - extra.bottom());
    const int availableHeight = qMax(0, innerHeight - stepButtonsVerticalClearance);
    const int spacing = qMin(d->m_stepButtonSpacing, availableHeight);
    const int buttonHeight = qMin(d->m_stepButtonSize.height(), (availableHeight - spacing) / 2);
    const int top = innerTop + (innerHeight - 2 * buttonHeight - spacing) / 2;
    const int left = width() - d->m_stepButtonRightMargin - extra.right() - buttonWidth;
    d->m_upButton->setGeometry(left, top, buttonWidth, buttonHeight);
    d->m_downButton->setGeometry(left, top + buttonHeight + spacing, buttonWidth, buttonHeight);
}

void SpinBox::updateStepButtons() {
    const StepEnabled steps = stepEnabled();
    d->m_upButton->setEnabled(isEnabled() && (steps & StepUpEnabled));
    d->m_downButton->setEnabled(isEnabled() && (steps & StepDownEnabled));
}

} // namespace animatedwidgets

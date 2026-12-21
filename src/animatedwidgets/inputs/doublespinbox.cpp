#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/spinboxappearance.h"

#include "animatedwidgets/buttons/hovericonbutton.h"

#include <QLineEdit>
#include <QPainter>
#include <QResizeEvent>

namespace animatedwidgets {

struct DoubleSpinBox::Private {
    explicit Private(DoubleSpinBox* owner)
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

DoubleSpinBox::DoubleSpinBox(QWidget* parent)
    : QDoubleSpinBox(parent)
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
    connect(this, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this] { updateStepButtons(); });
    updateStepButtons();
}

DoubleSpinBox::~DoubleSpinBox() = default;

void DoubleSpinBox::setInputRenderer(const RendererPtr& renderer) {
    d->appearance.setInputRenderer(renderer);
    updateStepButtonGeometry();
}

DoubleSpinBox::RendererPtr DoubleSpinBox::inputRenderer() const {
    return d->appearance.inputRenderer();
}

void DoubleSpinBox::resetInputRenderer() {
    setInputRenderer({});
}

bool DoubleSpinBox::hasError() const {
    return d->appearance.hasError();
}

QColor DoubleSpinBox::borderNormal() const {
    return d->appearance.borderNormal();
}

void DoubleSpinBox::setBorderNormal(const QColor& color) {
    d->appearance.setBorderNormal(color);
}

QColor DoubleSpinBox::borderHover() const {
    return d->appearance.borderHover();
}

void DoubleSpinBox::setBorderHover(const QColor& color) {
    d->appearance.setBorderHover(color);
}

QColor DoubleSpinBox::borderFocus() const {
    return d->appearance.borderFocus();
}

void DoubleSpinBox::setBorderFocus(const QColor& color) {
    d->appearance.setBorderFocus(color);
}

QColor DoubleSpinBox::borderError() const {
    return d->appearance.borderError();
}

void DoubleSpinBox::setBorderError(const QColor& color) {
    d->appearance.setBorderError(color);
}

QColor DoubleSpinBox::borderDisabled() const {
    return d->appearance.borderDisabled();
}

void DoubleSpinBox::setBorderDisabled(const QColor& color) {
    d->appearance.setBorderDisabled(color);
}

QString DoubleSpinBox::backgroundNormal() const {
    return d->appearance.backgroundNormal();
}

void DoubleSpinBox::setBackgroundNormal(const QString& css) {
    d->appearance.setBackgroundNormal(css);
}

void DoubleSpinBox::setBackgroundNormal(const QColor& color) {
    d->appearance.setBackgroundNormal(color);
}

void DoubleSpinBox::setBackgroundNormal(const SurfaceFill& fill) {
    d->appearance.setBackgroundNormal(fill);
}

QString DoubleSpinBox::backgroundHover() const {
    return d->appearance.backgroundHover();
}

void DoubleSpinBox::setBackgroundHover(const QString& css) {
    d->appearance.setBackgroundHover(css);
}

void DoubleSpinBox::setBackgroundHover(const QColor& color) {
    d->appearance.setBackgroundHover(color);
}

void DoubleSpinBox::setBackgroundHover(const SurfaceFill& fill) {
    d->appearance.setBackgroundHover(fill);
}

QString DoubleSpinBox::backgroundFocus() const {
    return d->appearance.backgroundFocus();
}

void DoubleSpinBox::setBackgroundFocus(const QString& css) {
    d->appearance.setBackgroundFocus(css);
}

void DoubleSpinBox::setBackgroundFocus(const QColor& color) {
    d->appearance.setBackgroundFocus(color);
}

void DoubleSpinBox::setBackgroundFocus(const SurfaceFill& fill) {
    d->appearance.setBackgroundFocus(fill);
}

QString DoubleSpinBox::backgroundError() const {
    return d->appearance.backgroundError();
}

void DoubleSpinBox::setBackgroundError(const QString& css) {
    d->appearance.setBackgroundError(css);
}

void DoubleSpinBox::setBackgroundError(const QColor& color) {
    d->appearance.setBackgroundError(color);
}

void DoubleSpinBox::setBackgroundError(const SurfaceFill& fill) {
    d->appearance.setBackgroundError(fill);
}

QString DoubleSpinBox::backgroundDisabled() const {
    return d->appearance.backgroundDisabled();
}

void DoubleSpinBox::setBackgroundDisabled(const QString& css) {
    d->appearance.setBackgroundDisabled(css);
}

void DoubleSpinBox::setBackgroundDisabled(const QColor& color) {
    d->appearance.setBackgroundDisabled(color);
}

void DoubleSpinBox::setBackgroundDisabled(const SurfaceFill& fill) {
    d->appearance.setBackgroundDisabled(fill);
}

QColor DoubleSpinBox::textColor() const {
    return d->appearance.textColor();
}

void DoubleSpinBox::setTextColor(const QColor& color) {
    d->appearance.setTextColor(color);
}

QColor DoubleSpinBox::disabledTextColor() const {
    return d->appearance.disabledTextColor();
}

void DoubleSpinBox::setDisabledTextColor(const QColor& color) {
    d->appearance.setDisabledTextColor(color);
}

int DoubleSpinBox::borderWidth() const {
    return d->appearance.borderWidth();
}

void DoubleSpinBox::setBorderWidth(int width) {
    d->appearance.setBorderWidth(width);
    updateStepButtonGeometry();
}

bool DoubleSpinBox::isBorderVisible() const {
    return d->appearance.isBorderVisible();
}

void DoubleSpinBox::setBorderVisible(bool visible) {
    d->appearance.setBorderVisible(visible);
    updateStepButtonGeometry();
}

int DoubleSpinBox::cornerRadius() const {
    return d->appearance.cornerRadius();
}

void DoubleSpinBox::setCornerRadius(int radius) {
    d->appearance.setCornerRadius(radius);
    updateStepButtonGeometry();
}

int DoubleSpinBox::contentPadding() const {
    return d->appearance.contentPadding();
}

void DoubleSpinBox::setContentPadding(int padding) {
    d->appearance.setContentPadding(padding);
}

int DoubleSpinBox::animationDuration() const {
    return d->appearance.animationDuration();
}

void DoubleSpinBox::setHasError(bool error) {
    if (hasError() == error)
        return;
    d->appearance.setHasError(error);
    emit hasErrorChanged(error);
}

QSize DoubleSpinBox::stepButtonSize() const {
    return d->m_stepButtonSize;
}

void DoubleSpinBox::setStepButtonSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_stepButtonSize == bounded)
        return;
    d->m_stepButtonSize = bounded;
    d->appearance.setTrailingControlWidth(d->m_stepButtonsVisible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateStepButtonGeometry();
}

int DoubleSpinBox::stepButtonSpacing() const {
    return d->m_stepButtonSpacing;
}

void DoubleSpinBox::setStepButtonSpacing(int spacing) {
    d->m_stepButtonSpacing = qMax(0, spacing);
    updateGeometry();
    updateStepButtonGeometry();
}

int DoubleSpinBox::stepButtonRightMargin() const {
    return d->m_stepButtonRightMargin;
}

void DoubleSpinBox::setStepButtonRightMargin(int margin) {
    d->m_stepButtonRightMargin = qMax(0, margin);
    d->appearance.setTrailingControlWidth(d->m_stepButtonsVisible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateStepButtonGeometry();
}

QSize DoubleSpinBox::stepIconSize() const {
    return d->m_upButton->iconSize();
}

void DoubleSpinBox::setStepIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    d->m_upButton->setIconSize(bounded);
    d->m_downButton->setIconSize(bounded);
}

QIcon DoubleSpinBox::stepUpIcon() const {
    return d->m_upButton->icon();
}

void DoubleSpinBox::setStepUpIcon(const QIcon& icon) {
    d->m_upButton->setIcon(icon);
}

QIcon DoubleSpinBox::stepDownIcon() const {
    return d->m_downButton->icon();
}

void DoubleSpinBox::setStepDownIcon(const QIcon& icon) {
    d->m_downButton->setIcon(icon);
}

bool DoubleSpinBox::iconHint() const {
    return d->m_upButton->iconHint() && d->m_downButton->iconHint();
}

void DoubleSpinBox::setIconHint(bool enabled) {
    d->m_upButton->setIconHint(enabled);
    d->m_downButton->setIconHint(enabled);
}

bool DoubleSpinBox::stepButtonsVisible() const {
    return d->m_stepButtonsVisible;
}

void DoubleSpinBox::setStepButtonsVisible(bool visible) {
    if (d->m_stepButtonsVisible == visible)
        return;
    d->m_stepButtonsVisible = visible;
    d->m_upButton->setVisible(visible);
    d->m_downButton->setVisible(visible);
    d->appearance.setTrailingControlWidth(visible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    updateGeometry();
}

QColor DoubleSpinBox::stepButtonNormalColor() const {
    return d->m_upButton->contentNormal();
}

void DoubleSpinBox::setStepButtonNormalColor(const QColor& color) {
    d->m_upButton->setContentNormal(color);
    d->m_downButton->setContentNormal(color);
}

QColor DoubleSpinBox::stepButtonHoverColor() const {
    return d->m_upButton->contentHover();
}

void DoubleSpinBox::setStepButtonHoverColor(const QColor& color) {
    d->m_upButton->setContentHover(color);
    d->m_downButton->setContentHover(color);
}

QColor DoubleSpinBox::stepButtonPressedColor() const {
    return d->m_upButton->contentPressed();
}

void DoubleSpinBox::setStepButtonPressedColor(const QColor& color) {
    d->m_upButton->setContentPressed(color);
    d->m_downButton->setContentPressed(color);
}

QColor DoubleSpinBox::stepButtonDisabledColor() const {
    return d->m_upButton->contentDisabled();
}

void DoubleSpinBox::setStepButtonDisabledColor(const QColor& color) {
    d->m_upButton->setContentDisabled(color);
    d->m_downButton->setContentDisabled(color);
}

QColor DoubleSpinBox::stepButtonBackgroundHover() const {
    return d->m_upButton->backgroundColor(ButtonState::Hover);
}

void DoubleSpinBox::setStepButtonBackgroundHover(const QColor& color) {
    d->m_upButton->setBackgroundHover(color);
    d->m_downButton->setBackgroundHover(color);
}

QColor DoubleSpinBox::stepButtonBackgroundPressed() const {
    return d->m_upButton->backgroundColor(ButtonState::Pressed);
}

void DoubleSpinBox::setStepButtonBackgroundPressed(const QColor& color) {
    d->m_upButton->setBackgroundPressed(color);
    d->m_downButton->setBackgroundPressed(color);
}

QColor DoubleSpinBox::stepButtonBackgroundDisabled() const {
    const QColor color = d->m_upButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void DoubleSpinBox::setStepButtonBackgroundDisabled(const QColor& color) {
    if (!color.isValid() || color.alpha() == 0) {
        d->m_upButton->clearBackgroundFill(ButtonState::Disabled);
        d->m_downButton->clearBackgroundFill(ButtonState::Disabled);
    } else {
        d->m_upButton->setBackgroundDisabled(color);
        d->m_downButton->setBackgroundDisabled(color);
    }
}

HoverIconButton* DoubleSpinBox::stepUpButton() const {
    return d->m_upButton;
}

HoverIconButton* DoubleSpinBox::stepDownButton() const {
    return d->m_downButton;
}

void DoubleSpinBox::setAnimationDuration(int duration) {
    d->appearance.setAnimationDuration(duration);
    d->m_upButton->setAnimationDuration(animationDuration());
    d->m_downButton->setAnimationDuration(animationDuration());
}

GlassStyle DoubleSpinBox::glassStyle() const {
    return d->appearance.glassStyle();
}

void DoubleSpinBox::setGlassStyle(const GlassStyle& style) {
    d->appearance.setGlassStyle(style);
}

bool DoubleSpinBox::isGlassEnabled() const {
    return glassStyle().enabled;
}

void DoubleSpinBox::setGlassEnabled(bool enabled) {
    auto style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double DoubleSpinBox::glassBlurRadius() const {
    return glassStyle().blurRadius;
}

void DoubleSpinBox::setGlassBlurRadius(double radius) {
    auto style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double DoubleSpinBox::glassDownsampleRatio() const {
    return glassStyle().downsampleRatio;
}

void DoubleSpinBox::setGlassDownsampleRatio(double ratio) {
    auto style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor DoubleSpinBox::glassTint() const {
    return glassStyle().tint;
}

void DoubleSpinBox::setGlassTint(const QColor& color) {
    auto style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double DoubleSpinBox::glassSaturation() const {
    return glassStyle().saturation;
}

void DoubleSpinBox::setGlassSaturation(double saturation) {
    auto style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double DoubleSpinBox::glassBrightness() const {
    return glassStyle().brightness;
}

void DoubleSpinBox::setGlassBrightness(double brightness) {
    auto style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double DoubleSpinBox::glassHue() const {
    return glassStyle().hueDegrees;
}

void DoubleSpinBox::setGlassHue(double degrees) {
    auto style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool DoubleSpinBox::glassEdgeHighlight() const {
    return glassStyle().edgeHighlight;
}

void DoubleSpinBox::setGlassEdgeHighlight(bool enabled) {
    auto style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor DoubleSpinBox::glassEdgeHighlightColor() const {
    return glassStyle().edgeHighlightColor;
}

void DoubleSpinBox::setGlassEdgeHighlightColor(const QColor& color) {
    auto style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool DoubleSpinBox::isGlassRealtime() const {
    return glassStyle().realtime;
}

void DoubleSpinBox::setGlassRealtime(bool realtime) {
    auto style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* DoubleSpinBox::glassSurface() const {
    return d->appearance.glassSurface();
}

SurfacePipeline* DoubleSpinBox::surfacePipeline() const {
    return d->appearance.surfacePipeline();
}

void DoubleSpinBox::refreshGlassBackdrop() {
    d->appearance.refreshGlassBackdrop();
}

QSize DoubleSpinBox::sizeHint() const {
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.sizeHintWithControls(QDoubleSpinBox::sizeHint(), stepButtonsHeight);
}

QSize DoubleSpinBox::minimumSizeHint() const {
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.minimumSizeHintWithControls(QDoubleSpinBox::minimumSizeHint(), stepButtonsHeight);
}

bool DoubleSpinBox::event(QEvent* event) {
    const bool handled = QDoubleSpinBox::event(event);
    d->appearance.handleEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange)
        updateStepButtonGeometry();
    return handled;
}

void DoubleSpinBox::paintEvent(QPaintEvent*) {
    updateStepButtons();
    const auto renderer = inputRenderer();
    InputPaintOption option;
    initLayoutOption(option);
    option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    d->appearance.paint(painter, option, *renderer);
}

void DoubleSpinBox::initLayoutOption(InputLayoutOption& option) const {
    d->appearance.initLayoutOption(option);
}

void DoubleSpinBox::initPaintOption(InputPaintOption& option) const {
    d->appearance.initPaintOption(option);
}

QColor DoubleSpinBox::animatedBorderColor() const {
    return d->appearance.currentBorderColor();
}

QColor DoubleSpinBox::animatedBackgroundColor() const {
    return d->appearance.currentBackgroundColor();
}

void DoubleSpinBox::resizeEvent(QResizeEvent* event) {
    QDoubleSpinBox::resizeEvent(event);
    updateStepButtonGeometry();
}

void DoubleSpinBox::updateStepButtonGeometry() {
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

void DoubleSpinBox::updateStepButtons() {
    const StepEnabled steps = stepEnabled();
    d->m_upButton->setEnabled(isEnabled() && (steps & StepUpEnabled));
    d->m_downButton->setEnabled(isEnabled() && (steps & StepDownEnabled));
}

} // namespace animatedwidgets

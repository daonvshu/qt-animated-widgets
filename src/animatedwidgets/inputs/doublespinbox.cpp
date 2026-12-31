#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/spinboxappearance.h"

#include "animatedwidgets/buttons/hovericonbutton.h"

#include <QLineEdit>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>

namespace animatedwidgets {

struct DoubleSpinBox::Private {
    explicit Private(DoubleSpinBox* owner)
        : appearance(owner,
                     {QStringLiteral("DoubleSpinBox"), QStringLiteral("Input")},
                     SpinBoxAppearance::Callbacks{
                         [owner] { return owner->lineEdit(); },
                         [owner] { owner->updateStepButtonGeometry(); },
                         [owner] { return owner->stepEnabled(); },
                         [owner](int padding) { emit owner->contentPaddingChanged(padding); }
                     })
    {
    }

    SpinBoxAppearance appearance;

    QPointer<HoverIconButton> m_upButton;
    QPointer<HoverIconButton> m_downButton;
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
    d->appearance.setTrailingControlWidth(d->m_stepButtonSize.width() + d->m_stepButtonRightMargin);

    d->m_upButton = new HoverIconButton(this);
    d->m_downButton = new HoverIconButton(this);
    d->m_upButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/stepup.svg")));
    d->m_downButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/stepdown.svg")));
    for (HoverIconButton* button : {d->m_upButton.data(), d->m_downButton.data()}) {
        button->setIconSize(QSize(12, 12));
        button->setAnimateContentColor(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
        button->setAutoRepeatDelay(350);
        button->setAutoRepeatInterval(80);
    }

    d->appearance.initialize(d->m_upButton.data(), d->m_downButton.data());

    connect(d->m_upButton.data(), &QPushButton::clicked, this, [this] { stepUp(); });
    connect(d->m_downButton.data(), &QPushButton::clicked, this, [this] { stepDown(); });
    connect(this, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this] { updateStepButtons(); });
    updateStepButtons();
}

DoubleSpinBox::~DoubleSpinBox() = default;

void DoubleSpinBox::setInputRenderer(const RendererPtr& renderer) {
    d->appearance.setInputRenderer(renderer);
}

DoubleSpinBox::RendererPtr DoubleSpinBox::inputRenderer() const {
    return d->appearance.inputRenderer();
}

void DoubleSpinBox::resetInputRenderer() {
    setInputRenderer({});
}

QString DoubleSpinBox::styleRole() const {
    return d->appearance.styleRole();
}

void DoubleSpinBox::setStyleRole(const QString& role) {
    d->appearance.setStyleRole(role);
}

ThemeContext* DoubleSpinBox::themeContext() const {
    return d->appearance.themeContext();
}

void DoubleSpinBox::setThemeContext(ThemeContext* context) {
    d->appearance.setThemeContext(context);
}

const ThemeBinding* DoubleSpinBox::themeBinding() const {
    return d->appearance.themeBinding();
}

const ResolvedStyleV2& DoubleSpinBox::resolvedStyle() const {
    return d->appearance.resolvedStyle();
}

StateSet DoubleSpinBox::currentStyleStates() const {
    return d->appearance.currentStyleStates();
}

SurfaceFill DoubleSpinBox::resolvedBackgroundFill(StateSet states) const {
    return d->appearance.resolvedBackgroundFill(states);
}

QColor DoubleSpinBox::resolvedBorderColor(StateSet states) const {
    return d->appearance.resolvedBorderColor(states);
}

qreal DoubleSpinBox::resolvedBorderWidth(StateSet states) const {
    return d->appearance.resolvedBorderWidth(states);
}

QColor DoubleSpinBox::resolvedTextColor(StateSet states) const {
    return d->appearance.resolvedTextColor(states);
}

void DoubleSpinBox::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    d->appearance.setBackgroundFill(states, fill);
}

void DoubleSpinBox::setBorderColor(StateSet states, const QColor& color) {
    d->appearance.setBorderColor(states, color);
}

void DoubleSpinBox::setTextColor(StateSet states, const QColor& color) {
    d->appearance.setTextColor(states, color);
}

void DoubleSpinBox::resetThemeOverrides() {
    d->appearance.resetThemeOverrides();
}

void DoubleSpinBox::clearBackgroundOverride(StateSet states) {
    d->appearance.clearBackgroundOverride(states);
}

void DoubleSpinBox::clearBorderOverride(StateSet states) {
    d->appearance.clearBorderOverride(states);
}

void DoubleSpinBox::clearTextOverride(StateSet states) {
    d->appearance.clearTextOverride(states);
}

void DoubleSpinBox::clearCornerRadiusOverride() {
    d->appearance.clearCornerRadiusOverride();
}

void DoubleSpinBox::clearBorderWidthOverride(StateSet states) {
    d->appearance.clearBorderWidthOverride(states);
}

void DoubleSpinBox::clearContentPaddingOverride() {
    d->appearance.clearContentPaddingOverride();
}

void DoubleSpinBox::clearAnimationDurationOverride() {
    d->appearance.clearAnimationDurationOverride();
}

void DoubleSpinBox::clearEasingCurveOverride() {
    d->appearance.clearEasingCurveOverride();
}

void DoubleSpinBox::clearRendererOverride() {
    d->appearance.clearRendererOverride();
}

void DoubleSpinBox::clearIconHintOverride() {
    d->appearance.clearIconHintOverride();
}

void DoubleSpinBox::clearStepButtonColorsOverride() {
    d->appearance.clearStepButtonColorsOverride();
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

qreal DoubleSpinBox::borderWidth() const {
    return d->appearance.borderWidth();
}

void DoubleSpinBox::setBorderWidth(qreal width) {
    d->appearance.setBorderWidth(width);
}

bool DoubleSpinBox::isBorderVisible() const {
    return d->appearance.isBorderVisible();
}

void DoubleSpinBox::setBorderVisible(bool visible) {
    d->appearance.setBorderVisible(visible);
}

int DoubleSpinBox::cornerRadius() const {
    return d->appearance.cornerRadius();
}

void DoubleSpinBox::setCornerRadius(int radius) {
    d->appearance.setCornerRadius(radius);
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

void DoubleSpinBox::setAnimationDuration(int duration) {
    d->appearance.setAnimationDuration(duration);
}

QEasingCurve::Type DoubleSpinBox::easingCurve() const {
    return d->appearance.easingCurve();
}

void DoubleSpinBox::setEasingCurve(QEasingCurve::Type curve) {
    d->appearance.setEasingCurve(curve);
}

void DoubleSpinBox::setHasError(bool error) {
    if (d->appearance.setHasError(error))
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
    if (d->m_upButton)
        return d->m_upButton->iconSize();
    if (d->m_downButton)
        return d->m_downButton->iconSize();
    return {};
}

void DoubleSpinBox::setStepIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    QPointer<DoubleSpinBox> selfGuard(this);
    if (const QPointer<HoverIconButton> upButton = d->m_upButton) {
        upButton->setIconSize(bounded);
        if (!selfGuard)
            return;
    }
    if (const QPointer<HoverIconButton> downButton = d->m_downButton)
        downButton->setIconSize(bounded);
}

QIcon DoubleSpinBox::stepUpIcon() const {
    return d->m_upButton ? d->m_upButton->icon() : QIcon();
}

void DoubleSpinBox::setStepUpIcon(const QIcon& icon) {
    if (d->m_upButton)
        d->m_upButton->setIcon(icon);
}

QIcon DoubleSpinBox::stepDownIcon() const {
    return d->m_downButton ? d->m_downButton->icon() : QIcon();
}

void DoubleSpinBox::setStepDownIcon(const QIcon& icon) {
    if (d->m_downButton)
        d->m_downButton->setIcon(icon);
}

bool DoubleSpinBox::iconHint() const {
    return d->appearance.iconHint();
}

void DoubleSpinBox::setIconHint(bool enabled) {
    d->appearance.setIconHint(enabled);
}

bool DoubleSpinBox::stepButtonsVisible() const {
    return d->m_stepButtonsVisible;
}

void DoubleSpinBox::setStepButtonsVisible(bool visible) {
    if (d->m_stepButtonsVisible == visible)
        return;
    d->m_stepButtonsVisible = visible;
    QPointer<DoubleSpinBox> selfGuard(this);
    if (const QPointer<HoverIconButton> upButton = d->m_upButton) {
        upButton->setVisible(visible);
        if (!selfGuard || d->m_stepButtonsVisible != visible)
            return;
    }
    if (const QPointer<HoverIconButton> downButton = d->m_downButton) {
        downButton->setVisible(visible);
        if (!selfGuard || d->m_stepButtonsVisible != visible)
            return;
    }
    d->appearance.setTrailingControlWidth(visible ? d->m_stepButtonSize.width() + d->m_stepButtonRightMargin : 0);
    if (!selfGuard)
        return;
    updateGeometry();
}

QColor DoubleSpinBox::stepButtonNormalColor() const {
    return d->appearance.stepButtonNormalColor();
}

void DoubleSpinBox::setStepButtonNormalColor(const QColor& color) {
    d->appearance.setStepButtonNormalColor(color);
}

QColor DoubleSpinBox::stepButtonHoverColor() const {
    return d->appearance.stepButtonHoverColor();
}

void DoubleSpinBox::setStepButtonHoverColor(const QColor& color) {
    d->appearance.setStepButtonHoverColor(color);
}

QColor DoubleSpinBox::stepButtonPressedColor() const {
    return d->appearance.stepButtonPressedColor();
}

void DoubleSpinBox::setStepButtonPressedColor(const QColor& color) {
    d->appearance.setStepButtonPressedColor(color);
}

QColor DoubleSpinBox::stepButtonDisabledColor() const {
    return d->appearance.stepButtonDisabledColor();
}

void DoubleSpinBox::setStepButtonDisabledColor(const QColor& color) {
    d->appearance.setStepButtonDisabledColor(color);
}

QColor DoubleSpinBox::stepButtonBackgroundHover() const {
    return d->appearance.stepButtonBackgroundHover();
}

void DoubleSpinBox::setStepButtonBackgroundHover(const QColor& color) {
    d->appearance.setStepButtonBackgroundHover(color);
}

QColor DoubleSpinBox::stepButtonBackgroundPressed() const {
    return d->appearance.stepButtonBackgroundPressed();
}

void DoubleSpinBox::setStepButtonBackgroundPressed(const QColor& color) {
    d->appearance.setStepButtonBackgroundPressed(color);
}

QColor DoubleSpinBox::stepButtonBackgroundDisabled() const {
    return d->appearance.stepButtonBackgroundDisabled();
}

void DoubleSpinBox::setStepButtonBackgroundDisabled(const QColor& color) {
    d->appearance.setStepButtonBackgroundDisabled(color);
}

HoverIconButton* DoubleSpinBox::stepUpButton() const {
    QPointer<const DoubleSpinBox> selfGuard(this);
    const_cast<DoubleSpinBox*>(this)->updateStepButtons();
    return selfGuard ? d->m_upButton.data() : nullptr;
}

HoverIconButton* DoubleSpinBox::stepDownButton() const {
    QPointer<const DoubleSpinBox> selfGuard(this);
    const_cast<DoubleSpinBox*>(this)->updateStepButtons();
    return selfGuard ? d->m_downButton.data() : nullptr;
}

SurfaceEffects* DoubleSpinBox::effects() const {
    return d->appearance.effects();
}

QSize DoubleSpinBox::sizeHint() const {
    if (!d->appearance.ensureThemeCurrent(true))
        return {};
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.sizeHintWithControls(QDoubleSpinBox::sizeHint(), stepButtonsHeight);
}

QSize DoubleSpinBox::minimumSizeHint() const {
    if (!d->appearance.ensureThemeCurrent(true))
        return {};
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.minimumSizeHintWithControls(QDoubleSpinBox::minimumSizeHint(), stepButtonsHeight);
}

void DoubleSpinBox::setLineEdit(QLineEdit* edit) {
    QDoubleSpinBox::setLineEdit(edit);
    if (d)
        d->appearance.syncActiveEditor(true);
}

bool DoubleSpinBox::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<DoubleSpinBox> selfGuard(this);
    const bool handled = QDoubleSpinBox::event(event);
    if (!selfGuard)
        return handled;
    d->appearance.handleEvent(event);
    if (!selfGuard)
        return handled;
    if (eventType == QEvent::LayoutDirectionChange)
        updateStepButtonGeometry();
    if (eventType == QEvent::Show
        || eventType == QEvent::EnabledChange
        || eventType == QEvent::ReadOnlyChange
        || eventType == QEvent::LayoutRequest) {
        updateStepButtons();
    }
    return handled;
}

void DoubleSpinBox::paintEvent(QPaintEvent*) {
    QPointer<DoubleSpinBox> selfGuard(this);
    updateStepButtons();
    if (!selfGuard)
        return;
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
    if (!d->m_upButton && !d->m_downButton)
        return;

    const QMargins extra = d->appearance.rendererInsets();
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    const int availableWidth = qMax(0, width() - d->m_stepButtonRightMargin - (rtl ? extra.left() : extra.right()));
    const int buttonWidth = qMin(d->m_stepButtonSize.width(), availableWidth);
    const int innerTop = extra.top();
    const int innerHeight = qMax(0, height() - extra.top() - extra.bottom());
    const int availableHeight = qMax(0, innerHeight - stepButtonsVerticalClearance);
    const int spacing = qMin(d->m_stepButtonSpacing, availableHeight);
    const int buttonHeight = qMin(d->m_stepButtonSize.height(), (availableHeight - spacing) / 2);
    const int top = innerTop + (innerHeight - 2 * buttonHeight - spacing) / 2;
    const int left = rtl
        ? (d->m_stepButtonRightMargin + extra.left())
        : (width() - d->m_stepButtonRightMargin - extra.right() - buttonWidth);

    QPointer<DoubleSpinBox> selfGuard(this);
    if (const QPointer<HoverIconButton> upButton = d->m_upButton) {
        upButton->setGeometry(left, top, buttonWidth, buttonHeight);
        if (!selfGuard)
            return;
    }
    if (const QPointer<HoverIconButton> downButton = d->m_downButton)
        downButton->setGeometry(left, top + buttonHeight + spacing, buttonWidth, buttonHeight);
}

void DoubleSpinBox::updateStepButtons() {
    if (d)
        d->appearance.syncStepButtonStates();
}

} // namespace animatedwidgets

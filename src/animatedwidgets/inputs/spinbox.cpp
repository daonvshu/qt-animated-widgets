#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/spinboxappearance.h"

#include "animatedwidgets/buttons/hovericonbutton.h"

#include <QLineEdit>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>

namespace animatedwidgets {

struct SpinBox::Private {
    explicit Private(SpinBox* owner)
        : appearance(owner,
                     {QStringLiteral("SpinBox"), QStringLiteral("Input")},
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

SpinBox::SpinBox(QWidget* parent)
    : QSpinBox(parent)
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
    connect(this, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] { updateStepButtons(); });
    updateStepButtons();
}

SpinBox::~SpinBox() = default;

void SpinBox::setInputRenderer(const RendererPtr& renderer) {
    d->appearance.setInputRenderer(renderer);
}

SpinBox::RendererPtr SpinBox::inputRenderer() const {
    return d->appearance.inputRenderer();
}

void SpinBox::resetInputRenderer() {
    setInputRenderer({});
}

QString SpinBox::styleRole() const {
    return d->appearance.styleRole();
}

void SpinBox::setStyleRole(const QString& role) {
    d->appearance.setStyleRole(role);
}

ThemeContext* SpinBox::themeContext() const {
    return d->appearance.themeContext();
}

void SpinBox::setThemeContext(ThemeContext* context) {
    d->appearance.setThemeContext(context);
}

const ThemeBinding* SpinBox::themeBinding() const {
    return d->appearance.themeBinding();
}

const ResolvedStyleV2& SpinBox::resolvedStyle() const {
    return d->appearance.resolvedStyle();
}

StateSet SpinBox::currentStyleStates() const {
    return d->appearance.currentStyleStates();
}

SurfaceFill SpinBox::resolvedBackgroundFill(StateSet states) const {
    return d->appearance.resolvedBackgroundFill(states);
}

QColor SpinBox::resolvedBorderColor(StateSet states) const {
    return d->appearance.resolvedBorderColor(states);
}

qreal SpinBox::resolvedBorderWidth(StateSet states) const {
    return d->appearance.resolvedBorderWidth(states);
}

QColor SpinBox::resolvedTextColor(StateSet states) const {
    return d->appearance.resolvedTextColor(states);
}

void SpinBox::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    d->appearance.setBackgroundFill(states, fill);
}

void SpinBox::setBorderColor(StateSet states, const QColor& color) {
    d->appearance.setBorderColor(states, color);
}

void SpinBox::setTextColor(StateSet states, const QColor& color) {
    d->appearance.setTextColor(states, color);
}

void SpinBox::resetThemeOverrides() {
    d->appearance.resetThemeOverrides();
}

void SpinBox::clearBackgroundOverride(StateSet states) {
    d->appearance.clearBackgroundOverride(states);
}

void SpinBox::clearBorderOverride(StateSet states) {
    d->appearance.clearBorderOverride(states);
}

void SpinBox::clearTextOverride(StateSet states) {
    d->appearance.clearTextOverride(states);
}

void SpinBox::clearCornerRadiusOverride() {
    d->appearance.clearCornerRadiusOverride();
}

void SpinBox::clearBorderWidthOverride(StateSet states) {
    d->appearance.clearBorderWidthOverride(states);
}

void SpinBox::clearContentPaddingOverride() {
    d->appearance.clearContentPaddingOverride();
}

void SpinBox::clearAnimationDurationOverride() {
    d->appearance.clearAnimationDurationOverride();
}

void SpinBox::clearEasingCurveOverride() {
    d->appearance.clearEasingCurveOverride();
}

void SpinBox::clearRendererOverride() {
    d->appearance.clearRendererOverride();
}

void SpinBox::clearIconHintOverride() {
    d->appearance.clearIconHintOverride();
}

void SpinBox::clearStepButtonColorsOverride() {
    d->appearance.clearStepButtonColorsOverride();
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

qreal SpinBox::borderWidth() const {
    return d->appearance.borderWidth();
}

void SpinBox::setBorderWidth(qreal width) {
    d->appearance.setBorderWidth(width);
}

bool SpinBox::isBorderVisible() const {
    return d->appearance.isBorderVisible();
}

void SpinBox::setBorderVisible(bool visible) {
    d->appearance.setBorderVisible(visible);
}

int SpinBox::cornerRadius() const {
    return d->appearance.cornerRadius();
}

void SpinBox::setCornerRadius(int radius) {
    d->appearance.setCornerRadius(radius);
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

void SpinBox::setAnimationDuration(int duration) {
    d->appearance.setAnimationDuration(duration);
}

QEasingCurve::Type SpinBox::easingCurve() const {
    return d->appearance.easingCurve();
}

void SpinBox::setEasingCurve(QEasingCurve::Type curve) {
    d->appearance.setEasingCurve(curve);
}

void SpinBox::setHasError(bool error) {
    if (d->appearance.setHasError(error))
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
    if (d->m_upButton)
        return d->m_upButton->iconSize();
    if (d->m_downButton)
        return d->m_downButton->iconSize();
    return {};
}

void SpinBox::setStepIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    QPointer<SpinBox> selfGuard(this);
    if (const QPointer<HoverIconButton> upButton = d->m_upButton) {
        upButton->setIconSize(bounded);
        if (!selfGuard)
            return;
    }
    if (const QPointer<HoverIconButton> downButton = d->m_downButton)
        downButton->setIconSize(bounded);
}

QIcon SpinBox::stepUpIcon() const {
    return d->m_upButton ? d->m_upButton->icon() : QIcon();
}

void SpinBox::setStepUpIcon(const QIcon& icon) {
    if (d->m_upButton)
        d->m_upButton->setIcon(icon);
}

QIcon SpinBox::stepDownIcon() const {
    return d->m_downButton ? d->m_downButton->icon() : QIcon();
}

void SpinBox::setStepDownIcon(const QIcon& icon) {
    if (d->m_downButton)
        d->m_downButton->setIcon(icon);
}

bool SpinBox::iconHint() const {
    return d->appearance.iconHint();
}

void SpinBox::setIconHint(bool enabled) {
    d->appearance.setIconHint(enabled);
}

bool SpinBox::stepButtonsVisible() const {
    return d->m_stepButtonsVisible;
}

void SpinBox::setStepButtonsVisible(bool visible) {
    if (d->m_stepButtonsVisible == visible)
        return;
    d->m_stepButtonsVisible = visible;
    QPointer<SpinBox> selfGuard(this);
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

QColor SpinBox::stepButtonNormalColor() const {
    return d->appearance.stepButtonNormalColor();
}

void SpinBox::setStepButtonNormalColor(const QColor& color) {
    d->appearance.setStepButtonNormalColor(color);
}

QColor SpinBox::stepButtonHoverColor() const {
    return d->appearance.stepButtonHoverColor();
}

void SpinBox::setStepButtonHoverColor(const QColor& color) {
    d->appearance.setStepButtonHoverColor(color);
}

QColor SpinBox::stepButtonPressedColor() const {
    return d->appearance.stepButtonPressedColor();
}

void SpinBox::setStepButtonPressedColor(const QColor& color) {
    d->appearance.setStepButtonPressedColor(color);
}

QColor SpinBox::stepButtonDisabledColor() const {
    return d->appearance.stepButtonDisabledColor();
}

void SpinBox::setStepButtonDisabledColor(const QColor& color) {
    d->appearance.setStepButtonDisabledColor(color);
}

QColor SpinBox::stepButtonBackgroundHover() const {
    return d->appearance.stepButtonBackgroundHover();
}

void SpinBox::setStepButtonBackgroundHover(const QColor& color) {
    d->appearance.setStepButtonBackgroundHover(color);
}

QColor SpinBox::stepButtonBackgroundPressed() const {
    return d->appearance.stepButtonBackgroundPressed();
}

void SpinBox::setStepButtonBackgroundPressed(const QColor& color) {
    d->appearance.setStepButtonBackgroundPressed(color);
}

QColor SpinBox::stepButtonBackgroundDisabled() const {
    return d->appearance.stepButtonBackgroundDisabled();
}

void SpinBox::setStepButtonBackgroundDisabled(const QColor& color) {
    d->appearance.setStepButtonBackgroundDisabled(color);
}

HoverIconButton* SpinBox::stepUpButton() const {
    QPointer<const SpinBox> selfGuard(this);
    const_cast<SpinBox*>(this)->updateStepButtons();
    return selfGuard ? d->m_upButton.data() : nullptr;
}

HoverIconButton* SpinBox::stepDownButton() const {
    QPointer<const SpinBox> selfGuard(this);
    const_cast<SpinBox*>(this)->updateStepButtons();
    return selfGuard ? d->m_downButton.data() : nullptr;
}

SurfaceEffects* SpinBox::effects() const {
    return d->appearance.effects();
}

QSize SpinBox::sizeHint() const {
    if (!d->appearance.ensureThemeCurrent(true))
        return {};
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.sizeHintWithControls(QSpinBox::sizeHint(), stepButtonsHeight);
}

QSize SpinBox::minimumSizeHint() const {
    if (!d->appearance.ensureThemeCurrent(true))
        return {};
    const int stepButtonsHeight = d->m_stepButtonsVisible ? 2 * d->m_stepButtonSize.height() + d->m_stepButtonSpacing + stepButtonsVerticalClearance : 0;
    return d->appearance.minimumSizeHintWithControls(QSpinBox::minimumSizeHint(), stepButtonsHeight);
}

void SpinBox::setLineEdit(QLineEdit* edit) {
    QSpinBox::setLineEdit(edit);
    if (d)
        d->appearance.syncActiveEditor(true);
}

bool SpinBox::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<SpinBox> selfGuard(this);
    const bool handled = QSpinBox::event(event);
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

void SpinBox::paintEvent(QPaintEvent*) {
    QPointer<SpinBox> selfGuard(this);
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

    QPointer<SpinBox> selfGuard(this);
    if (const QPointer<HoverIconButton> upButton = d->m_upButton) {
        upButton->setGeometry(left, top, buttonWidth, buttonHeight);
        if (!selfGuard)
            return;
    }
    if (const QPointer<HoverIconButton> downButton = d->m_downButton)
        downButton->setGeometry(left, top + buttonHeight + spacing, buttonWidth, buttonHeight);
}

void SpinBox::updateStepButtons() {
    if (d)
        d->appearance.syncStepButtonStates();
}

} // namespace animatedwidgets

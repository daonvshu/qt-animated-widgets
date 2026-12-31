#include "animatedwidgets/labels/clickableiconlabel.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/icontextpainter.h"
#include "animatedwidgets/labels/internal/iconlabelcontent.h"
#include "animatedwidgets/core/valuetransition.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>

namespace animatedwidgets {

struct ClickableIconLabel::Private {
    IconSpin m_iconSpin;

    explicit Private(ClickableIconLabel* owner)
        : m_contentTransition(owner)
    {
    }

    IconLabelContent m_content;
    ValueTransition m_contentTransition;
    bool m_underlineOnFocus = false;
    bool m_animateContentColor = true;
    int m_darkerStep = 15;
};

ClickableIconLabel::ClickableIconLabel(QWidget* parent)
    : LabelBase(parent)
    , d(new Private(this))
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setIconSize(QSize(16, 16));

    ColorTransitionUtils::configure(d->m_contentTransition);
    d->m_contentTransition.setDuration(300);
    connect(&d->m_contentTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(this, &LabelBase::pressed, this, [this] { refreshContentColor(); });
    connect(this, &LabelBase::released, this, [this] { refreshContentColor(); });
    connect(this, &LabelBase::toggled, this, [this] { refreshContentColor(); });
    refreshContentColor(true);
    initializeLabelTheme(QStringLiteral("ClickableIconLabel"));
}

ClickableIconLabel::~ClickableIconLabel() = default;

double ClickableIconLabel::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void ClickableIconLabel::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool ClickableIconLabel::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void ClickableIconLabel::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_content.iconVisible && !icon().isNull());
}

bool ClickableIconLabel::iconVisible() const {
    return d->m_content.iconVisible;
}

void ClickableIconLabel::setIconVisible(bool visible) {
    if (d->m_content.iconVisible == visible)
        return;
    d->m_content.iconVisible = visible;
    updateGeometry();
    update();
}

double ClickableIconLabel::iconRotation() const {
    return d->m_content.iconRotation;
}

void ClickableIconLabel::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_content.iconRotation == degrees)
        return;
    d->m_content.iconRotation = degrees;
    update();
}

bool ClickableIconLabel::iconHint() const {
    return d->m_content.iconHint;
}

void ClickableIconLabel::setIconHint(bool iconHint) {
    if (this->iconHint() == iconHint)
        return;
    d->m_content.iconHint = iconHint;
    update();
}

int ClickableIconLabel::iconSpacing() const {
    return d->m_content.spacing;
}

void ClickableIconLabel::setIconSpacing(int iconSpacing) {
    iconSpacing = qMax(0, iconSpacing);
    if (this->iconSpacing() == iconSpacing)
        return;
    d->m_content.spacing = iconSpacing;
    updateGeometry();
    update();
}

ClickableIconLabel::IconPlacement ClickableIconLabel::iconPlacement() const {
    return static_cast<IconPlacement>(d->m_content.placement);
}

void ClickableIconLabel::setIconPlacement(IconPlacement iconPlacement) {
    if (this->iconPlacement() == iconPlacement)
        return;
    d->m_content.placement = static_cast<IconTextOptions::Placement>(iconPlacement);
    updateGeometry();
    update();
}

Qt::Alignment ClickableIconLabel::contentAlignment() const {
    return d->m_content.alignment;
}

void ClickableIconLabel::setContentAlignment(Qt::Alignment contentAlignment) {
    if (this->contentAlignment() == contentAlignment)
        return;
    d->m_content.alignment = contentAlignment;
    update();
}

int ClickableIconLabel::contentHorizontalPadding() const {
    return d->m_content.horizontalPadding;
}

void ClickableIconLabel::setContentHorizontalPadding(int contentHorizontalPadding) {
    contentHorizontalPadding = qMax(0, contentHorizontalPadding);
    if (this->contentHorizontalPadding() == contentHorizontalPadding)
        return;
    d->m_content.horizontalPadding = contentHorizontalPadding;
    updateGeometry();
    update();
}

int ClickableIconLabel::contentVerticalPadding() const {
    return d->m_content.verticalPadding;
}

void ClickableIconLabel::setContentVerticalPadding(int contentVerticalPadding) {
    contentVerticalPadding = qMax(0, contentVerticalPadding);
    if (this->contentVerticalPadding() == contentVerticalPadding)
        return;
    d->m_content.verticalPadding = contentVerticalPadding;
    updateGeometry();
    update();
}

QColor ClickableIconLabel::contentNormal() const {
    return resolvedStyle().textColor({});
}

void ClickableIconLabel::setContentNormal(const QColor& color) {
    setLabelTextColor({}, color);
}

QColor ClickableIconLabel::contentHover() const {
    return resolvedStyle().textColor(StateSet(StyleState::Hover));
}

void ClickableIconLabel::setContentHover(const QColor& color) {
    setLabelTextColor(StateSet(StyleState::Hover), color);
}

QColor ClickableIconLabel::contentPressed() const {
    return resolvedStyle().textColor(StateSet(StyleState::Pressed));
}

void ClickableIconLabel::setContentPressed(const QColor& color) {
    setLabelTextColor(StateSet(StyleState::Pressed), color);
}

QColor ClickableIconLabel::contentDisabled() const {
    return resolvedStyle().textColor(StateSet(StyleState::Disabled));
}

void ClickableIconLabel::setContentDisabled(const QColor& color) {
    setLabelTextColor(StateSet(StyleState::Disabled), color);
}

QColor ClickableIconLabel::contentChecked() const {
    return resolvedStyle().textColor(StateSet(StyleState::Checked));
}

void ClickableIconLabel::setContentChecked(const QColor& color) {
    setLabelTextColor(StateSet(StyleState::Checked), color);
}

bool ClickableIconLabel::underlineOnFocus() const {
    return d->m_underlineOnFocus;
}

void ClickableIconLabel::setUnderlineOnFocus(bool enabled) {
    if (d->m_underlineOnFocus == enabled)
        return;
    d->m_underlineOnFocus = enabled;
    update();
}

bool ClickableIconLabel::animateContentColor() const {
    return d->m_animateContentColor;
}

void ClickableIconLabel::setAnimateContentColor(bool enabled) {
    if (d->m_animateContentColor == enabled)
        return;
    d->m_animateContentColor = enabled;
    refreshContentColor(!enabled);
}

int ClickableIconLabel::animationDuration() const {
    return d->m_contentTransition.duration();
}

void ClickableIconLabel::setAnimationDuration(int duration) {
    setLabelAnimationDuration(duration);
}

void ClickableIconLabel::onLabelStyleChanged() {
    d->m_contentTransition.setDuration(resolvedStyle().animationDuration(300));
    refreshContentColor(d->m_contentTransition.duration() == 0);
    update();
}

int ClickableIconLabel::darkerStep() const {
    return d->m_darkerStep;
}

void ClickableIconLabel::setDarkerStep(int step) {
    d->m_darkerStep = qMax(0, step);
    refreshContentColor();
}

ButtonState ClickableIconLabel::contentState() const {
    if (!isEnabled())
        return ButtonState::Disabled;
    if (isDown())
        return ButtonState::Pressed;
    if (isChecked())
        return ButtonState::Checked;
    return underMouse() ? ButtonState::Hover : ButtonState::Normal;
}

QColor ClickableIconLabel::targetContentColor() const {
    StateSet states;
    if (!isEnabled()) {
        states |= StyleState::Disabled;
    } else {
        if (isChecked())
            states |= StyleState::Checked;
        if (isDown())
            states |= StyleState::Pressed;
        if (underMouse())
            states |= StyleState::Hover;
    }
    const auto& style = resolvedStyle();
    const auto& coefficients = style.effectiveCoefficients;
    const auto explicitColor = [&](StyleState state) {
        return style.matchedStatesForProperty(StylePropertyNames::textColor(), state).contains(state)
            ? style.textColor(state) : QColor();
    };
    const StateSet matched = style.matchedStatesForProperty(StylePropertyNames::textColor(), states);
    const ButtonState current = contentState();
    const bool hasCoefficient = (current == ButtonState::Hover && coefficients.hoverIntensity)
        || (current == ButtonState::Pressed && coefficients.pressedIntensity)
        || (current == ButtonState::Checked && coefficients.checkedIntensity)
        || (current == ButtonState::Disabled && coefficients.disabledOpacity);
    if ((matched.count() > 1 || hasCoefficient) && style.textColor(states).isValid())
        return style.textColor(states);

    const QColor normal = contentNormal().isValid() ? contentNormal() : palette().color(QPalette::Link);
    QColor disabled = explicitColor(StyleState::Disabled);
    if (!disabled.isValid())
        disabled = palette().color(QPalette::Disabled, QPalette::WindowText);
    return ButtonStateColorUtils::resolve({normal, explicitColor(StyleState::Hover), explicitColor(StyleState::Pressed),
                                          explicitColor(StyleState::Checked), disabled}, current, d->m_darkerStep);
}

void ClickableIconLabel::refreshContentColor(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_contentTransition, targetContentColor(), immediate || !d->m_animateContentColor || !isVisible());
}

QColor ClickableIconLabel::animatedContentColor() const {
    return d->m_contentTransition.current().value<QColor>();
}

QSize ClickableIconLabel::sizeHint() const {
    return d->m_content.sizeHint(*this, d->m_content.options(*this, icon(), iconSize(), text(), {}));
}

void ClickableIconLabel::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_content.iconVisible && !icon().isNull());
    QPainter painter(this);
    drawContent(painter, WidgetMarginUtils::contentRectF(*this));
}

void ClickableIconLabel::drawContent(QPainter& painter, const QRectF& contentRect) {
    auto options = d->m_content.options(*this, icon(), iconSize(), text(), animatedContentColor());
    options.iconRotation = d->m_iconSpin.angle(options.iconRotation);
    if (d->m_underlineOnFocus && hasFocus())
        options.font.setUnderline(true);
    IconTextPainter::draw(painter, contentRect, options);
}

bool ClickableIconLabel::event(QEvent* event) {
    const QEvent::Type type = event->type();
    const QPointer<ClickableIconLabel> guard(this);
    const bool handled = LabelBase::event(event);
    if (!guard)
        return handled;

    switch (type) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::EnabledChange:
        case QEvent::PaletteChange:
        case QEvent::MouseButtonDblClick:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
            refreshContentColor();
            break;
        case QEvent::StyleChange:
            updateGeometry();
            refreshContentColor();
            update();
            break;
        case QEvent::ContentsRectChange:
        case QEvent::FontChange:
        case QEvent::LayoutDirectionChange:
            updateGeometry();
            update();
            break;
        case QEvent::Show:
            refreshContentColor(true);
            break;
        default:
            break;
    }
    return handled;
}

} // namespace animatedwidgets

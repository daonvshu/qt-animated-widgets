#include "animatedwidgets/buttons/radiobutton.h"

#include "animatedwidgets/buttons/internal/selectionappearance.h"
#include "animatedwidgets/utils/checkablelayout.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>

namespace animatedwidgets {

struct RadioButton::Private {
    explicit Private(RadioButton* owner)
        : m_appearance(owner,
                       SelectionAppearance::Config{
                           QStringList{QStringLiteral("RadioButton"), QStringLiteral("Selection")},
                           false,
                           [owner] {
                               return owner->isChecked()
                                   ? CheckableIconAnimator::Checked
                                   : CheckableIconAnimator::Unchecked;
                           }
                       })
    {
    }

    SelectionAppearance m_appearance;
};

RadioButton::RadioButton(QWidget* parent)
    : QRadioButton(parent)
    , d(new Private(this))
{
    connect(this, &QRadioButton::toggled, this, [this](bool checked) {
        d->m_appearance.syncCheckState(checked ? CheckableIconAnimator::Checked : CheckableIconAnimator::Unchecked);
    });
}

RadioButton::~RadioButton() = default;

QString RadioButton::styleRole() const {
    return d->m_appearance.styleRole();
}

void RadioButton::setStyleRole(const QString& role) {
    d->m_appearance.setStyleRole(role);
}

ThemeContext* RadioButton::themeContext() const {
    return d->m_appearance.themeContext();
}

void RadioButton::setThemeContext(ThemeContext* context) {
    d->m_appearance.setThemeContext(context);
}

const ThemeBinding* RadioButton::themeBinding() const {
    return d->m_appearance.themeBinding();
}

const ResolvedStyleV2& RadioButton::resolvedStyle() const {
    return d->m_appearance.resolvedStyle();
}

StateSet RadioButton::currentStyleStates() const {
    return d->m_appearance.currentStyleStates();
}

QColor RadioButton::resolvedCheckedIconColor(StateSet states) const {
    return d->m_appearance.resolvedCheckedIconColor(states);
}

QColor RadioButton::resolvedUncheckedIconColor(StateSet states) const {
    return d->m_appearance.resolvedUncheckedIconColor(states);
}

QColor RadioButton::resolvedTextColor(StateSet states) const {
    return d->m_appearance.resolvedTextColor(states);
}

void RadioButton::setCheckedIconColor(StateSet states, const QColor& color) {
    d->m_appearance.setCheckedIconColor(states, color);
}

void RadioButton::setUncheckedIconColor(StateSet states, const QColor& color) {
    d->m_appearance.setUncheckedIconColor(states, color);
}

void RadioButton::setTextColor(StateSet states, const QColor& color) {
    d->m_appearance.setTextColor(states, color);
}

void RadioButton::resetThemeOverrides() {
    d->m_appearance.resetThemeOverrides();
}

void RadioButton::clearCheckedIconColorOverride(StateSet states) {
    d->m_appearance.clearCheckedIconColorOverride(states);
}

void RadioButton::clearUncheckedIconColorOverride(StateSet states) {
    d->m_appearance.clearUncheckedIconColorOverride(states);
}

void RadioButton::clearTextColorOverride(StateSet states) {
    d->m_appearance.clearTextColorOverride(states);
}

void RadioButton::clearAnimationDurationOverride() {
    d->m_appearance.clearAnimationDurationOverride();
}

void RadioButton::clearIconHintOverride() {
    d->m_appearance.clearIconHintOverride();
}

double RadioButton::iconRotationSpeed() const {
    return d->m_appearance.iconRotationSpeed();
}

void RadioButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_appearance.setIconRotationSpeed(revolutionsPerSecond);
}

bool RadioButton::iconRotating() const {
    return d->m_appearance.iconRotating();
}

void RadioButton::setIconRotating(bool rotating) {
    d->m_appearance.setIconRotating(rotating);
}

bool RadioButton::iconVisible() const {
    return d->m_appearance.iconVisible();
}

void RadioButton::setIconVisible(bool visible) {
    d->m_appearance.setIconVisible(visible);
}

double RadioButton::iconRotation() const {
    return d->m_appearance.iconRotation();
}

void RadioButton::setIconRotation(double degrees) {
    d->m_appearance.setIconRotation(degrees);
}

void RadioButton::checkStateSet() {
    QPointer<RadioButton> selfGuard(this);
    QRadioButton::checkStateSet();
    if (!selfGuard)
        return;
    d->m_appearance.syncCheckState(isChecked() ? CheckableIconAnimator::Checked : CheckableIconAnimator::Unchecked);
}

QPixmap RadioButton::checkedIcon() const {
    return d->m_appearance.icon(CheckableIconAnimator::Checked);
}

void RadioButton::setCheckedIcon(const QPixmap& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Checked, icon);
}

void RadioButton::setCheckedIcon(const QIcon& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Checked, icon);
}

QPixmap RadioButton::uncheckedIcon() const {
    return d->m_appearance.icon(CheckableIconAnimator::Unchecked);
}

void RadioButton::setUncheckedIcon(const QPixmap& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Unchecked, icon);
}

void RadioButton::setUncheckedIcon(const QIcon& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Unchecked, icon);
}

bool RadioButton::iconHint() const {
    return d->m_appearance.iconHint();
}

void RadioButton::setIconHint(bool enabled) {
    d->m_appearance.setIconHint(enabled);
}

QColor RadioButton::checkedIconColor() const {
    return d->m_appearance.resolvedCheckedIconColor(StateSet(StyleState::Checked));
}

void RadioButton::setCheckedIconColor(const QColor& color) {
    d->m_appearance.setCheckedIconColor({}, color);
}

QColor RadioButton::uncheckedIconColor() const {
    return d->m_appearance.resolvedUncheckedIconColor({});
}

void RadioButton::setUncheckedIconColor(const QColor& color) {
    d->m_appearance.setUncheckedIconColor({}, color);
}

QColor RadioButton::textColor() const {
    return d->m_appearance.resolvedTextColor({});
}

void RadioButton::setTextColor(const QColor& color) {
    d->m_appearance.setTextColor({}, color);
}

QSize RadioButton::iconSize() const {
    return d->m_appearance.iconSize();
}

void RadioButton::setIconSize(const QSize& size) {
    d->m_appearance.setIconSize(size);
}

int RadioButton::iconSpacing() const {
    return d->m_appearance.iconSpacing();
}

void RadioButton::setIconSpacing(int spacing) {
    d->m_appearance.setIconSpacing(spacing);
}

int RadioButton::animationDuration() const {
    return d->m_appearance.animationDuration();
}

void RadioButton::setAnimationDuration(int duration) {
    d->m_appearance.setAnimationDuration(duration);
}

Qt::Alignment RadioButton::contentAlignment() const {
    return d->m_appearance.contentAlignment();
}

void RadioButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_appearance.setContentAlignment(alignment);
}

QSize RadioButton::sizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    const QSize content = CheckableLayout::sizeHint(d->m_appearance.layoutOptions());
    return WidgetMarginUtils::expandByMargins(content, WidgetMarginUtils::contentMargins(*this));
}

bool RadioButton::hitButton(const QPoint& pos) const {
    const auto layout = CheckableLayout::calculate(WidgetMarginUtils::contentRectF(*this), d->m_appearance.layoutOptions());
    return layout.contentRect.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

bool RadioButton::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    d->m_appearance.handleEventBeforeBase(event);
    QPointer<RadioButton> selfGuard(this);
    const bool handled = QRadioButton::event(event);
    if (!selfGuard)
        return handled;
    d->m_appearance.handleEventAfterBase(eventType);
    return handled;
}

void RadioButton::paintEvent(QPaintEvent*) {
    d->m_appearance.preparePaint();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const auto layout = CheckableLayout::calculate(WidgetMarginUtils::contentRectF(*this), d->m_appearance.layoutOptions());
    if (layout.contentRect.isEmpty())
        return;

    if (d->m_appearance.iconVisible())
        drawIndicator(painter, layout.indicatorRect);

    if (!text().isEmpty() && !layout.textRect.isEmpty())
        drawText(painter, layout.textRect);
}

void RadioButton::drawIndicator(QPainter& painter, const QRectF& indicatorRect) {
    d->m_appearance.paintIndicator(painter, indicatorRect);
}

void RadioButton::drawText(QPainter& painter, const QRectF& textRect) {
    d->m_appearance.paintText(painter, textRect);
}

void RadioButton::changeEvent(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<RadioButton> selfGuard(this);
    QRadioButton::changeEvent(event);
    if (!selfGuard)
        return;
    d->m_appearance.handleChangeEvent(eventType);
}

} // namespace animatedwidgets

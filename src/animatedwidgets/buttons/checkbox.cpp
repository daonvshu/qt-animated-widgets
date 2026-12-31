#include "animatedwidgets/buttons/checkbox.h"

#include "animatedwidgets/buttons/internal/selectionappearance.h"
#include "animatedwidgets/utils/checkablelayout.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>

namespace animatedwidgets {

namespace {

int toAnimatorState(Qt::CheckState state) {
    switch (state) {
        case Qt::PartiallyChecked:
            return CheckableIconAnimator::PartiallyChecked;
        case Qt::Checked:
            return CheckableIconAnimator::Checked;
        case Qt::Unchecked:
        default:
            return CheckableIconAnimator::Unchecked;
    }
}

} // namespace

struct CheckBox::Private {
    explicit Private(CheckBox* owner)
        : m_appearance(owner,
                       SelectionAppearance::Config{
                           QStringList{QStringLiteral("CheckBox"), QStringLiteral("Selection")},
                           true,
                           [owner] { return toAnimatorState(owner->checkState()); }
                       })
    {
    }

    SelectionAppearance m_appearance;
};

CheckBox::CheckBox(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    connect(this, QOverload<int>::of(&QCheckBox::stateChanged), this, [this](int state) {
        d->m_appearance.syncCheckState(toAnimatorState(static_cast<Qt::CheckState>(state)));
    });
}

CheckBox::~CheckBox() = default;

QString CheckBox::styleRole() const {
    return d->m_appearance.styleRole();
}

void CheckBox::setStyleRole(const QString& role) {
    d->m_appearance.setStyleRole(role);
}

ThemeContext* CheckBox::themeContext() const {
    return d->m_appearance.themeContext();
}

void CheckBox::setThemeContext(ThemeContext* context) {
    d->m_appearance.setThemeContext(context);
}

const ThemeBinding* CheckBox::themeBinding() const {
    return d->m_appearance.themeBinding();
}

const ResolvedStyleV2& CheckBox::resolvedStyle() const {
    return d->m_appearance.resolvedStyle();
}

StateSet CheckBox::currentStyleStates() const {
    return d->m_appearance.currentStyleStates();
}

QColor CheckBox::resolvedCheckedIconColor(StateSet states) const {
    return d->m_appearance.resolvedCheckedIconColor(states);
}

QColor CheckBox::resolvedUncheckedIconColor(StateSet states) const {
    return d->m_appearance.resolvedUncheckedIconColor(states);
}

QColor CheckBox::resolvedPartiallyCheckedIconColor(StateSet states) const {
    return d->m_appearance.resolvedPartiallyCheckedIconColor(states);
}

QColor CheckBox::resolvedTextColor(StateSet states) const {
    return d->m_appearance.resolvedTextColor(states);
}

void CheckBox::setCheckedIconColor(StateSet states, const QColor& color) {
    d->m_appearance.setCheckedIconColor(states, color);
}

void CheckBox::setUncheckedIconColor(StateSet states, const QColor& color) {
    d->m_appearance.setUncheckedIconColor(states, color);
}

void CheckBox::setPartiallyCheckedIconColor(StateSet states, const QColor& color) {
    d->m_appearance.setPartiallyCheckedIconColor(states, color);
}

void CheckBox::setTextColor(StateSet states, const QColor& color) {
    d->m_appearance.setTextColor(states, color);
}

void CheckBox::resetThemeOverrides() {
    d->m_appearance.resetThemeOverrides();
}

void CheckBox::clearCheckedIconColorOverride(StateSet states) {
    d->m_appearance.clearCheckedIconColorOverride(states);
}

void CheckBox::clearUncheckedIconColorOverride(StateSet states) {
    d->m_appearance.clearUncheckedIconColorOverride(states);
}

void CheckBox::clearPartiallyCheckedIconColorOverride(StateSet states) {
    d->m_appearance.clearPartiallyCheckedIconColorOverride(states);
}

void CheckBox::clearTextColorOverride(StateSet states) {
    d->m_appearance.clearTextColorOverride(states);
}

void CheckBox::clearAnimationDurationOverride() {
    d->m_appearance.clearAnimationDurationOverride();
}

void CheckBox::clearIconHintOverride() {
    d->m_appearance.clearIconHintOverride();
}

double CheckBox::iconRotationSpeed() const {
    return d->m_appearance.iconRotationSpeed();
}

void CheckBox::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_appearance.setIconRotationSpeed(revolutionsPerSecond);
}

bool CheckBox::iconRotating() const {
    return d->m_appearance.iconRotating();
}

void CheckBox::setIconRotating(bool rotating) {
    d->m_appearance.setIconRotating(rotating);
}

bool CheckBox::iconVisible() const {
    return d->m_appearance.iconVisible();
}

void CheckBox::setIconVisible(bool visible) {
    d->m_appearance.setIconVisible(visible);
}

double CheckBox::iconRotation() const {
    return d->m_appearance.iconRotation();
}

void CheckBox::setIconRotation(double degrees) {
    d->m_appearance.setIconRotation(degrees);
}

void CheckBox::checkStateSet() {
    QPointer<CheckBox> selfGuard(this);
    QCheckBox::checkStateSet();
    if (!selfGuard)
        return;
    d->m_appearance.syncCheckState(toAnimatorState(checkState()));
}

QPixmap CheckBox::checkedIcon() const {
    return d->m_appearance.icon(CheckableIconAnimator::Checked);
}

void CheckBox::setCheckedIcon(const QPixmap& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Checked, icon);
}

void CheckBox::setCheckedIcon(const QIcon& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Checked, icon);
}

QPixmap CheckBox::uncheckedIcon() const {
    return d->m_appearance.icon(CheckableIconAnimator::Unchecked);
}

void CheckBox::setUncheckedIcon(const QPixmap& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Unchecked, icon);
}

void CheckBox::setUncheckedIcon(const QIcon& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::Unchecked, icon);
}

QPixmap CheckBox::partiallyCheckedIcon() const {
    return d->m_appearance.icon(CheckableIconAnimator::PartiallyChecked);
}

void CheckBox::setPartiallyCheckedIcon(const QPixmap& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::PartiallyChecked, icon);
}

void CheckBox::setPartiallyCheckedIcon(const QIcon& icon) {
    d->m_appearance.setIcon(CheckableIconAnimator::PartiallyChecked, icon);
}

bool CheckBox::iconHint() const {
    return d->m_appearance.iconHint();
}

void CheckBox::setIconHint(bool enabled) {
    d->m_appearance.setIconHint(enabled);
}

QColor CheckBox::checkedIconColor() const {
    return d->m_appearance.resolvedCheckedIconColor(StateSet(StyleState::Checked));
}

void CheckBox::setCheckedIconColor(const QColor& color) {
    d->m_appearance.setCheckedIconColor({}, color);
}

QColor CheckBox::uncheckedIconColor() const {
    return d->m_appearance.resolvedUncheckedIconColor({});
}

void CheckBox::setUncheckedIconColor(const QColor& color) {
    d->m_appearance.setUncheckedIconColor({}, color);
}

QColor CheckBox::partiallyCheckedIconColor() const {
    return d->m_appearance.resolvedPartiallyCheckedIconColor(StateSet(StyleState::Checked));
}

void CheckBox::setPartiallyCheckedIconColor(const QColor& color) {
    d->m_appearance.setPartiallyCheckedIconColor({}, color);
}

QColor CheckBox::textColor() const {
    return d->m_appearance.resolvedTextColor({});
}

void CheckBox::setTextColor(const QColor& color) {
    d->m_appearance.setTextColor({}, color);
}

QSize CheckBox::iconSize() const {
    return d->m_appearance.iconSize();
}

void CheckBox::setIconSize(const QSize& size) {
    d->m_appearance.setIconSize(size);
}

int CheckBox::iconSpacing() const {
    return d->m_appearance.iconSpacing();
}

void CheckBox::setIconSpacing(int spacing) {
    d->m_appearance.setIconSpacing(spacing);
}

int CheckBox::animationDuration() const {
    return d->m_appearance.animationDuration();
}

void CheckBox::setAnimationDuration(int duration) {
    d->m_appearance.setAnimationDuration(duration);
}

Qt::Alignment CheckBox::contentAlignment() const {
    return d->m_appearance.contentAlignment();
}

void CheckBox::setContentAlignment(Qt::Alignment alignment) {
    d->m_appearance.setContentAlignment(alignment);
}

QSize CheckBox::sizeHint() const {
    if (!d->m_appearance.ensureThemeCurrent(true))
        return {};
    const QSize content = CheckableLayout::sizeHint(d->m_appearance.layoutOptions());
    return WidgetMarginUtils::expandByMargins(content, WidgetMarginUtils::contentMargins(*this));
}

bool CheckBox::hitButton(const QPoint& pos) const {
    const auto layout = CheckableLayout::calculate(WidgetMarginUtils::contentRectF(*this), d->m_appearance.layoutOptions());
    return layout.contentRect.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

bool CheckBox::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    d->m_appearance.handleEventBeforeBase(event);
    QPointer<CheckBox> selfGuard(this);
    const bool handled = QCheckBox::event(event);
    if (!selfGuard)
        return handled;
    d->m_appearance.handleEventAfterBase(eventType);
    return handled;
}

void CheckBox::paintEvent(QPaintEvent*) {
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

void CheckBox::drawIndicator(QPainter& painter, const QRectF& indicatorRect) {
    d->m_appearance.paintIndicator(painter, indicatorRect);
}

void CheckBox::drawText(QPainter& painter, const QRectF& textRect) {
    d->m_appearance.paintText(painter, textRect);
}

void CheckBox::changeEvent(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<CheckBox> selfGuard(this);
    QCheckBox::changeEvent(event);
    if (!selfGuard)
        return;
    d->m_appearance.handleChangeEvent(eventType);
}

} // namespace animatedwidgets

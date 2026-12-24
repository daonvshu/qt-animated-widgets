#include "animatedwidgets/inputs/iconlineedit.h"

#include "animatedwidgets/buttons/hovericonbutton.h"

#include <QEvent>
#include <QResizeEvent>

namespace animatedwidgets {

struct IconLineEdit::Private {
    HoverIconButton* m_leadingButton = nullptr;
    HoverIconButton* m_trailingButton = nullptr;
    QIcon m_leadingIcon;
    QIcon m_trailingIcon;
    QSize m_leadingIconSize = QSize(16, 16);
    QSize m_trailingIconSize = QSize(16, 16);
    bool m_leadingVisible = true;
    bool m_trailingVisible = true;
    int m_iconSpacing = 6;
};

IconLineEdit::IconLineEdit(QWidget* parent)
    : LineEdit(parent)
    , d(new Private)
{
    Q_INIT_RESOURCE(inputs);
    d->m_leadingButton = new HoverIconButton(this);
    d->m_trailingButton = new HoverIconButton(this);
    for (auto* button : {d->m_leadingButton, d->m_trailingButton}) {
        button->resize(26, 26);
        button->setVisible(false);
        button->setFocusPolicy(Qt::NoFocus);
        button->setIconSize(QSize(16, 16));
        button->setAnimationDuration(animationDuration());
        button->setContentNormal(QColor(QStringLiteral("#64748b")));
        button->setAnimateContentColor(true);
    }
    d->m_leadingButton->setBackgroundHover(QColor(0, 0, 0, 0));
    d->m_trailingButton->setCursor(Qt::PointingHandCursor);
    d->m_trailingButton->setContentHover(QColor(QStringLiteral("#3478f6")));
    d->m_trailingButton->setBackgroundHover(QColor(QStringLiteral("#e9effb")));
    d->m_trailingButton->setAnimateContentColor(true);
    connect(d->m_leadingButton, &QPushButton::clicked, this, &IconLineEdit::leadingIconClicked);
    connect(d->m_trailingButton, &QPushButton::clicked, this, &IconLineEdit::trailingIconClicked);
    IconLineEdit::updateContentMargins();
}

IconLineEdit::~IconLineEdit() = default;

QIcon IconLineEdit::leadingIcon() const {
    return d->m_leadingIcon;
}

void IconLineEdit::setLeadingIcon(const QIcon& icon) {
    d->m_leadingIcon = icon;
    d->m_leadingButton->setIcon(icon);
    d->m_leadingButton->setVisible(d->m_leadingVisible && !icon.isNull());
    updateContentMargins();
    updateGeometry();
}

QIcon IconLineEdit::trailingIcon() const {
    return d->m_trailingIcon;
}

void IconLineEdit::setTrailingIcon(const QIcon& icon) {
    d->m_trailingIcon = icon;
    d->m_trailingButton->setIcon(icon);
    d->m_trailingButton->setVisible(d->m_trailingVisible && !icon.isNull());
    updateContentMargins();
    updateGeometry();
}

bool IconLineEdit::iconHint() const {
    return leadingIconHint() && trailingIconHint();
}

void IconLineEdit::setIconHint(bool enabled) {
    setLeadingIconHint(enabled);
    setTrailingIconHint(enabled);
}

bool IconLineEdit::leadingIconHint() const {
    return d->m_leadingButton->iconHint();
}

void IconLineEdit::setLeadingIconHint(bool enabled) {
    d->m_leadingButton->setIconHint(enabled);
}

bool IconLineEdit::trailingIconHint() const {
    return d->m_trailingButton->iconHint();
}

void IconLineEdit::setTrailingIconHint(bool enabled) {
    d->m_trailingButton->setIconHint(enabled);
}

QSize IconLineEdit::leadingIconSize() const {
    return d->m_leadingIconSize;
}

void IconLineEdit::setLeadingIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_leadingIconSize == bounded)
        return;
    d->m_leadingIconSize = bounded;
    updateContentMargins();
    updateGeometry();
}

QSize IconLineEdit::trailingIconSize() const {
    return d->m_trailingIconSize;
}

void IconLineEdit::setTrailingIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_trailingIconSize == bounded)
        return;
    d->m_trailingIconSize = bounded;
    updateContentMargins();
    updateGeometry();
}

bool IconLineEdit::leadingIconVisible() const {
    return d->m_leadingVisible;
}

void IconLineEdit::setLeadingIconVisible(bool visible) {
    d->m_leadingVisible = visible;
    d->m_leadingButton->setVisible(visible && !d->m_leadingIcon.isNull());
    updateContentMargins();
    updateGeometry();
}

bool IconLineEdit::trailingIconVisible() const {
    return d->m_trailingVisible;
}

void IconLineEdit::setTrailingIconVisible(bool visible) {
    d->m_trailingVisible = visible;
    d->m_trailingButton->setVisible(visible && !d->m_trailingIcon.isNull());
    updateContentMargins();
    updateGeometry();
}

double IconLineEdit::leadingIconRotation() const {
    return d->m_leadingButton->embeddedIconRotation();
}

void IconLineEdit::setLeadingIconRotation(double degrees) {
    d->m_leadingButton->setEmbeddedIconRotation(degrees);
}

double IconLineEdit::leadingIconRotationSpeed() const {
    return d->m_leadingButton->embeddedIconRotationSpeed();
}

void IconLineEdit::setLeadingIconRotationSpeed(double revolutionsPerSecond) {
    d->m_leadingButton->setEmbeddedIconRotationSpeed(revolutionsPerSecond);
}

bool IconLineEdit::leadingIconRotating() const {
    return d->m_leadingButton->embeddedIconRotating();
}

void IconLineEdit::setLeadingIconRotating(bool rotating) {
    d->m_leadingButton->setEmbeddedIconRotating(rotating);
}

double IconLineEdit::trailingIconRotation() const {
    return d->m_trailingButton->embeddedIconRotation();
}

void IconLineEdit::setTrailingIconRotation(double degrees) {
    d->m_trailingButton->setEmbeddedIconRotation(degrees);
}

double IconLineEdit::trailingIconRotationSpeed() const {
    return d->m_trailingButton->embeddedIconRotationSpeed();
}

void IconLineEdit::setTrailingIconRotationSpeed(double revolutionsPerSecond) {
    d->m_trailingButton->setEmbeddedIconRotationSpeed(revolutionsPerSecond);
}

bool IconLineEdit::trailingIconRotating() const {
    return d->m_trailingButton->embeddedIconRotating();
}

void IconLineEdit::setTrailingIconRotating(bool rotating) {
    d->m_trailingButton->setEmbeddedIconRotating(rotating);
}

int IconLineEdit::iconSpacing() const {
    return d->m_iconSpacing;
}

void IconLineEdit::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateContentMargins();
}

QColor IconLineEdit::leadingIconNormalColor() const {
    return d->m_leadingButton->contentNormal();
}

void IconLineEdit::setLeadingIconNormalColor(const QColor& color) {
    d->m_leadingButton->setContentNormal(color);
}

QColor IconLineEdit::leadingIconHoverColor() const {
    return d->m_leadingButton->contentHover();
}

void IconLineEdit::setLeadingIconHoverColor(const QColor& color) {
    d->m_leadingButton->setContentHover(color);
}

QColor IconLineEdit::leadingIconPressedColor() const {
    return d->m_leadingButton->contentPressed();
}

void IconLineEdit::setLeadingIconPressedColor(const QColor& color) {
    d->m_leadingButton->setContentPressed(color);
}

QColor IconLineEdit::leadingIconDisabledColor() const {
    return d->m_leadingButton->contentDisabled();
}

void IconLineEdit::setLeadingIconDisabledColor(const QColor& color) {
    d->m_leadingButton->setContentDisabled(color);
}

QColor IconLineEdit::leadingIconBackgroundHover() const {
    return d->m_leadingButton->backgroundColor(ButtonState::Hover);
}

void IconLineEdit::setLeadingIconBackgroundHover(const QColor& color) {
    d->m_leadingButton->setBackgroundHover(color);
}

QColor IconLineEdit::leadingIconBackgroundPressed() const {
    return d->m_leadingButton->backgroundColor(ButtonState::Pressed);
}

void IconLineEdit::setLeadingIconBackgroundPressed(const QColor& color) {
    d->m_leadingButton->setBackgroundPressed(color);
}

QColor IconLineEdit::leadingIconBackgroundDisabled() const {
    const QColor color = d->m_leadingButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void IconLineEdit::setLeadingIconBackgroundDisabled(const QColor& color) {
    if (!color.isValid() || color.alpha() == 0)
        d->m_leadingButton->clearBackgroundFill(ButtonState::Disabled);
    else
        d->m_leadingButton->setBackgroundDisabled(color);
}

QColor IconLineEdit::trailingIconNormalColor() const {
    return d->m_trailingButton->contentNormal();
}

void IconLineEdit::setTrailingIconNormalColor(const QColor& color) {
    d->m_trailingButton->setContentNormal(color);
}

QColor IconLineEdit::trailingIconHoverColor() const {
    return d->m_trailingButton->contentHover();
}

void IconLineEdit::setTrailingIconHoverColor(const QColor& color) {
    d->m_trailingButton->setContentHover(color);
}

QColor IconLineEdit::trailingIconPressedColor() const {
    return d->m_trailingButton->contentPressed();
}

void IconLineEdit::setTrailingIconPressedColor(const QColor& color) {
    d->m_trailingButton->setContentPressed(color);
}

QColor IconLineEdit::trailingIconDisabledColor() const {
    return d->m_trailingButton->contentDisabled();
}

void IconLineEdit::setTrailingIconDisabledColor(const QColor& color) {
    d->m_trailingButton->setContentDisabled(color);
}

QColor IconLineEdit::trailingIconBackgroundHover() const {
    return d->m_trailingButton->backgroundColor(ButtonState::Hover);
}

void IconLineEdit::setTrailingIconBackgroundHover(const QColor& color) {
    d->m_trailingButton->setBackgroundHover(color);
}

QColor IconLineEdit::trailingIconBackgroundPressed() const {
    return d->m_trailingButton->backgroundColor(ButtonState::Pressed);
}

void IconLineEdit::setTrailingIconBackgroundPressed(const QColor& color) {
    d->m_trailingButton->setBackgroundPressed(color);
}

QColor IconLineEdit::trailingIconBackgroundDisabled() const {
    const QColor color = d->m_trailingButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void IconLineEdit::setTrailingIconBackgroundDisabled(const QColor& color) {
    if (!color.isValid() || color.alpha() == 0)
        d->m_trailingButton->clearBackgroundFill(ButtonState::Disabled);
    else
        d->m_trailingButton->setBackgroundDisabled(color);
}

HoverIconButton* IconLineEdit::leadingButton() const {
    return d->m_leadingButton;
}

HoverIconButton* IconLineEdit::trailingButton() const {
    return d->m_trailingButton;
}

void IconLineEdit::setAnimationDuration(int duration) {
    LineEdit::setAnimationDuration(duration);
    d->m_leadingButton->setAnimationDuration(animationDuration());
    d->m_trailingButton->setAnimationDuration(animationDuration());
}

QSize IconLineEdit::sizeHint() const {
    const QSize baseHint = LineEdit::sizeHint();
    if (!baseHint.isValid())
        return baseHint;
    return expandHintForIcons(baseHint);
}

QSize IconLineEdit::minimumSizeHint() const {
    const QSize baseHint = LineEdit::minimumSizeHint();
    if (!baseHint.isValid())
        return baseHint;
    return expandHintForIcons(baseHint);
}

QSize IconLineEdit::expandHintForIcons(QSize hint) const {
    const QMargins extra = rendererInsets();
    int iconHeight = 0;
    int leadingWidth = contentPadding();
    int trailingWidth = contentPadding();
    if (d->m_leadingVisible && !d->m_leadingIcon.isNull()) {
        iconHeight = qMax(iconHeight, qMax(d->m_leadingIconSize.width(), d->m_leadingIconSize.height()));
        leadingWidth += d->m_leadingIconSize.width() + d->m_iconSpacing;
    }
    if (d->m_trailingVisible && !d->m_trailingIcon.isNull()) {
        iconHeight = qMax(iconHeight, qMax(d->m_trailingIconSize.width(), d->m_trailingIconSize.height()));
        trailingWidth += d->m_trailingIconSize.width() + d->m_iconSpacing;
    }
    const QMargins currentMargins = textMargins();
    const int desiredHorizontal = leadingWidth + trailingWidth + extra.left() + extra.right();
    const int extraWidth = desiredHorizontal - (currentMargins.left() + currentMargins.right());
    if (extraWidth > 0)
        hint.setWidth(hint.width() + extraWidth);
    if (iconHeight > 0)
        hint.setHeight(qMax(hint.height(), iconHeight + iconButtonPadding + iconButtonVerticalClearance + extra.top() + extra.bottom()));
    return hint;
}

void IconLineEdit::resizeEvent(QResizeEvent* event) {
    LineEdit::resizeEvent(event);
    updateContentMargins();
}

bool IconLineEdit::event(QEvent* event) {
    const bool handled = LineEdit::event(event);
    if (event->type() == QEvent::LayoutDirectionChange && d->m_leadingButton && d->m_trailingButton) {
        updateContentMargins();
    }
    return handled;
}

QSize IconLineEdit::effectiveIconSize(const QSize& requested) const {
    const QMargins extra = rendererInsets();
    const int available = qMax(0, height() - extra.top() - extra.bottom() - iconButtonPadding - iconButtonVerticalClearance);
    if (available == 0)
        return QSize(0, 0);
    if (requested.width() <= available && requested.height() <= available)
        return requested;
    const QSize scaled = requested.scaled(available, available, Qt::KeepAspectRatio);
    return QSize(qMax(1, scaled.width()), qMax(1, scaled.height()));
}

void IconLineEdit::updateIconGeometry() {
    const QMargins extra = rendererInsets();
    const int innerHeight = qMax(0, height() - extra.top() - extra.bottom());
    const QSize sizes[] = {effectiveIconSize(d->m_leadingIconSize), effectiveIconSize(d->m_trailingIconSize)};
    HoverIconButton* buttons[] = {d->m_leadingButton, d->m_trailingButton};
    for (int i = 0; i < 2; ++i) {
        const QSize iconSize = sizes[i];
        const int desiredSide = qMax(iconSize.width(), iconSize.height()) + iconButtonPadding;
        const int buttonWidth = qMin(desiredSide, iconSize.width() + 2 * contentPadding());
        const int buttonHeight = qMin(desiredSide, qMax(0, innerHeight - iconButtonVerticalClearance));
        const int inset = (buttonWidth - iconSize.width()) / 2;
        const bool onLeft = (i == 0) == (layoutDirection() == Qt::LeftToRight);
        const int x = onLeft
            ? contentPadding() + extra.left() - inset
            : width() - contentPadding() - extra.right() - iconSize.width() - inset;
        const int y = extra.top() + (innerHeight - buttonHeight) / 2;
        buttons[i]->setIconSize(iconSize);
        buttons[i]->setGeometry(x, y, buttonWidth, buttonHeight);
    }
}

void IconLineEdit::updateContentMargins() {
    if (d->m_leadingButton && d->m_trailingButton)
        updateIconGeometry();
    const QMargins extra = rendererInsets();
    const QSize leadingSize = effectiveIconSize(d->m_leadingIconSize);
    const QSize trailingSize = effectiveIconSize(d->m_trailingIconSize);
    const int leadingMargin = contentPadding() + (d->m_leadingButton && !d->m_leadingButton->isHidden() ? leadingSize.width() + d->m_iconSpacing : 0);
    const int trailingMargin = contentPadding() + (d->m_trailingButton && !d->m_trailingButton->isHidden() ? trailingSize.width() + d->m_iconSpacing : 0);
    if (layoutDirection() == Qt::RightToLeft) {
        setTextMargins(trailingMargin + extra.left(), extra.top(), leadingMargin + extra.right(), extra.bottom());
    } else {
        setTextMargins(leadingMargin + extra.left(), extra.top(), trailingMargin + extra.right(), extra.bottom());
    }
}

} // namespace animatedwidgets

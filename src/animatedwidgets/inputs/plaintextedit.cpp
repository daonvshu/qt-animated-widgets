#include "animatedwidgets/inputs/plaintextedit.h"

#include "animatedwidgets/utils/inputcontextmenu.h"

#include <QTextDocument>

namespace animatedwidgets {

PlainTextEdit::PlainTextEdit(QWidget* parent)
    : QPlainTextEdit(parent)
    , m_appearance(this, [this](int margin) {
        setViewportMargins(margin, margin, margin, margin);
        document()->setDocumentMargin(0);
    })
{
    setFocusPolicy(Qt::ClickFocus);
    m_appearance.initialize();
    InputContextMenu::install(this);
}

bool PlainTextEdit::hasError() const {
    return m_appearance.hasError();
}

void PlainTextEdit::setHasError(bool error) {
    if (m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor PlainTextEdit::borderNormal() const {
    return m_appearance.borderNormal();
}

void PlainTextEdit::setBorderNormal(const QColor& color) {
    m_appearance.setBorderNormal(color);
}

QColor PlainTextEdit::borderHover() const {
    return m_appearance.borderHover();
}

void PlainTextEdit::setBorderHover(const QColor& color) {
    m_appearance.setBorderHover(color);
}

QColor PlainTextEdit::borderFocus() const {
    return m_appearance.borderFocus();
}

void PlainTextEdit::setBorderFocus(const QColor& color) {
    m_appearance.setBorderFocus(color);
}

QColor PlainTextEdit::borderError() const {
    return m_appearance.borderError();
}

void PlainTextEdit::setBorderError(const QColor& color) {
    m_appearance.setBorderError(color);
}

QColor PlainTextEdit::borderDisabled() const {
    return m_appearance.borderDisabled();
}

void PlainTextEdit::setBorderDisabled(const QColor& color) {
    m_appearance.setBorderDisabled(color);
}

QColor PlainTextEdit::backgroundNormal() const {
    return m_appearance.backgroundNormal();
}

void PlainTextEdit::setBackgroundNormal(const QColor& color) {
    m_appearance.setBackgroundNormal(color);
}

QColor PlainTextEdit::backgroundHover() const {
    return m_appearance.backgroundHover();
}

void PlainTextEdit::setBackgroundHover(const QColor& color) {
    m_appearance.setBackgroundHover(color);
}

QColor PlainTextEdit::backgroundFocus() const {
    return m_appearance.backgroundFocus();
}

void PlainTextEdit::setBackgroundFocus(const QColor& color) {
    m_appearance.setBackgroundFocus(color);
}

QColor PlainTextEdit::backgroundError() const {
    return m_appearance.backgroundError();
}

void PlainTextEdit::setBackgroundError(const QColor& color) {
    m_appearance.setBackgroundError(color);
}

QColor PlainTextEdit::backgroundDisabled() const {
    return m_appearance.backgroundDisabled();
}

void PlainTextEdit::setBackgroundDisabled(const QColor& color) {
    m_appearance.setBackgroundDisabled(color);
}

QColor PlainTextEdit::textColor() const {
    return m_appearance.textColor();
}

void PlainTextEdit::setTextColor(const QColor& color) {
    m_appearance.setTextColor(color);
}

QColor PlainTextEdit::disabledTextColor() const {
    return m_appearance.disabledTextColor();
}

void PlainTextEdit::setDisabledTextColor(const QColor& color) {
    m_appearance.setDisabledTextColor(color);
}

int PlainTextEdit::borderWidth() const {
    return m_appearance.borderWidth();
}

void PlainTextEdit::setBorderWidth(int width) {
    m_appearance.setBorderWidth(width);
}

bool PlainTextEdit::isBorderVisible() const {
    return m_appearance.isBorderVisible();
}

void PlainTextEdit::setBorderVisible(bool visible) {
    m_appearance.setBorderVisible(visible);
}

int PlainTextEdit::cornerRadius() const {
    return m_appearance.cornerRadius();
}

void PlainTextEdit::setCornerRadius(int radius) {
    m_appearance.setCornerRadius(radius);
}

int PlainTextEdit::contentPadding() const {
    return m_appearance.contentPadding();
}

void PlainTextEdit::setContentPadding(int padding) {
    m_appearance.setContentPadding(padding);
}

int PlainTextEdit::animationDuration() const {
    return m_appearance.animationDuration();
}

void PlainTextEdit::setAnimationDuration(int duration) {
    m_appearance.setAnimationDuration(duration);
}

const ScrollBarStyle& PlainTextEdit::scrollBarStyle() const {
    return m_appearance.scrollBarStyle();
}

void PlainTextEdit::setScrollBarStyle(const ScrollBarStyle& style) {
    m_appearance.setScrollBarStyle(style);
}

QColor PlainTextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormal;
}

void PlainTextEdit::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleNormal = value;
    setScrollBarStyle(style);
}

QColor PlainTextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHover;
}

void PlainTextEdit::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleHover = value;
    setScrollBarStyle(style);
}

QColor PlainTextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressed;
}

void PlainTextEdit::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.handlePressed = value;
    setScrollBarStyle(style);
}

QColor PlainTextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabled;
}

void PlainTextEdit::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleDisabled = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void PlainTextEdit::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void PlainTextEdit::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void PlainTextEdit::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void PlainTextEdit::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void PlainTextEdit::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void PlainTextEdit::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool PlainTextEdit::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void PlainTextEdit::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void PlainTextEdit::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int PlainTextEdit::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void PlainTextEdit::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double PlainTextEdit::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void PlainTextEdit::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

QSize PlainTextEdit::sizeHint() const {
    QSize hint = QPlainTextEdit::sizeHint();
    hint.setHeight(qMax(hint.height(), 108));
    return hint;
}

bool PlainTextEdit::event(QEvent* event) {
    if (m_appearance.handleFramePaint(event))
        return true;

    const bool handled = QPlainTextEdit::event(event);
    m_appearance.handleEvent(event);
    return handled;
}

void PlainTextEdit::paintEvent(QPaintEvent* event) {
    m_appearance.paintViewportBackground(event);
    QPlainTextEdit::paintEvent(event);
}

} // namespace animatedwidgets

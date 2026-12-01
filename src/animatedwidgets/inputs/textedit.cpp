#include "animatedwidgets/inputs/textedit.h"

#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QTextDocument>

namespace animatedwidgets {

TextEdit::TextEdit(QWidget* parent)
    : QTextEdit(parent)
    , m_appearance(this, [this](int margin) {
        setViewportMargins(margin, margin, margin, margin);
    })
{
    setFocusPolicy(Qt::ClickFocus);
    document()->setDocumentMargin(0);
    m_appearance.initialize();
    InputContextMenu::install(this);
    SmoothScrolling::install(this);
}

bool TextEdit::hasError() const {
    return m_appearance.hasError();
}

void TextEdit::setHasError(bool error) {
    if (m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor TextEdit::borderNormal() const {
    return m_appearance.borderNormal();
}

void TextEdit::setBorderNormal(const QColor& color) {
    m_appearance.setBorderNormal(color);
}

QColor TextEdit::borderHover() const {
    return m_appearance.borderHover();
}

void TextEdit::setBorderHover(const QColor& color) {
    m_appearance.setBorderHover(color);
}

QColor TextEdit::borderFocus() const {
    return m_appearance.borderFocus();
}

void TextEdit::setBorderFocus(const QColor& color) {
    m_appearance.setBorderFocus(color);
}

QColor TextEdit::borderError() const {
    return m_appearance.borderError();
}

void TextEdit::setBorderError(const QColor& color) {
    m_appearance.setBorderError(color);
}

QColor TextEdit::borderDisabled() const {
    return m_appearance.borderDisabled();
}

void TextEdit::setBorderDisabled(const QColor& color) {
    m_appearance.setBorderDisabled(color);
}

QColor TextEdit::backgroundNormal() const {
    return m_appearance.backgroundNormal();
}

void TextEdit::setBackgroundNormal(const QColor& color) {
    m_appearance.setBackgroundNormal(color);
}

QColor TextEdit::backgroundHover() const {
    return m_appearance.backgroundHover();
}

void TextEdit::setBackgroundHover(const QColor& color) {
    m_appearance.setBackgroundHover(color);
}

QColor TextEdit::backgroundFocus() const {
    return m_appearance.backgroundFocus();
}

void TextEdit::setBackgroundFocus(const QColor& color) {
    m_appearance.setBackgroundFocus(color);
}

QColor TextEdit::backgroundError() const {
    return m_appearance.backgroundError();
}

void TextEdit::setBackgroundError(const QColor& color) {
    m_appearance.setBackgroundError(color);
}

QColor TextEdit::backgroundDisabled() const {
    return m_appearance.backgroundDisabled();
}

void TextEdit::setBackgroundDisabled(const QColor& color) {
    m_appearance.setBackgroundDisabled(color);
}

QColor TextEdit::defaultTextColor() const {
    return m_appearance.textColor();
}

void TextEdit::setDefaultTextColor(const QColor& color) {
    m_appearance.setTextColor(color);
}

QColor TextEdit::disabledTextColor() const {
    return m_appearance.disabledTextColor();
}

void TextEdit::setDisabledTextColor(const QColor& color) {
    m_appearance.setDisabledTextColor(color);
}

int TextEdit::borderWidth() const {
    return m_appearance.borderWidth();
}

void TextEdit::setBorderWidth(int width) {
    m_appearance.setBorderWidth(width);
}

bool TextEdit::isBorderVisible() const {
    return m_appearance.isBorderVisible();
}

void TextEdit::setBorderVisible(bool visible) {
    m_appearance.setBorderVisible(visible);
}

int TextEdit::cornerRadius() const {
    return m_appearance.cornerRadius();
}

void TextEdit::setCornerRadius(int radius) {
    m_appearance.setCornerRadius(radius);
}

int TextEdit::contentPadding() const {
    return m_appearance.contentPadding();
}

void TextEdit::setContentPadding(int padding) {
    m_appearance.setContentPadding(padding);
}

int TextEdit::animationDuration() const {
    return m_appearance.animationDuration();
}

void TextEdit::setAnimationDuration(int duration) {
    m_appearance.setAnimationDuration(duration);
}

const ScrollBarStyle& TextEdit::scrollBarStyle() const {
    return m_appearance.scrollBarStyle();
}

void TextEdit::setScrollBarStyle(const ScrollBarStyle& style) {
    m_appearance.setScrollBarStyle(style);
}

QColor TextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormal;
}

void TextEdit::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleNormal = value;
    setScrollBarStyle(style);
}

QColor TextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHover;
}

void TextEdit::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleHover = value;
    setScrollBarStyle(style);
}

QColor TextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressed;
}

void TextEdit::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.handlePressed = value;
    setScrollBarStyle(style);
}

QColor TextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabled;
}

void TextEdit::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleDisabled = value;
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

QSize TextEdit::sizeHint() const {
    QSize hint = QTextEdit::sizeHint();
    hint.setHeight(qMax(hint.height(), 108));
    return hint;
}

bool TextEdit::event(QEvent* event) {
    if (m_appearance.handleFramePaint(event))
        return true;

    const bool handled = QTextEdit::event(event);
    m_appearance.handleEvent(event);
    return handled;
}

void TextEdit::paintEvent(QPaintEvent* event) {
    m_appearance.paintViewportBackground(event);
    QTextEdit::paintEvent(event);
}

} // namespace animatedwidgets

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

QSize PlainTextEdit::sizeHint() const {
    QSize hint = QPlainTextEdit::sizeHint();
    hint.setHeight(qMax(hint.height(), 108));
    return hint;
}

bool PlainTextEdit::event(QEvent* event) {
    const bool handled = QPlainTextEdit::event(event);
    m_appearance.handleEvent(event);
    return handled;
}

void PlainTextEdit::paintEvent(QPaintEvent* event) {
    m_appearance.paintViewportBackground(event);
    QPlainTextEdit::paintEvent(event);
}

} // namespace animatedwidgets

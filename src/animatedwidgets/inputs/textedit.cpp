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

QSize TextEdit::sizeHint() const {
    QSize hint = QTextEdit::sizeHint();
    hint.setHeight(qMax(hint.height(), 108));
    return hint;
}

bool TextEdit::event(QEvent* event) {
    const bool handled = QTextEdit::event(event);
    m_appearance.handleEvent(event);
    return handled;
}

void TextEdit::paintEvent(QPaintEvent* event) {
    m_appearance.paintViewportBackground(event);
    QTextEdit::paintEvent(event);
}

} // namespace animatedwidgets

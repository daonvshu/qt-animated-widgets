#include "animatedwidgets/inputs/textbrowser.h"

#include "animatedwidgets/utils/smoothscrolling.h"

#include <QTextDocument>

namespace animatedwidgets {

TextBrowser::TextBrowser(QWidget* parent)
    : QTextBrowser(parent)
    , m_appearance(this, [this](int margin) {
        setViewportMargins(margin, margin, margin, margin);
    })
{
    document()->setDocumentMargin(0);
    m_appearance.initialize();
    SmoothScrolling::install(this);
}

bool TextBrowser::hasError() const {
    return m_appearance.hasError();
}

void TextBrowser::setHasError(bool error) {
    if (m_appearance.setHasError(error))
        emit hasErrorChanged(error);
}

QColor TextBrowser::borderNormal() const {
    return m_appearance.borderNormal();
}

void TextBrowser::setBorderNormal(const QColor& color) {
    m_appearance.setBorderNormal(color);
}

QColor TextBrowser::borderHover() const {
    return m_appearance.borderHover();
}

void TextBrowser::setBorderHover(const QColor& color) {
    m_appearance.setBorderHover(color);
}

QColor TextBrowser::borderFocus() const {
    return m_appearance.borderFocus();
}

void TextBrowser::setBorderFocus(const QColor& color) {
    m_appearance.setBorderFocus(color);
}

QColor TextBrowser::borderError() const {
    return m_appearance.borderError();
}

void TextBrowser::setBorderError(const QColor& color) {
    m_appearance.setBorderError(color);
}

QColor TextBrowser::borderDisabled() const {
    return m_appearance.borderDisabled();
}

void TextBrowser::setBorderDisabled(const QColor& color) {
    m_appearance.setBorderDisabled(color);
}

QColor TextBrowser::backgroundNormal() const {
    return m_appearance.backgroundNormal();
}

void TextBrowser::setBackgroundNormal(const QColor& color) {
    m_appearance.setBackgroundNormal(color);
}

QColor TextBrowser::backgroundHover() const {
    return m_appearance.backgroundHover();
}

void TextBrowser::setBackgroundHover(const QColor& color) {
    m_appearance.setBackgroundHover(color);
}

QColor TextBrowser::backgroundFocus() const {
    return m_appearance.backgroundFocus();
}

void TextBrowser::setBackgroundFocus(const QColor& color) {
    m_appearance.setBackgroundFocus(color);
}

QColor TextBrowser::backgroundError() const {
    return m_appearance.backgroundError();
}

void TextBrowser::setBackgroundError(const QColor& color) {
    m_appearance.setBackgroundError(color);
}

QColor TextBrowser::backgroundDisabled() const {
    return m_appearance.backgroundDisabled();
}

void TextBrowser::setBackgroundDisabled(const QColor& color) {
    m_appearance.setBackgroundDisabled(color);
}

QColor TextBrowser::defaultTextColor() const {
    return m_appearance.textColor();
}

void TextBrowser::setDefaultTextColor(const QColor& color) {
    m_appearance.setTextColor(color);
}

QColor TextBrowser::disabledTextColor() const {
    return m_appearance.disabledTextColor();
}

void TextBrowser::setDisabledTextColor(const QColor& color) {
    m_appearance.setDisabledTextColor(color);
}

int TextBrowser::borderWidth() const {
    return m_appearance.borderWidth();
}

void TextBrowser::setBorderWidth(int width) {
    m_appearance.setBorderWidth(width);
}

bool TextBrowser::isBorderVisible() const {
    return m_appearance.isBorderVisible();
}

void TextBrowser::setBorderVisible(bool visible) {
    m_appearance.setBorderVisible(visible);
}

int TextBrowser::cornerRadius() const {
    return m_appearance.cornerRadius();
}

void TextBrowser::setCornerRadius(int radius) {
    m_appearance.setCornerRadius(radius);
}

int TextBrowser::contentPadding() const {
    return m_appearance.contentPadding();
}

void TextBrowser::setContentPadding(int padding) {
    m_appearance.setContentPadding(padding);
}

int TextBrowser::animationDuration() const {
    return m_appearance.animationDuration();
}

void TextBrowser::setAnimationDuration(int duration) {
    m_appearance.setAnimationDuration(duration);
}

QSize TextBrowser::sizeHint() const {
    QSize hint = QTextBrowser::sizeHint();
    hint.setHeight(qMax(hint.height(), 108));
    return hint;
}

bool TextBrowser::event(QEvent* event) {
    const bool handled = QTextBrowser::event(event);
    m_appearance.handleEvent(event);
    return handled;
}

void TextBrowser::paintEvent(QPaintEvent* event) {
    m_appearance.paintViewportBackground(event);
    QTextBrowser::paintEvent(event);
}

} // namespace animatedwidgets

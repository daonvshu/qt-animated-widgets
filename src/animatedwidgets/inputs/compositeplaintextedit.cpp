#include "animatedwidgets/inputs/compositeplaintextedit.h"

#include "animatedwidgets/inputs/plaintextedit.h"

namespace animatedwidgets {

struct CompositePlainTextEdit::Private {
    PlainTextEdit* m_editor = nullptr;
};

CompositePlainTextEdit::CompositePlainTextEdit(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    d->m_editor = new PlainTextEdit(this);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setAnimationDuration(0);
    setEditorWidget(d->m_editor);
    setContentPadding(d->m_editor->contentPadding());

    connect(d->m_editor, &QPlainTextEdit::textChanged, this, &CompositePlainTextEdit::textChanged);
    connect(d->m_editor, &PlainTextEdit::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &PlainTextEdit::setHasError);
}

CompositePlainTextEdit::~CompositePlainTextEdit() = default;

PlainTextEdit* CompositePlainTextEdit::editor() const {
    return d->m_editor;
}

QWidget* CompositePlainTextEdit::footerWidget() const {
    return bottomWidget();
}

void CompositePlainTextEdit::setFooterWidget(QWidget* widget) {
    setBottomWidget(widget);
}

QString CompositePlainTextEdit::plainText() const {
    return d->m_editor->toPlainText();
}

void CompositePlainTextEdit::setPlainText(const QString& text) {
    d->m_editor->setPlainText(text);
}

QString CompositePlainTextEdit::placeholderText() const {
    return d->m_editor->placeholderText();
}

void CompositePlainTextEdit::setPlaceholderText(const QString& text) {
    d->m_editor->setPlaceholderText(text);
}

bool CompositePlainTextEdit::isReadOnly() const {
    return d->m_editor->isReadOnly();
}

void CompositePlainTextEdit::setReadOnly(bool readOnly) {
    d->m_editor->setReadOnly(readOnly);
}

QColor CompositePlainTextEdit::textColor() const {
    return d->m_editor->textColor();
}

void CompositePlainTextEdit::setTextColor(const QColor& color) {
    d->m_editor->setTextColor(color);
}

QColor CompositePlainTextEdit::disabledTextColor() const {
    return d->m_editor->disabledTextColor();
}

void CompositePlainTextEdit::setDisabledTextColor(const QColor& color) {
    d->m_editor->setDisabledTextColor(color);
}

int CompositePlainTextEdit::contentPadding() const {
    return d->m_editor->contentPadding();
}

void CompositePlainTextEdit::setContentPadding(int padding) {
    d->m_editor->setContentPadding(padding);
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, qMax(4, inset / 2), inset, 0), QMargins(inset, 0, inset, qMax(4, inset / 2)));
    updateGeometry();
}

const ScrollBarStyle& CompositePlainTextEdit::scrollBarStyle() const {
    return d->m_editor->scrollBarStyle();
}

void CompositePlainTextEdit::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_editor->setScrollBarStyle(style);
}

QColor CompositePlainTextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormal;
}

void CompositePlainTextEdit::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleNormal = value;
    setScrollBarStyle(style);
}

QColor CompositePlainTextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHover;
}

void CompositePlainTextEdit::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleHover = value;
    setScrollBarStyle(style);
}

QColor CompositePlainTextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressed;
}

void CompositePlainTextEdit::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.handlePressed = value;
    setScrollBarStyle(style);
}

QColor CompositePlainTextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabled;
}

void CompositePlainTextEdit::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.handleDisabled = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void CompositePlainTextEdit::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void CompositePlainTextEdit::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void CompositePlainTextEdit::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void CompositePlainTextEdit::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void CompositePlainTextEdit::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void CompositePlainTextEdit::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool CompositePlainTextEdit::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void CompositePlainTextEdit::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void CompositePlainTextEdit::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void CompositePlainTextEdit::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double CompositePlainTextEdit::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void CompositePlainTextEdit::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

} // namespace animatedwidgets

#include "animatedwidgets/inputs/compositelineedit.h"

#include "animatedwidgets/inputs/iconlineedit.h"

namespace animatedwidgets {

struct CompositeLineEdit::Private {
    IconLineEdit* m_editor = nullptr;
};

CompositeLineEdit::CompositeLineEdit(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);
    d->m_editor = new IconLineEdit(this);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setAnimationDuration(0);
    setEditorWidget(d->m_editor);
    setContentPadding(d->m_editor->contentPadding());

    connect(d->m_editor, &QLineEdit::textChanged, this, &CompositeLineEdit::textChanged);
    connect(d->m_editor, &LineEdit::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &LineEdit::setHasError);
}

CompositeLineEdit::~CompositeLineEdit() = default;

IconLineEdit* CompositeLineEdit::editor() const {
    return d->m_editor;
}

QString CompositeLineEdit::text() const {
    return d->m_editor->text();
}

void CompositeLineEdit::setText(const QString& text) {
    d->m_editor->setText(text);
}

QString CompositeLineEdit::placeholderText() const {
    return d->m_editor->placeholderText();
}

void CompositeLineEdit::setPlaceholderText(const QString& text) {
    d->m_editor->setPlaceholderText(text);
}

bool CompositeLineEdit::isReadOnly() const {
    return d->m_editor->isReadOnly();
}

void CompositeLineEdit::setReadOnly(bool readOnly) {
    d->m_editor->setReadOnly(readOnly);
}

QColor CompositeLineEdit::background() const {
    return backgroundNormal();
}

void CompositeLineEdit::setBackground(const QColor& color) {
    setBackgroundNormal(color);
}

int CompositeLineEdit::contentPadding() const {
    return d->m_editor->contentPadding();
}

void CompositeLineEdit::setContentPadding(int padding) {
    d->m_editor->setContentPadding(padding);
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

bool CompositeLineEdit::iconHint() const {
    return d->m_editor->iconHint();
}

void CompositeLineEdit::setIconHint(bool enabled) {
    d->m_editor->setIconHint(enabled);
}

bool CompositeLineEdit::leadingIconHint() const {
    return d->m_editor->leadingIconHint();
}

void CompositeLineEdit::setLeadingIconHint(bool enabled) {
    d->m_editor->setLeadingIconHint(enabled);
}

bool CompositeLineEdit::trailingIconHint() const {
    return d->m_editor->trailingIconHint();
}

void CompositeLineEdit::setTrailingIconHint(bool enabled) {
    d->m_editor->setTrailingIconHint(enabled);
}

} // namespace animatedwidgets

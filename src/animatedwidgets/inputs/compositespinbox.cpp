#include "animatedwidgets/inputs/compositespinbox.h"

#include "animatedwidgets/inputs/spinbox.h"

namespace animatedwidgets {

struct CompositeSpinBox::Private {
    SpinBox* m_editor = nullptr;
};

CompositeSpinBox::CompositeSpinBox(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    d->m_editor = new SpinBox(this);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setAnimationDuration(0);
    setEditorWidget(d->m_editor);
    setContentPadding(d->m_editor->contentPadding());

    connect(d->m_editor, QOverload<int>::of(&QSpinBox::valueChanged), this, &CompositeSpinBox::valueChanged);
    connect(d->m_editor, &SpinBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &SpinBox::setHasError);
}

CompositeSpinBox::~CompositeSpinBox() = default;

SpinBox* CompositeSpinBox::editor() const {
    return d->m_editor;
}

int CompositeSpinBox::value() const {
    return d->m_editor->value();
}

void CompositeSpinBox::setValue(int value) {
    d->m_editor->setValue(value);
}

int CompositeSpinBox::minimum() const {
    return d->m_editor->minimum();
}

void CompositeSpinBox::setMinimum(int minimum) {
    d->m_editor->setMinimum(minimum);
}

int CompositeSpinBox::maximum() const {
    return d->m_editor->maximum();
}

void CompositeSpinBox::setMaximum(int maximum) {
    d->m_editor->setMaximum(maximum);
}

int CompositeSpinBox::singleStep() const {
    return d->m_editor->singleStep();
}

void CompositeSpinBox::setSingleStep(int step) {
    d->m_editor->setSingleStep(step);
}

QString CompositeSpinBox::prefix() const {
    return d->m_editor->prefix();
}

void CompositeSpinBox::setPrefix(const QString& prefix) {
    d->m_editor->setPrefix(prefix);
}

QString CompositeSpinBox::suffix() const {
    return d->m_editor->suffix();
}

void CompositeSpinBox::setSuffix(const QString& suffix) {
    d->m_editor->setSuffix(suffix);
}

bool CompositeSpinBox::isReadOnly() const {
    return d->m_editor->isReadOnly();
}

void CompositeSpinBox::setReadOnly(bool readOnly) {
    d->m_editor->setReadOnly(readOnly);
}

bool CompositeSpinBox::stepButtonsVisible() const {
    return d->m_editor->stepButtonsVisible();
}

void CompositeSpinBox::setStepButtonsVisible(bool visible) {
    d->m_editor->setStepButtonsVisible(visible);
    updateGeometry();
}

bool CompositeSpinBox::iconHint() const {
    return d->m_editor->iconHint();
}

void CompositeSpinBox::setIconHint(bool enabled) {
    d->m_editor->setIconHint(enabled);
}

int CompositeSpinBox::contentPadding() const {
    return d->m_editor->contentPadding();
}

void CompositeSpinBox::setContentPadding(int padding) {
    d->m_editor->setContentPadding(padding);
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

} // namespace animatedwidgets

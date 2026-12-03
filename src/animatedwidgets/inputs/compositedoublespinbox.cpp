#include "animatedwidgets/inputs/compositedoublespinbox.h"

#include "animatedwidgets/inputs/doublespinbox.h"

namespace animatedwidgets {

struct CompositeDoubleSpinBox::Private {
    DoubleSpinBox* m_editor = nullptr;
};

CompositeDoubleSpinBox::CompositeDoubleSpinBox(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    d->m_editor = new DoubleSpinBox(this);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setAnimationDuration(0);
    setEditorWidget(d->m_editor);
    setContentPadding(d->m_editor->contentPadding());

    connect(d->m_editor, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CompositeDoubleSpinBox::valueChanged);
    connect(d->m_editor, &DoubleSpinBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &DoubleSpinBox::setHasError);
}

CompositeDoubleSpinBox::~CompositeDoubleSpinBox() = default;

DoubleSpinBox* CompositeDoubleSpinBox::editor() const {
    return d->m_editor;
}

double CompositeDoubleSpinBox::value() const {
    return d->m_editor->value();
}

void CompositeDoubleSpinBox::setValue(double value) {
    d->m_editor->setValue(value);
}

double CompositeDoubleSpinBox::minimum() const {
    return d->m_editor->minimum();
}

void CompositeDoubleSpinBox::setMinimum(double minimum) {
    d->m_editor->setMinimum(minimum);
}

double CompositeDoubleSpinBox::maximum() const {
    return d->m_editor->maximum();
}

void CompositeDoubleSpinBox::setMaximum(double maximum) {
    d->m_editor->setMaximum(maximum);
}

double CompositeDoubleSpinBox::singleStep() const {
    return d->m_editor->singleStep();
}

void CompositeDoubleSpinBox::setSingleStep(double step) {
    d->m_editor->setSingleStep(step);
}

int CompositeDoubleSpinBox::decimals() const {
    return d->m_editor->decimals();
}

void CompositeDoubleSpinBox::setDecimals(int decimals) {
    d->m_editor->setDecimals(decimals);
}

QString CompositeDoubleSpinBox::prefix() const {
    return d->m_editor->prefix();
}

void CompositeDoubleSpinBox::setPrefix(const QString& prefix) {
    d->m_editor->setPrefix(prefix);
}

QString CompositeDoubleSpinBox::suffix() const {
    return d->m_editor->suffix();
}

void CompositeDoubleSpinBox::setSuffix(const QString& suffix) {
    d->m_editor->setSuffix(suffix);
}

bool CompositeDoubleSpinBox::isReadOnly() const {
    return d->m_editor->isReadOnly();
}

void CompositeDoubleSpinBox::setReadOnly(bool readOnly) {
    d->m_editor->setReadOnly(readOnly);
}

bool CompositeDoubleSpinBox::stepButtonsVisible() const {
    return d->m_editor->stepButtonsVisible();
}

void CompositeDoubleSpinBox::setStepButtonsVisible(bool visible) {
    d->m_editor->setStepButtonsVisible(visible);
    updateGeometry();
}

bool CompositeDoubleSpinBox::iconHint() const {
    return d->m_editor->iconHint();
}

void CompositeDoubleSpinBox::setIconHint(bool enabled) {
    d->m_editor->setIconHint(enabled);
}

int CompositeDoubleSpinBox::contentPadding() const {
    return d->m_editor->contentPadding();
}

void CompositeDoubleSpinBox::setContentPadding(int padding) {
    d->m_editor->setContentPadding(padding);
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

} // namespace animatedwidgets

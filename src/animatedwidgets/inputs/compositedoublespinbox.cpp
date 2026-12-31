#include "animatedwidgets/inputs/compositedoublespinbox.h"

#include "animatedwidgets/inputs/doublespinbox.h"

#include <QPointer>

namespace animatedwidgets {

struct CompositeDoubleSpinBox::Private {
    QPointer<DoubleSpinBox> m_editor;
};

CompositeDoubleSpinBox::CompositeDoubleSpinBox(QWidget* parent)
    : CompositeInputBase(InitMode::DeferredBinding, parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    auto* editor = new DoubleSpinBox(this);
    d->m_editor = editor;
    editor->setBorderVisible(false);

    const QPointer<DoubleSpinBox> editorGuard(editor);
    const QPointer<CompositeDoubleSpinBox> selfGuard(this);
    ManagedEditorHooks hooks;
    hooks.readOnlyProvider = [editorGuard] { return editorGuard && editorGuard->isReadOnly(); };
    hooks.contextSync = [editorGuard](ThemeContext* context) {
        if (editorGuard)
            editorGuard->setThemeContext(context);
    };
    hooks.paddingSync = [selfGuard, editorGuard] {
        if (!selfGuard || !editorGuard)
            return;
        const int inset = editorGuard->contentPadding();
        selfGuard->setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    };

    configureManagedEditor(editor, std::move(hooks));
    const int inset = editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    initializeThemeBinding(QStringList{QStringLiteral("CompositeDoubleSpinBox"), QStringLiteral("CompositeInput")});

    connect(editor, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CompositeDoubleSpinBox::valueChanged);
    connect(editor, &DoubleSpinBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(editor, &DoubleSpinBox::contentPaddingChanged, this, [this](int padding) {
        setSlotMargins(QMargins(padding, 0, padding, 0), QMargins(padding, 0, padding, 0));
    });
    connect(this, &CompositeInputBase::hasErrorChanged, editor, &DoubleSpinBox::setHasError);
}

CompositeDoubleSpinBox::~CompositeDoubleSpinBox() = default;

DoubleSpinBox* CompositeDoubleSpinBox::editor() const {
    return d->m_editor.data();
}

double CompositeDoubleSpinBox::value() const {
    return d->m_editor ? d->m_editor->value() : 0.0;
}

void CompositeDoubleSpinBox::setValue(double value) {
    if (d->m_editor)
        d->m_editor->setValue(value);
}

double CompositeDoubleSpinBox::minimum() const {
    return d->m_editor ? d->m_editor->minimum() : 0.0;
}

void CompositeDoubleSpinBox::setMinimum(double minimum) {
    if (d->m_editor)
        d->m_editor->setMinimum(minimum);
}

double CompositeDoubleSpinBox::maximum() const {
    return d->m_editor ? d->m_editor->maximum() : 0.0;
}

void CompositeDoubleSpinBox::setMaximum(double maximum) {
    if (d->m_editor)
        d->m_editor->setMaximum(maximum);
}

double CompositeDoubleSpinBox::singleStep() const {
    return d->m_editor ? d->m_editor->singleStep() : 0.0;
}

void CompositeDoubleSpinBox::setSingleStep(double step) {
    if (d->m_editor)
        d->m_editor->setSingleStep(step);
}

int CompositeDoubleSpinBox::decimals() const {
    return d->m_editor ? d->m_editor->decimals() : 0;
}

void CompositeDoubleSpinBox::setDecimals(int decimals) {
    if (d->m_editor)
        d->m_editor->setDecimals(decimals);
}

QString CompositeDoubleSpinBox::prefix() const {
    return d->m_editor ? d->m_editor->prefix() : QString();
}

void CompositeDoubleSpinBox::setPrefix(const QString& prefix) {
    if (d->m_editor)
        d->m_editor->setPrefix(prefix);
}

QString CompositeDoubleSpinBox::suffix() const {
    return d->m_editor ? d->m_editor->suffix() : QString();
}

void CompositeDoubleSpinBox::setSuffix(const QString& suffix) {
    if (d->m_editor)
        d->m_editor->setSuffix(suffix);
}

bool CompositeDoubleSpinBox::isReadOnly() const {
    return d->m_editor ? d->m_editor->isReadOnly() : false;
}

void CompositeDoubleSpinBox::setReadOnly(bool readOnly) {
    if (d->m_editor)
        d->m_editor->setReadOnly(readOnly);
}

bool CompositeDoubleSpinBox::stepButtonsVisible() const {
    return d->m_editor ? d->m_editor->stepButtonsVisible() : false;
}

void CompositeDoubleSpinBox::setStepButtonsVisible(bool visible) {
    if (!d->m_editor)
        return;
    QPointer<CompositeDoubleSpinBox> selfGuard(this);
    d->m_editor->setStepButtonsVisible(visible);
    if (selfGuard)
        updateGeometry();
}

bool CompositeDoubleSpinBox::iconHint() const {
    return d->m_editor ? d->m_editor->iconHint() : false;
}

void CompositeDoubleSpinBox::setIconHint(bool enabled) {
    if (d->m_editor)
        d->m_editor->setIconHint(enabled);
}

int CompositeDoubleSpinBox::contentPadding() const {
    return d->m_editor ? d->m_editor->contentPadding() : 0;
}

void CompositeDoubleSpinBox::setContentPadding(int padding) {
    if (!d->m_editor)
        return;
    QPointer<CompositeDoubleSpinBox> selfGuard(this);
    d->m_editor->setContentPadding(padding);
    if (!selfGuard || !d->m_editor)
        return;
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

} // namespace animatedwidgets

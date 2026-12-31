#include "animatedwidgets/inputs/compositespinbox.h"

#include "animatedwidgets/inputs/spinbox.h"

#include <QPointer>

namespace animatedwidgets {

struct CompositeSpinBox::Private {
    QPointer<SpinBox> m_editor;
};

CompositeSpinBox::CompositeSpinBox(QWidget* parent)
    : CompositeInputBase(InitMode::DeferredBinding, parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    auto* editor = new SpinBox(this);
    d->m_editor = editor;
    editor->setBorderVisible(false);

    const QPointer<SpinBox> editorGuard(editor);
    const QPointer<CompositeSpinBox> selfGuard(this);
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
    initializeThemeBinding(QStringList{QStringLiteral("CompositeSpinBox"), QStringLiteral("CompositeInput")});

    connect(editor, QOverload<int>::of(&QSpinBox::valueChanged), this, &CompositeSpinBox::valueChanged);
    connect(editor, &SpinBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(editor, &SpinBox::contentPaddingChanged, this, [this](int padding) {
        setSlotMargins(QMargins(padding, 0, padding, 0), QMargins(padding, 0, padding, 0));
    });
    connect(this, &CompositeInputBase::hasErrorChanged, editor, &SpinBox::setHasError);
}

CompositeSpinBox::~CompositeSpinBox() = default;

SpinBox* CompositeSpinBox::editor() const {
    return d->m_editor.data();
}

int CompositeSpinBox::value() const {
    return d->m_editor ? d->m_editor->value() : 0;
}

void CompositeSpinBox::setValue(int value) {
    if (d->m_editor)
        d->m_editor->setValue(value);
}

int CompositeSpinBox::minimum() const {
    return d->m_editor ? d->m_editor->minimum() : 0;
}

void CompositeSpinBox::setMinimum(int minimum) {
    if (d->m_editor)
        d->m_editor->setMinimum(minimum);
}

int CompositeSpinBox::maximum() const {
    return d->m_editor ? d->m_editor->maximum() : 0;
}

void CompositeSpinBox::setMaximum(int maximum) {
    if (d->m_editor)
        d->m_editor->setMaximum(maximum);
}

int CompositeSpinBox::singleStep() const {
    return d->m_editor ? d->m_editor->singleStep() : 0;
}

void CompositeSpinBox::setSingleStep(int step) {
    if (d->m_editor)
        d->m_editor->setSingleStep(step);
}

QString CompositeSpinBox::prefix() const {
    return d->m_editor ? d->m_editor->prefix() : QString();
}

void CompositeSpinBox::setPrefix(const QString& prefix) {
    if (d->m_editor)
        d->m_editor->setPrefix(prefix);
}

QString CompositeSpinBox::suffix() const {
    return d->m_editor ? d->m_editor->suffix() : QString();
}

void CompositeSpinBox::setSuffix(const QString& suffix) {
    if (d->m_editor)
        d->m_editor->setSuffix(suffix);
}

bool CompositeSpinBox::isReadOnly() const {
    return d->m_editor ? d->m_editor->isReadOnly() : false;
}

void CompositeSpinBox::setReadOnly(bool readOnly) {
    if (d->m_editor)
        d->m_editor->setReadOnly(readOnly);
}

bool CompositeSpinBox::stepButtonsVisible() const {
    return d->m_editor ? d->m_editor->stepButtonsVisible() : false;
}

void CompositeSpinBox::setStepButtonsVisible(bool visible) {
    if (!d->m_editor)
        return;
    QPointer<CompositeSpinBox> selfGuard(this);
    d->m_editor->setStepButtonsVisible(visible);
    if (selfGuard)
        updateGeometry();
}

bool CompositeSpinBox::iconHint() const {
    return d->m_editor ? d->m_editor->iconHint() : false;
}

void CompositeSpinBox::setIconHint(bool enabled) {
    if (d->m_editor)
        d->m_editor->setIconHint(enabled);
}

int CompositeSpinBox::contentPadding() const {
    return d->m_editor ? d->m_editor->contentPadding() : 0;
}

void CompositeSpinBox::setContentPadding(int padding) {
    if (!d->m_editor)
        return;
    QPointer<CompositeSpinBox> selfGuard(this);
    d->m_editor->setContentPadding(padding);
    if (!selfGuard || !d->m_editor)
        return;
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

} // namespace animatedwidgets

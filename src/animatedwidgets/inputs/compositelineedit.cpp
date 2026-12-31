#include "animatedwidgets/inputs/compositelineedit.h"

#include "animatedwidgets/inputs/iconlineedit.h"

#include <QPointer>

namespace animatedwidgets {

struct CompositeLineEdit::Private {
    QPointer<IconLineEdit> m_editor;
};

CompositeLineEdit::CompositeLineEdit(QWidget* parent)
    : CompositeInputBase(InitMode::DeferredBinding, parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    auto* editor = new IconLineEdit(this);
    d->m_editor = editor;
    editor->setBorderVisible(false);

    const QPointer<IconLineEdit> editorGuard(editor);
    const QPointer<CompositeLineEdit> selfGuard(this);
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
    initializeThemeBinding(QStringList{QStringLiteral("CompositeLineEdit"), QStringLiteral("CompositeInput")});

    connect(editor, &QLineEdit::textChanged, this, &CompositeLineEdit::textChanged);
    connect(editor, &LineEdit::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(editor, &LineEdit::contentPaddingChanged, this, [this](int padding) {
        setSlotMargins(QMargins(padding, 0, padding, 0), QMargins(padding, 0, padding, 0));
    });
    connect(this, &CompositeInputBase::hasErrorChanged, editor, &LineEdit::setHasError);
}

CompositeLineEdit::~CompositeLineEdit() = default;

IconLineEdit* CompositeLineEdit::editor() const {
    return d->m_editor.data();
}

QString CompositeLineEdit::text() const {
    return d->m_editor ? d->m_editor->text() : QString();
}

void CompositeLineEdit::setText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setText(text);
}

QString CompositeLineEdit::placeholderText() const {
    return d->m_editor ? d->m_editor->placeholderText() : QString();
}

void CompositeLineEdit::setPlaceholderText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setPlaceholderText(text);
}

bool CompositeLineEdit::isReadOnly() const {
    return d->m_editor ? d->m_editor->isReadOnly() : false;
}

void CompositeLineEdit::setReadOnly(bool readOnly) {
    if (d->m_editor)
        d->m_editor->setReadOnly(readOnly);
}

QString CompositeLineEdit::background() const {
    return backgroundNormal();
}

void CompositeLineEdit::setBackground(const QString& css) {
    setBackgroundNormal(css);
}

void CompositeLineEdit::setBackground(const QColor& color) {
    setBackgroundNormal(color);
}

void CompositeLineEdit::setBackground(const SurfaceFill& fill) {
    setBackgroundNormal(fill);
}

int CompositeLineEdit::contentPadding() const {
    return d->m_editor ? d->m_editor->contentPadding() : 0;
}

void CompositeLineEdit::setContentPadding(int padding) {
    if (!d->m_editor)
        return;
    QPointer<CompositeLineEdit> selfGuard(this);
    d->m_editor->setContentPadding(padding);
    if (!selfGuard || !d->m_editor)
        return;
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

bool CompositeLineEdit::iconHint() const {
    return d->m_editor ? d->m_editor->iconHint() : false;
}

void CompositeLineEdit::setIconHint(bool enabled) {
    if (d->m_editor)
        d->m_editor->setIconHint(enabled);
}

bool CompositeLineEdit::leadingIconHint() const {
    return d->m_editor ? d->m_editor->leadingIconHint() : false;
}

void CompositeLineEdit::setLeadingIconHint(bool enabled) {
    if (d->m_editor)
        d->m_editor->setLeadingIconHint(enabled);
}

bool CompositeLineEdit::trailingIconHint() const {
    return d->m_editor ? d->m_editor->trailingIconHint() : false;
}

void CompositeLineEdit::setTrailingIconHint(bool enabled) {
    if (d->m_editor)
        d->m_editor->setTrailingIconHint(enabled);
}

bool CompositeLineEdit::leadingIconVisible() const {
    return d->m_editor ? d->m_editor->leadingIconVisible() : false;
}

void CompositeLineEdit::setLeadingIconVisible(bool visible) {
    if (d->m_editor)
        d->m_editor->setLeadingIconVisible(visible);
}

double CompositeLineEdit::leadingIconRotation() const {
    return d->m_editor ? d->m_editor->leadingIconRotation() : 0.0;
}

void CompositeLineEdit::setLeadingIconRotation(double degrees) {
    if (d->m_editor)
        d->m_editor->setLeadingIconRotation(degrees);
}

double CompositeLineEdit::leadingIconRotationSpeed() const {
    return d->m_editor ? d->m_editor->leadingIconRotationSpeed() : 0.0;
}

void CompositeLineEdit::setLeadingIconRotationSpeed(double revolutionsPerSecond) {
    if (d->m_editor)
        d->m_editor->setLeadingIconRotationSpeed(revolutionsPerSecond);
}

bool CompositeLineEdit::leadingIconRotating() const {
    return d->m_editor ? d->m_editor->leadingIconRotating() : false;
}

void CompositeLineEdit::setLeadingIconRotating(bool rotating) {
    if (d->m_editor)
        d->m_editor->setLeadingIconRotating(rotating);
}

bool CompositeLineEdit::trailingIconVisible() const {
    return d->m_editor ? d->m_editor->trailingIconVisible() : false;
}

void CompositeLineEdit::setTrailingIconVisible(bool visible) {
    if (d->m_editor)
        d->m_editor->setTrailingIconVisible(visible);
}

double CompositeLineEdit::trailingIconRotation() const {
    return d->m_editor ? d->m_editor->trailingIconRotation() : 0.0;
}

void CompositeLineEdit::setTrailingIconRotation(double degrees) {
    if (d->m_editor)
        d->m_editor->setTrailingIconRotation(degrees);
}

double CompositeLineEdit::trailingIconRotationSpeed() const {
    return d->m_editor ? d->m_editor->trailingIconRotationSpeed() : 0.0;
}

void CompositeLineEdit::setTrailingIconRotationSpeed(double revolutionsPerSecond) {
    if (d->m_editor)
        d->m_editor->setTrailingIconRotationSpeed(revolutionsPerSecond);
}

bool CompositeLineEdit::trailingIconRotating() const {
    return d->m_editor ? d->m_editor->trailingIconRotating() : false;
}

void CompositeLineEdit::setTrailingIconRotating(bool rotating) {
    if (d->m_editor)
        d->m_editor->setTrailingIconRotating(rotating);
}

} // namespace animatedwidgets

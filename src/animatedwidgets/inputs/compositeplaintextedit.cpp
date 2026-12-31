#include "animatedwidgets/inputs/compositeplaintextedit.h"

#include "animatedwidgets/inputs/plaintextedit.h"

#include <QPointer>

namespace animatedwidgets {

struct CompositePlainTextEdit::Private {
    QPointer<PlainTextEdit> m_editor;
};

CompositePlainTextEdit::CompositePlainTextEdit(QWidget* parent)
    : CompositeInputBase(InitMode::DeferredBinding, parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    auto* editor = new PlainTextEdit(this);
    d->m_editor = editor;
    editor->setBorderVisible(false);

    const QPointer<PlainTextEdit> editorGuard(editor);
    const QPointer<CompositePlainTextEdit> selfGuard(this);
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
        selfGuard->setSlotMargins(QMargins(inset, qMax(4, inset / 2), inset, 0),
                                  QMargins(inset, 0, inset, qMax(4, inset / 2)));
    };

    configureManagedEditor(editor, std::move(hooks));
    const int inset = editor->contentPadding();
    setSlotMargins(QMargins(inset, qMax(4, inset / 2), inset, 0), QMargins(inset, 0, inset, qMax(4, inset / 2)));
    initializeThemeBinding(QStringList{QStringLiteral("CompositePlainTextEdit"), QStringLiteral("CompositeInput")});

    connect(editor, &QPlainTextEdit::textChanged, this, &CompositePlainTextEdit::textChanged);
    connect(editor, &PlainTextEdit::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(editor, &PlainTextEdit::contentPaddingChanged, this, [this](int padding) {
        setSlotMargins(QMargins(padding, qMax(4, padding / 2), padding, 0),
                       QMargins(padding, 0, padding, qMax(4, padding / 2)));
    });
    connect(this, &CompositeInputBase::hasErrorChanged, editor, &PlainTextEdit::setHasError);
}

CompositePlainTextEdit::~CompositePlainTextEdit() = default;

PlainTextEdit* CompositePlainTextEdit::editor() const {
    return d->m_editor.data();
}

QWidget* CompositePlainTextEdit::footerWidget() const {
    return bottomWidget();
}

void CompositePlainTextEdit::setFooterWidget(QWidget* widget) {
    setBottomWidget(widget);
}

QString CompositePlainTextEdit::plainText() const {
    return d->m_editor ? d->m_editor->toPlainText() : QString();
}

void CompositePlainTextEdit::setPlainText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setPlainText(text);
}

QString CompositePlainTextEdit::placeholderText() const {
    return d->m_editor ? d->m_editor->placeholderText() : QString();
}

void CompositePlainTextEdit::setPlaceholderText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setPlaceholderText(text);
}

bool CompositePlainTextEdit::isReadOnly() const {
    return d->m_editor ? d->m_editor->isReadOnly() : false;
}

void CompositePlainTextEdit::setReadOnly(bool readOnly) {
    if (d->m_editor)
        d->m_editor->setReadOnly(readOnly);
}

QColor CompositePlainTextEdit::textColor() const {
    return d->m_editor ? d->m_editor->textColor() : QColor();
}

void CompositePlainTextEdit::setTextColor(const QColor& color) {
    if (d->m_editor)
        d->m_editor->setTextColor(color);
}

QColor CompositePlainTextEdit::disabledTextColor() const {
    return d->m_editor ? d->m_editor->disabledTextColor() : QColor();
}

void CompositePlainTextEdit::setDisabledTextColor(const QColor& color) {
    if (d->m_editor)
        d->m_editor->setDisabledTextColor(color);
}

int CompositePlainTextEdit::contentPadding() const {
    return d->m_editor ? d->m_editor->contentPadding() : 0;
}

void CompositePlainTextEdit::setContentPadding(int padding) {
    if (!d->m_editor)
        return;
    QPointer<CompositePlainTextEdit> selfGuard(this);
    d->m_editor->setContentPadding(padding);
    if (!selfGuard || !d->m_editor)
        return;
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, qMax(4, inset / 2), inset, 0), QMargins(inset, 0, inset, qMax(4, inset / 2)));
    updateGeometry();
}

const ScrollBarAppearance& CompositePlainTextEdit::scrollBarStyle() const {
    if (d->m_editor)
        return d->m_editor->scrollBarStyle();
    static const ScrollBarAppearance kDefaultScrollBarStyle;
    return kDefaultScrollBarStyle;
}

void CompositePlainTextEdit::setScrollBarStyle(const ScrollBarAppearance& style) {
    if (d->m_editor)
        d->m_editor->setScrollBarStyle(style);
}

QString CompositePlainTextEdit::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void CompositePlainTextEdit::setScrollBarHandleNormal(const QString& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void CompositePlainTextEdit::setScrollBarHandleNormal(const QColor& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CompositePlainTextEdit::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void CompositePlainTextEdit::setScrollBarHandleHover(const QString& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void CompositePlainTextEdit::setScrollBarHandleHover(const QColor& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CompositePlainTextEdit::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void CompositePlainTextEdit::setScrollBarHandlePressed(const QString& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void CompositePlainTextEdit::setScrollBarHandlePressed(const QColor& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CompositePlainTextEdit::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void CompositePlainTextEdit::setScrollBarHandleDisabled(const QString& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void CompositePlainTextEdit::setScrollBarHandleDisabled(const QColor& value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void CompositePlainTextEdit::setScrollBarExtent(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void CompositePlainTextEdit::setScrollBarHandleThickness(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void CompositePlainTextEdit::setScrollBarMinimumHandleLength(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void CompositePlainTextEdit::setScrollBarCornerRadius(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void CompositePlainTextEdit::setScrollBarEndInset(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void CompositePlainTextEdit::setScrollBarAnimationDuration(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool CompositePlainTextEdit::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void CompositePlainTextEdit::setScrollBarAutoHideEnabled(bool value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void CompositePlainTextEdit::setScrollBarAutoHideDelay(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int CompositePlainTextEdit::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void CompositePlainTextEdit::setScrollBarAutoHideAnimationDuration(int value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double CompositePlainTextEdit::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void CompositePlainTextEdit::setScrollBarIdleOpacity(double value) {
    if (!d->m_editor)
        return;
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

} // namespace animatedwidgets

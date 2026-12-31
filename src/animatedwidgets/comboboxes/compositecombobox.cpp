#include "animatedwidgets/comboboxes/compositecombobox.h"

#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QLineEdit>
#include <QPointer>

namespace animatedwidgets {

struct CompositeComboBox::Private {
    QPointer<ComboBox> m_editor;
    QPointer<PopupMenu> m_activePopup;
    bool m_itemIconHint = false;
    bool m_arrowIconHint = false;
};

CompositeComboBox::CompositeComboBox(QWidget* parent)
    : CompositeInputBase(InitMode::DeferredBinding, parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    d->m_editor = new ComboBox(this);
    d->m_editor->setBorderVisible(false);

    const QPointer<ComboBox> editorGuard(d->m_editor);
    const QPointer<CompositeComboBox> selfGuard(this);
    ManagedEditorHooks hooks;
    hooks.readOnlyProvider = [editorGuard]() {
        return editorGuard && editorGuard->isEditable() && editorGuard->lineEdit()
            && editorGuard->lineEdit()->isReadOnly();
    };
    hooks.contextSync = [editorGuard, selfGuard](ThemeContext* context) {
        if (editorGuard)
            editorGuard->setThemeContext(context);
        if (selfGuard && selfGuard->d->m_activePopup)
            selfGuard->d->m_activePopup->setThemeContext(context);
    };
    hooks.paddingSync = [editorGuard, selfGuard]() {
        if (!editorGuard || !selfGuard)
            return;
        const int inset = editorGuard->contentPadding();
        selfGuard->setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    };

    configureManagedEditor(d->m_editor, std::move(hooks));
    if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_editor)) {
        editorBinding->editHostManagedProperties(
            [](WidgetStyleData& props) {
                props.setProperty(StylePropertyNames::animationDuration(), 0);
            },
            true);
    }

    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));

    connect(d->m_editor, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &CompositeComboBox::currentIndexChanged);
    connect(d->m_editor, &QComboBox::currentTextChanged, this, &CompositeComboBox::currentTextChanged);
    connect(d->m_editor, &ComboBox::contentPaddingChanged, this, [this](int padding) {
        setSlotMargins(QMargins(padding, 0, padding, 0), QMargins(padding, 0, padding, 0));
        updateGeometry();
    });
    connect(d->m_editor, &ComboBox::popupAboutToShow, this, [this](PopupMenu* popup) {
        d->m_activePopup = popup;
        if (popup) {
            popup->effects()->setGlassBackdropOwner(this);
            if (const ThemeBinding* selfBinding = themeBinding(); selfBinding && selfBinding->explicitContext())
                popup->setThemeContext(selfBinding->explicitContext());
            if (effects()->isGlassEnabled())
                popup->setInheritedGlassBase(effects()->glassStyle());
        }
        emit popupAboutToShow(popup);
    });
    connect(d->m_editor, &ComboBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &ComboBox::setHasError);

    initializeThemeBinding(QStringList{QStringLiteral("CompositeComboBox"), QStringLiteral("CompositeInput")});
}

CompositeComboBox::~CompositeComboBox() = default;

ComboBox* CompositeComboBox::editor() const {
    return d->m_editor.data();
}

int CompositeComboBox::currentIndex() const {
    return d->m_editor ? d->m_editor->currentIndex() : -1;
}

void CompositeComboBox::setCurrentIndex(int index) {
    if (d->m_editor)
        d->m_editor->setCurrentIndex(index);
}

QString CompositeComboBox::currentText() const {
    return d->m_editor ? d->m_editor->currentText() : QString();
}

void CompositeComboBox::setCurrentText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setCurrentText(text);
}

bool CompositeComboBox::isEditable() const {
    return d->m_editor && d->m_editor->isEditable();
}

void CompositeComboBox::setEditable(bool editable) {
    if (d->m_editor)
        d->m_editor->setEditable(editable);
}

bool CompositeComboBox::popupOnEdit() const {
    return d->m_editor && d->m_editor->popupOnEdit();
}

void CompositeComboBox::setPopupOnEdit(bool enabled) {
    if (d->m_editor)
        d->m_editor->setPopupOnEdit(enabled);
}

bool CompositeComboBox::fitPopupItems() const {
    return d->m_editor && d->m_editor->fitPopupItems();
}

void CompositeComboBox::setFitPopupItems(bool enabled) {
    if (d->m_editor)
        d->m_editor->setFitPopupItems(enabled);
}

bool CompositeComboBox::arrowVisible() const {
    return d->m_editor && d->m_editor->arrowVisible();
}

void CompositeComboBox::setArrowVisible(bool visible) {
    if (d->m_editor)
        d->m_editor->setArrowVisible(visible);
}

bool CompositeComboBox::iconHint() const {
    return itemIconHint() && arrowIconHint();
}

void CompositeComboBox::setIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides([enabled](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::itemIconHint(), enabled);
            overrides.setProperty(StylePropertyNames::arrowIconHint(), enabled);
        }, true);
    }
}

bool CompositeComboBox::itemIconHint() const {
    return d->m_editor ? d->m_editor->itemIconHint() : d->m_itemIconHint;
}

void CompositeComboBox::setItemIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::itemIconHint(), enabled);
            },
            true);
    }
}

bool CompositeComboBox::arrowIconHint() const {
    return d->m_editor ? d->m_editor->arrowIconHint() : d->m_arrowIconHint;
}

void CompositeComboBox::setArrowIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::arrowIconHint(), enabled);
            },
            true);
    }
}

int CompositeComboBox::contentPadding() const {
    return d->m_editor ? d->m_editor->contentPadding() : 0;
}

void CompositeComboBox::setContentPadding(int padding) {
    QPointer<CompositeComboBox> selfGuard(this);
    if (!d->m_editor)
        return;
    d->m_editor->setContentPadding(padding);
    if (!selfGuard || !d->m_editor)
        return;
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

DefaultPopupMenuStyle CompositeComboBox::popupStyle() const {
    return d->m_editor ? d->m_editor->popupStyle() : DefaultPopupMenuStyle{};
}

void CompositeComboBox::setPopupStyle(const DefaultPopupMenuStyle& style) {
    if (d->m_editor)
        d->m_editor->setPopupStyle(style);
}

DefaultPopupMenuListStyle CompositeComboBox::popupListStyle() const {
    return d->m_editor ? d->m_editor->popupListStyle() : DefaultPopupMenuListStyle{};
}

void CompositeComboBox::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    if (d->m_editor)
        d->m_editor->setPopupListStyle(style);
}

ScrollBarAppearance CompositeComboBox::popupScrollBarStyle() const {
    return d->m_editor ? d->m_editor->popupScrollBarStyle() : ScrollBarAppearance{};
}

void CompositeComboBox::setPopupScrollBarStyle(const ScrollBarAppearance& style) {
    if (d->m_editor)
        d->m_editor->setPopupScrollBarStyle(style);
}

QString CompositeComboBox::popupScrollBarStyleSheet() const {
    return d->m_editor ? d->m_editor->popupScrollBarStyleSheet() : QString();
}

void CompositeComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    if (d->m_editor)
        d->m_editor->setPopupScrollBarStyleSheet(styleSheet);
}

QVector<SemanticPropertyBinding> CompositeComboBox::compositeSemanticBindings(const QString& widgetType) const {
    return StyleResolverV2::standardComboBoxBindings(widgetType);
}

void CompositeComboBox::applyCompositeThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                                 bool&, bool& visualChanged) {
    const auto hint = [&target](const QString& name) {
        return target.hasProperty(name) ? target.property(name) : target.property(StylePropertyNames::iconHint());
    };
    const QVariant item = hint(StylePropertyNames::itemIconHint());
    const QVariant arrow = hint(StylePropertyNames::arrowIconHint());
    if (d->m_itemIconHint != item.toBool() || d->m_arrowIconHint != arrow.toBool())
        visualChanged = true;
    d->m_itemIconHint = item.toBool();
    d->m_arrowIconHint = arrow.toBool();

    if (auto* binding = ThemeBinding::find(d->m_editor)) {
        binding->editHostManagedProperties([&](WidgetStyleData& props) {
            if (item.isValid())
                props.setProperty(StylePropertyNames::itemIconHint(), item);
            else
                props.clearProperty(StylePropertyNames::itemIconHint());
            if (arrow.isValid())
                props.setProperty(StylePropertyNames::arrowIconHint(), arrow);
            else
                props.clearProperty(StylePropertyNames::arrowIconHint());
        }, true);
    }
}

void CompositeComboBox::onGlassChanged() {
    if (d->m_activePopup)
        d->m_activePopup->setInheritedGlassBase(effects()->glassStyle());
}

} // namespace animatedwidgets

#include "animatedwidgets/comboboxes/treecombobox.h"

#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/popups/treepopupmenu.h"
#include "animatedwidgets/theme/themebinding.h"

#include <optional>

namespace animatedwidgets {

struct TreeComboBox::Private {
    QString m_searchPlaceholderText = TreePopupMenu::tr("Search items");
    QString m_emptyText = ComboListPopup::tr("No results");
    QColor m_highlightColor = QColor(QStringLiteral("#1778ff"));
    std::optional<QColor> m_searchBackgroundNormal;
    std::optional<QColor> m_searchBackgroundHover;
    std::optional<QColor> m_searchBackgroundFocus;
    std::optional<QColor> m_searchBorderNormal;
    std::optional<QColor> m_searchBorderHover;
    std::optional<QColor> m_searchBorderFocus;
    std::optional<QColor> m_searchTextColor;
    std::optional<QColor> m_searchIconColor;
    std::optional<int> m_searchBorderWidth;
    std::optional<bool> m_searchBorderVisible;
    std::optional<int> m_searchCornerRadius;
    int m_searchSpacing = 6;
    bool m_searchable = true;
    bool m_highlightEnabled = true;
    bool m_highlightBold = true;
};

TreeComboBox::TreeComboBox(QWidget* parent)
    : HierarchicalComboBox(InitMode::Subclassed, parent)
    , d(new Private)
{
    initThemeBinding();
}

TreeComboBox::~TreeComboBox() = default;

bool TreeComboBox::searchable() const {
    return d->m_searchable;
}

void TreeComboBox::setSearchable(bool enabled) {
    d->m_searchable = enabled;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setSearchable(enabled);
}

QString TreeComboBox::searchPlaceholderText() const {
    return d->m_searchPlaceholderText;
}

void TreeComboBox::setSearchPlaceholderText(const QString& text) {
    d->m_searchPlaceholderText = text;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setSearchPlaceholderText(text);
}

int TreeComboBox::searchSpacing() const {
    return d->m_searchSpacing;
}

void TreeComboBox::setSearchSpacing(int spacing) {
    d->m_searchSpacing = qMax(0, spacing);
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setSearchSpacing(d->m_searchSpacing);
}

QString TreeComboBox::emptyText() const {
    return d->m_emptyText;
}

void TreeComboBox::setEmptyText(const QString& text) {
    d->m_emptyText = text;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setEmptyText(text);
}

bool TreeComboBox::highlightEnabled() const {
    return d->m_highlightEnabled;
}

void TreeComboBox::setHighlightEnabled(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightEnabled(), enabled);
            },
            false);
    }
    d->m_highlightEnabled = enabled;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setHighlightEnabled(enabled);
}

QColor TreeComboBox::highlightColor() const {
    return d->m_highlightColor;
}

void TreeComboBox::setHighlightColor(const QColor& color) {
    if (!color.isValid())
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightColor(), color);
            },
            false);
    }
    d->m_highlightColor = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setHighlightColor(color);
}

bool TreeComboBox::highlightBold() const {
    return d->m_highlightBold;
}

void TreeComboBox::setHighlightBold(bool bold) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bold](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightBold(), bold);
            },
            false);
    }
    d->m_highlightBold = bold;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        popup->setHighlightBold(bold);
}

QStringList TreeComboBox::themeTypeChain() const {
    return QStringList{QStringLiteral("TreeComboBox"), QStringLiteral("ComboBox"), QStringLiteral("Input")};
}

void TreeComboBox::captureComboThemeDefaults(WidgetStyleData& defaults) const {
    HierarchicalComboBox::captureComboThemeDefaults(defaults);
    defaults.setProperty(StylePropertyNames::highlightEnabled(), d->m_highlightEnabled);
    defaults.setProperty(StylePropertyNames::highlightColor(), d->m_highlightColor);
    defaults.setProperty(StylePropertyNames::highlightBold(), d->m_highlightBold);
}

void TreeComboBox::applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                        bool& geometryChanged, bool& visualChanged) {
    HierarchicalComboBox::applyComboThemeStyle(target, diff, geometryChanged, visualChanged);
    bool changed = false;
    if (target.hasProperty(StylePropertyNames::highlightEnabled())) {
        const bool nextEnabled = target.property(StylePropertyNames::highlightEnabled()).toBool();
        if (d->m_highlightEnabled != nextEnabled) {
            d->m_highlightEnabled = nextEnabled;
            changed = true;
        }
    }
    const QColor nextColor = target.property(StylePropertyNames::highlightColor()).value<QColor>();
    if (nextColor.isValid() && d->m_highlightColor != nextColor) {
        d->m_highlightColor = nextColor;
        changed = true;
    }
    if (target.hasProperty(StylePropertyNames::highlightBold())) {
        const bool nextBold = target.property(StylePropertyNames::highlightBold()).toBool();
        if (d->m_highlightBold != nextBold) {
            d->m_highlightBold = nextBold;
            changed = true;
        }
    }
    if (changed) {
        if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup())) {
            if (ThemeBinding* popupBinding = ThemeBinding::find(popup)) {
                popupBinding->editHostManagedProperties(
                    [this](WidgetStyleData& props) {
                        props.setProperty(StylePropertyNames::highlightEnabled(), d->m_highlightEnabled);
                        props.setProperty(StylePropertyNames::highlightColor(), d->m_highlightColor);
                        props.setProperty(StylePropertyNames::highlightBold(), d->m_highlightBold);
                    },
                    true);
            }
        }
        visualChanged = true;
    }
}

QColor TreeComboBox::searchBackgroundNormal() const {
    return d->m_searchBackgroundNormal.value_or(QColor(Qt::white));
}

void TreeComboBox::setSearchBackgroundNormal(const QColor& color) {
    d->m_searchBackgroundNormal = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchBackgroundHover() const {
    return d->m_searchBackgroundHover.value_or(QColor());
}

void TreeComboBox::setSearchBackgroundHover(const QColor& color) {
    d->m_searchBackgroundHover = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchBackgroundFocus() const {
    return d->m_searchBackgroundFocus.value_or(QColor(Qt::white));
}

void TreeComboBox::setSearchBackgroundFocus(const QColor& color) {
    d->m_searchBackgroundFocus = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchBorderNormal() const {
    return d->m_searchBorderNormal.value_or(QColor(QStringLiteral("#c8cdd5")));
}

void TreeComboBox::setSearchBorderNormal(const QColor& color) {
    d->m_searchBorderNormal = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchBorderHover() const {
    return d->m_searchBorderHover.value_or(QColor(QStringLiteral("#8da3c0")));
}

void TreeComboBox::setSearchBorderHover(const QColor& color) {
    d->m_searchBorderHover = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchBorderFocus() const {
    return d->m_searchBorderFocus.value_or(QColor(QStringLiteral("#3478f6")));
}

void TreeComboBox::setSearchBorderFocus(const QColor& color) {
    d->m_searchBorderFocus = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchTextColor() const {
    return d->m_searchTextColor.value_or(QColor(QStringLiteral("#20242a")));
}

void TreeComboBox::setSearchTextColor(const QColor& color) {
    d->m_searchTextColor = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

QColor TreeComboBox::searchIconColor() const {
    return d->m_searchIconColor.value_or(QColor());
}

void TreeComboBox::setSearchIconColor(const QColor& color) {
    d->m_searchIconColor = color;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

int TreeComboBox::searchBorderWidth() const {
    return d->m_searchBorderWidth.value_or(1);
}

void TreeComboBox::setSearchBorderWidth(int width) {
    d->m_searchBorderWidth = qMax(0, width);
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

bool TreeComboBox::isSearchBorderVisible() const {
    return d->m_searchBorderVisible.value_or(true);
}

void TreeComboBox::setSearchBorderVisible(bool visible) {
    d->m_searchBorderVisible = visible;
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

int TreeComboBox::searchCornerRadius() const {
    return d->m_searchCornerRadius.value_or(6);
}

void TreeComboBox::setSearchCornerRadius(int radius) {
    d->m_searchCornerRadius = qMax(0, radius);
    if (auto* popup = qobject_cast<TreePopupMenu*>(currentPopup()))
        applySearchEditorStyle(popup);
}

ComboListPopup* TreeComboBox::createPopup() {
    return new TreePopupMenu(this);
}

void TreeComboBox::configurePopup(ComboListPopup* popup) {
    ComboBox::configurePopup(popup);
    auto* tree = qobject_cast<TreePopupMenu*>(popup);
    if (!tree)
        return;
    tree->setLeafOnly(leafOnly());
    tree->setSearchable(d->m_searchable);
    tree->setSearchPlaceholderText(d->m_searchPlaceholderText);
    tree->setSearchSpacing(d->m_searchSpacing);
    tree->setEmptyText(d->m_emptyText);
    if (ThemeBinding* treeBinding = ThemeBinding::find(tree)) {
        treeBinding->editHostManagedProperties(
            [this](WidgetStyleData& props) {
                props.setProperty(StylePropertyNames::highlightEnabled(), d->m_highlightEnabled);
                props.setProperty(StylePropertyNames::highlightColor(), d->m_highlightColor);
                props.setProperty(StylePropertyNames::highlightBold(), d->m_highlightBold);
            },
            true);
    }
    applySearchEditorStyle(tree);
    tree->setCurrentModelIndex(currentModelIndex());
}

void TreeComboBox::applySearchEditorStyle(TreePopupMenu* popup) const {
    if (!popup || !popup->searchEditor())
        return;

    auto* editor = popup->searchEditor();
    if (d->m_searchBorderVisible)
        editor->setBorderVisible(*d->m_searchBorderVisible);

    if (ThemeBinding* editorBinding = ThemeBinding::find(editor)) {
        editorBinding->editHostManagedProperties(
            [this](WidgetStyleData& props) {
                if (d->m_searchBackgroundNormal)
                    props.setProperty(StylePropertyNames::backgroundColor(),
                                      QVariant::fromValue(SurfaceFill::solid(*d->m_searchBackgroundNormal)));
                if (d->m_searchBackgroundHover)
                    props.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                           QVariant::fromValue(SurfaceFill::solid(*d->m_searchBackgroundHover)));
                if (d->m_searchBackgroundFocus)
                    props.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                           QVariant::fromValue(SurfaceFill::solid(*d->m_searchBackgroundFocus)));
                if (d->m_searchBorderNormal)
                    props.setProperty(StylePropertyNames::borderColor(), *d->m_searchBorderNormal);
                if (d->m_searchBorderHover)
                    props.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(),
                                           *d->m_searchBorderHover);
                if (d->m_searchBorderFocus)
                    props.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(),
                                           *d->m_searchBorderFocus);
                if (d->m_searchTextColor)
                    props.setProperty(StylePropertyNames::textColor(), *d->m_searchTextColor);
                if (d->m_searchIconColor) {
                    if (d->m_searchIconColor->isValid()) {
                        props.setProperty(StylePropertyNames::leadingIconHint(), true);
                        props.setProperty(StylePropertyNames::leadingIconColor(), *d->m_searchIconColor);
                        props.setProperty(StylePropertyNames::leadingIconHoverColor(), *d->m_searchIconColor);
                        props.setProperty(StylePropertyNames::leadingIconPressedColor(), *d->m_searchIconColor);
                    } else {
                        props.setProperty(StylePropertyNames::leadingIconHint(), itemIconHint());
                    }
                }
                if (d->m_searchBorderWidth)
                    props.setProperty(StylePropertyNames::borderWidth(), qreal(*d->m_searchBorderWidth));
                if (d->m_searchCornerRadius)
                    props.setProperty(StylePropertyNames::cornerRadius(), *d->m_searchCornerRadius);
            },
            true);
    }
}

} // namespace animatedwidgets

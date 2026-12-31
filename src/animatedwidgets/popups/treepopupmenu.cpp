#include "animatedwidgets/popups/treepopupmenu.h"

#include "animatedwidgets/comboboxes/internal/treepopupmodel.h"
#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/treemodelutils.h"

#include <QHeaderView>
#include <QKeyEvent>
#include <QPointer>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>

namespace animatedwidgets {

struct TreePopupMenu::Private {
    QTreeView* m_treeView = nullptr;
    QWidget* m_searchHeader = nullptr;
    QPointer<QVBoxLayout> m_searchHeaderLayout;
    IconLineEdit* m_searchEditor = nullptr;
    QColor m_highlightColor = QColor(QStringLiteral("#1778ff"));
    int m_popupWidth = 240;
    int m_maximumVisibleItems = 10;
    int m_searchSpacing = 6;
    bool m_searchable = true;
    bool m_highlightEnabled = true;
    bool m_highlightBold = true;
    bool m_layoutUpdatePending = false;
    bool m_closing = false;
};

TreePopupMenu::TreePopupMenu(QWidget* parent)
    : ComboListPopup(new TreePopupModel, parent, true)
    , d(new Private)
{
    d->m_treeView = new QTreeView(this);
    d->m_treeView->setHeaderHidden(true);
    d->m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    d->m_treeView->setSelectionMode(QAbstractItemView::SingleSelection);
    d->m_treeView->setExpandsOnDoubleClick(false);
    d->m_treeView->setIndentation(20);
    setView(d->m_treeView);

    d->m_searchEditor = new IconLineEdit(this);
    d->m_searchEditor->setObjectName(QStringLiteral("searchEditor"));
    d->m_searchEditor->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; }"));
    d->m_searchEditor->setLeadingIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/search.svg")));
    d->m_searchEditor->setPlaceholderText(tr("Search items"));
    d->m_searchEditor->installEventFilter(this);

    d->m_searchHeader = new QWidget(this);
    auto* headerLayout = new QVBoxLayout(d->m_searchHeader);
    d->m_searchHeaderLayout = headerLayout;
    headerLayout->setContentsMargins(0, 0, 0, d->m_searchSpacing);
    headerLayout->setSpacing(0);
    headerLayout->addWidget(d->m_searchEditor);
    setTopWidget(d->m_searchHeader);

    connect(this, &BasePopupDlg::closeRequested, this, [this] {
        d->m_closing = true;
    });
    connect(d->m_searchEditor, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (d->m_closing)
            return;
        setSearchText(text);
        if (!text.trimmed().isEmpty() && !d->m_treeView->isHidden())
            d->m_treeView->expandAll();
        scheduleTreeLayout();
    });

    connect(d->m_treeView, &QTreeView::expanded, this, &TreePopupMenu::scheduleTreeLayout);
    connect(d->m_treeView, &QTreeView::collapsed, this, &TreePopupMenu::scheduleTreeLayout);
    connect(d->m_treeView, &QTreeView::clicked, this, [this](const QModelIndex& index) {
        if (leafOnly() && index.flags().testFlag(Qt::ItemIsEnabled)
            && !TreeModelUtils::isLeaf(mapToSource(index)))
            d->m_treeView->setExpanded(index, !d->m_treeView->isExpanded(index));
    });

    initThemeBinding();
}

TreePopupMenu::~TreePopupMenu() = default;

QTreeView* TreePopupMenu::treeView() const {
    return d->m_treeView;
}

IconLineEdit* TreePopupMenu::searchEditor() const {
    return d->m_searchEditor;
}

void TreePopupMenu::setIconHint(bool enabled) {
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor)) {
            editorBinding->editHostManagedProperties(
                [enabled](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::leadingIconHint(), enabled);
                },
                true);
        } else {
            d->m_searchEditor->setLeadingIconHint(enabled);
        }
    }
    PopupMenu::setIconHint(enabled);
}

bool TreePopupMenu::leafOnly() const {
    return static_cast<TreePopupModel*>(selectionModel())->leafOnly();
}

void TreePopupMenu::setLeafOnly(bool enabled) {
    if (leafOnly() == enabled)
        return;
    const QPersistentModelIndex root = mapToSource(d->m_treeView->rootIndex());
    const QPersistentModelIndex current = mapToSource(d->m_treeView->currentIndex());
    static_cast<TreePopupModel*>(selectionModel())->setLeafOnly(enabled);
    d->m_treeView->setRootIndex(mapFromSource(root));
    setCurrentModelIndex(current);
    d->m_treeView->expandToDepth(0);
    updateTreeLayout();
}

bool TreePopupMenu::searchable() const {
    return d->m_searchable;
}

void TreePopupMenu::setSearchable(bool enabled) {
    d->m_searchable = enabled;
    d->m_searchHeader->setVisible(enabled);
    if (!enabled)
        d->m_searchEditor->clear();
    scheduleTreeLayout();
}

QString TreePopupMenu::searchPlaceholderText() const {
    return d->m_searchEditor->placeholderText();
}

void TreePopupMenu::setSearchPlaceholderText(const QString& text) {
    d->m_searchEditor->setPlaceholderText(text);
}

int TreePopupMenu::searchSpacing() const {
    return d->m_searchSpacing;
}

void TreePopupMenu::setSearchSpacing(int spacing) {
    spacing = qMax(0, spacing);
    if (d->m_searchSpacing == spacing)
        return;
    d->m_searchSpacing = spacing;
    if (d->m_searchHeaderLayout) {
        QMargins margins = d->m_searchHeaderLayout->contentsMargins();
        margins.setBottom(spacing);
        d->m_searchHeaderLayout->setContentsMargins(margins);
    }
    scheduleTreeLayout();
}

bool TreePopupMenu::highlightEnabled() const {
    return d->m_highlightEnabled;
}

void TreePopupMenu::setHighlightEnabled(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightEnabled(), enabled);
            },
            false);
    }
    d->m_highlightEnabled = enabled;
    applyHighlight();
}

QColor TreePopupMenu::highlightColor() const {
    return d->m_highlightColor;
}

void TreePopupMenu::setHighlightColor(const QColor& color) {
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
    applyHighlight();
}

bool TreePopupMenu::highlightBold() const {
    return d->m_highlightBold;
}

void TreePopupMenu::setHighlightBold(bool bold) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bold](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightBold(), bold);
            },
            false);
    }
    d->m_highlightBold = bold;
    applyHighlight();
}

WidgetThemeSpec TreePopupMenu::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec = PopupMenu::buildSurfaceWidgetSpec();
    spec.typeChain = QStringList{
        QStringLiteral("TreePopupMenu"),
        QStringLiteral("PopupMenu"),
        QStringLiteral("Popup"),
        QStringLiteral("ShadowWidget")
    };
    spec.semanticBindings = StyleResolverV2::standardPopupBindings(QStringLiteral("TreePopupMenu"));
    return spec;
}

void TreePopupMenu::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    ComboListPopup::captureSurfaceThemeDefaults(defaults);
    defaults.style.setProperty(StylePropertyNames::highlightEnabled(), d->m_highlightEnabled);
    defaults.style.setProperty(StylePropertyNames::highlightColor(), d->m_highlightColor);
    defaults.style.setProperty(StylePropertyNames::highlightBold(), d->m_highlightBold);
}

void TreePopupMenu::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                      bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    ComboListPopup::applySurfaceTheme(target, diff, forceFullSync, geometryChanged, visualChanged);

    bool highlightChanged = false;
    const bool nextEnabled = target.hasProperty(StylePropertyNames::highlightEnabled())
        ? target.property(StylePropertyNames::highlightEnabled()).toBool()
        : d->m_highlightEnabled;
    if (d->m_highlightEnabled != nextEnabled) {
        d->m_highlightEnabled = nextEnabled;
        highlightChanged = true;
    }

    const QColor nextColor = target.property(StylePropertyNames::highlightColor()).value<QColor>();
    if (nextColor.isValid() && d->m_highlightColor != nextColor) {
        d->m_highlightColor = nextColor;
        highlightChanged = true;
    }

    const bool nextBold = target.hasProperty(StylePropertyNames::highlightBold())
        ? target.property(StylePropertyNames::highlightBold()).toBool()
        : d->m_highlightBold;
    if (d->m_highlightBold != nextBold) {
        d->m_highlightBold = nextBold;
        highlightChanged = true;
    }

    if (highlightChanged) {
        applyHighlight();
        visualChanged = true;
    }
}

void TreePopupMenu::onThemeContextChanged(ThemeContext* context) {
    ComboListPopup::onThemeContextChanged(context);
    if (d->m_searchEditor)
        d->m_searchEditor->setThemeContext(context);
}

void TreePopupMenu::onThemeAnchorChanged(QWidget* anchor) {
    ComboListPopup::onThemeAnchorChanged(anchor);
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor))
            editorBinding->setAnchorWidget(anchor);
    }
}

void TreePopupMenu::onStyleApplied() {
    ComboListPopup::onStyleApplied();
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor)) {
            const bool hint = iconHint();
            editorBinding->editHostManagedProperties(
                [hint](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::leadingIconHint(), hint);
                },
                true);
        }
    }
}

void TreePopupMenu::setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) {
    ComboListPopup::setItems(model, root, column, currentRow, visibleRows, width);
    for (int section = 0; section < this->model()->columnCount(d->m_treeView->rootIndex()); ++section)
        d->m_treeView->setColumnHidden(section, section != column);
    d->m_treeView->setTreePosition(column);
    d->m_treeView->header()->setSectionResizeMode(column, QHeaderView::Stretch);
    enableFiltering();
    applyHighlight();
    d->m_treeView->expandToDepth(0);
    updateTreeLayout();
}

void TreePopupMenu::setAdaptiveHeight(int width, int maximumVisibleItems) {
    d->m_popupWidth = width > 0 ? qMax(80, width) : 0;
    d->m_maximumVisibleItems = maximumVisibleItems;
    if (d->m_closing)
        return;
    PopupMenu::setAdaptiveHeight(d->m_popupWidth, maximumVisibleItems);
}

void TreePopupMenu::applyHighlight() {
    if (auto* filter = qobject_cast<PopupMenuFilterModel*>(model())) {
        filter->setHighlightEnabled(d->m_highlightEnabled);
        filter->setHighlightColor(d->m_highlightColor);
        filter->setHighlightBold(d->m_highlightBold);
    }
}

void TreePopupMenu::scheduleTreeLayout() {
    if (d->m_closing || d->m_layoutUpdatePending)
        return;
    d->m_layoutUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_layoutUpdatePending = false;
        if (!d->m_closing)
            updateTreeLayout();
    });
}

void TreePopupMenu::updateTreeLayout() {
    if (d->m_closing)
        return;
    setAdaptiveHeight(d->m_popupWidth, d->m_maximumVisibleItems);
}

void TreePopupMenu::moveSelection(int direction) {
    if (direction != -1 && direction != 1)
        return;
    QModelIndex index = d->m_treeView->currentIndex();
    if (!index.isValid())
        index = model()->index(0, d->m_treeView->treePosition(), d->m_treeView->rootIndex());
    else
        index = direction > 0 ? d->m_treeView->indexBelow(index) : d->m_treeView->indexAbove(index);
    while (index.isValid()) {
        if (index.flags().testFlag(Qt::ItemIsEnabled)) {
            d->m_treeView->setCurrentIndex(index);
            d->m_treeView->scrollTo(index);
            return;
        }
        index = direction > 0 ? d->m_treeView->indexBelow(index) : d->m_treeView->indexAbove(index);
    }
}

void TreePopupMenu::triggerCurrentItem() {
    const QModelIndex index = d->m_treeView->currentIndex();
    if (!index.isValid() || !index.flags().testFlag(Qt::ItemIsEnabled))
        return;
    if (leafOnly() && !TreeModelUtils::isLeaf(mapToSource(index))) {
        d->m_treeView->setExpanded(index, !d->m_treeView->isExpanded(index));
        return;
    }
    ComboListPopup::triggerCurrentItem();
}

bool TreePopupMenu::eventFilter(QObject* watched, QEvent* event) {
    if ((watched == d->m_treeView || watched == d->m_searchEditor) && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter || (watched == d->m_treeView && key == Qt::Key_Space)) {
            triggerCurrentItem();
            return true;
        }
        if (watched == d->m_searchEditor && (key == Qt::Key_Up || key == Qt::Key_Down)) {
            moveSelection(key == Qt::Key_Down ? 1 : -1);
            return true;
        }
        if (watched == d->m_searchEditor && key == Qt::Key_Escape) {
            close();
            return true;
        }
    }
    return ComboListPopup::eventFilter(watched, event);
}

void TreePopupMenu::showEvent(QShowEvent* event) {
    for (QModelIndex parent = d->m_treeView->currentIndex().parent(); parent.isValid(); parent = parent.parent())
        d->m_treeView->expand(parent);
    updateTreeLayout();
    ComboListPopup::showEvent(event);
    if (d->m_treeView->currentIndex().isValid())
        d->m_treeView->scrollTo(d->m_treeView->currentIndex(), QAbstractItemView::EnsureVisible);
    if (d->m_searchable && !windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus))
        d->m_searchEditor->setFocus();
}

} // namespace animatedwidgets

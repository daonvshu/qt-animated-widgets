#include "styleeditorpage.h"

#include "../document/styleeditorsession.h"
#include "../dialogs/stylemessagepopup.h"
#include "../dialogs/stylewidgetitempopup.h"
#include "../panels/stylepropertyinspector.h"
#include "../panels/stylewidgettreeadapter.h"
#include "../panels/stylewidgettreemodel.h"
#include "../plugins/stylepluginregistry.h"
#include "../settings/styleeditorsettings.h"
#include "../widgets/stylecodeview.h"

#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QApplication>
#include <QClipboard>
#include <QIcon>
#include <QLabel>
#include <QPair>
#include <QSignalBlocker>

StyleEditorPage::StyleEditorPage(const QVariant& data, QWidget* parent)
    : WorkspacePage(data, parent)
    , pluginRegistry(static_cast<StylePluginRegistry*>(data.value<QObject*>()))
{
    Q_ASSERT(pluginRegistry);
    createLayout();
}

void StyleEditorPage::loadDocument(const StyleDocument& document) {
    const QSignalBlocker selectionBlocker(ui.widgetTree->selectionModel());
    effectPreviewOverrides.clear();
    propertyInspector->clear();
    ui.previewPanel->setPreview(nullptr);
    ui.previewPanel->setPreviewBackground(document.previewBackground);
    editorSession->setResourceSettings(document.resources);
    propertyInspector->setResourceSettings(document.resources);
    editorSession->loadItems(document.items);

    currentItemId.clear();
    collapsedCategories.clear();
    refreshDocumentTree();
    refreshDocumentPreview();
}

void StyleEditorPage::collectDocument(StyleDocument& document) const {
    document.items = editorSession->collectItems();
    document.resources = editorSession->resourceSettings();
    document.previewBackground = ui.previewPanel->previewBackground();
}

void StyleEditorPage::createLayout() {
    ui.setupUi(this);

    createCodeViews();

    animatedwidgets::ScrollBar::installOn(*ui.propertyList, Qt::Vertical);
    propertyInspector = new StylePropertyInspector(ui.propertyList, ui.propertyList);
    animatedwidgets::SmoothScrolling::install(ui.propertyList);
    editorSession = new StyleEditorSession(*pluginRegistry, ui.previewPanel);

    treeModel = new StyleWidgetTreeModel(ui.widgetTree);
    animatedwidgets::ScrollBar::installOn(*ui.widgetTree, Qt::Vertical);
    auto* adapter = new StyleWidgetTreeAdapter;
    ui.widgetTree->setAdapter(adapter, true);
    ui.widgetTree->setModel(treeModel);
    ui.widgetTree->setUniformItemHeight(48);
    ui.widgetTree->setRowSpacing(4);
    ui.widgetTree->setIndentation(18);
    ui.widgetTree->setIndentLeafItems(true);
    ui.widgetTree->setRowGridLinesVisible(false);
    ui.widgetTree->setVisualStateBackgroundVisible(true);
    ui.widgetTree->setVisualStateCornerRadius(8);
    ui.widgetTree->setBranchIconSize(12);
    ui.widgetTree->setExpandedBranchIcon(QIcon(QStringLiteral(":/styleeditor/icons/chevrondown.svg")));
    ui.widgetTree->setCollapsedBranchIcon(QIcon(QStringLiteral(":/styleeditor/icons/chevronright.svg")));
    ui.widgetTree->setFrameShape(QFrame::NoFrame);
    ui.widgetTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui.widgetTree->setSelectionMode(viv::VirtualItemView::SelectionMode::SingleSelection);
    ui.widgetTree->setExpansionAnimationEnabled(true);
    ui.widgetTree->setExpansionAnimationDuration(300);
    animatedwidgets::SmoothScrolling::install(ui.widgetTree);

    connect(adapter, &StyleWidgetTreeAdapter::addRequested, this, &StyleEditorPage::on_tree_addRequested);
    connect(adapter, &StyleWidgetTreeAdapter::editRequested, this, &StyleEditorPage::on_tree_editRequested);
    connect(adapter, &StyleWidgetTreeAdapter::removeRequested, this, &StyleEditorPage::on_tree_removeRequested);
    connect(ui.widgetTree->selectionModel(), &QItemSelectionModel::currentChanged, this, &StyleEditorPage::on_tree_currentChanged);
    connect(ui.widgetTree, &viv::VirtualTreeView::collapsed, this, [this](const QModelIndex& index) {
        collapsedCategories.insert(index.data(StyleWidgetTreeModel::CategoryRole).toString());
    });
    connect(ui.widgetTree, &viv::VirtualTreeView::expanded, this, [this](const QModelIndex& index) {
        collapsedCategories.remove(index.data(StyleWidgetTreeModel::CategoryRole).toString());
    });

    connectEditorSignals();
    refreshDocumentTree();
}

void StyleEditorPage::createCodeViews() {
    cppCodeView = new StyleCodeView(StyleCodeView::Language::Cpp, ui.cppCodePanel);
    ui.cppCodeLayout->addWidget(cppCodeView, 1);
    styleSheetCodeView = new StyleCodeView(StyleCodeView::Language::Css, ui.styleSheetCodePanel);
    ui.styleSheetCodeLayout->addWidget(styleSheetCodeView, 1);
    ui.codeSplitter->setStretchFactor(0, 1);
    ui.codeSplitter->setStretchFactor(1, 1);

    const QSignalBlocker blocker(ui.codeModeCombo);
    ui.codeModeCombo->addItems({tr("C++ code"), tr("C++ / Style sheet"), tr("Style sources")});
    ui.codeModeCombo->setCurrentIndex(StyleEditorSettings::useStyleSheetForCodePreview() ? 1 : 0);
}

void StyleEditorPage::connectEditorSignals() {
    connect(ui.previewPanel, &StylePreviewPanel::dialogRequested, this, &WorkspacePage::dialogRequested);
    connect(ui.previewPanel, &StylePreviewPanel::settingsEdited, this, [this](const StylePreviewSettings& settings) {
        editorSession->setPreviewSettings(currentItemIndex(), settings);
    });
    connect(ui.previewPanel, &StylePreviewPanel::backgroundEdited, this, &WorkspacePage::contentChanged);
    connect(ui.previewPanel, &StylePreviewPanel::previewStateChanged, this, &StyleEditorPage::refreshDocumentPreview);
    connect(ui.previewPanel, &StylePreviewPanel::previewThemeChanged, this, [this] {
        editorSession->invalidateGeneratedCode();
        rebuildCode();
    });
    connect(ui.previewPanel, &StylePreviewPanel::styleSheetEdited, this, [this](const QString& itemId, const QString& styleSheet) {
        const int index = editorSession->indexOfItem(itemId);
        editorSession->setStyleSheet(index, styleSheet);
        if (index >= 0 && itemId == currentItemId) {
            rebuildCode();
            refreshDocumentPreview();
        }
    });
    connect(propertyInspector, &StylePropertyInspector::dialogRequested, this, &WorkspacePage::dialogRequested);
    connect(propertyInspector, &StylePropertyInspector::resourceSettingsEdited, this, [this](const StyleResourceSettings& settings) {
        editorSession->setResourceSettings(settings);
        refreshDocumentPreview();
    });
    connect(editorSession, &StyleEditorSession::contentChanged, this, &WorkspacePage::contentChanged);
    connect(editorSession, &StyleEditorSession::propertyValuesChanged, this, [this](int index) {
        if (index == currentItemIndex()) {
            propertyInspector->updateValues(editorSession->items().at(index).properties);
            rebuildCode();
            refreshDocumentPreview();
        }
    });
    connect(ui.previewPanel, &StylePreviewPanel::previewUpdated, this,
            [this](const QString& itemId, const QList<animatedwidgets::styleeditor::StyleProperty>& properties, const StyleCodePreview& code) {
        if (itemId != currentItemId)
            return;
        const int index = editorSession->indexOfItem(itemId);
        if (index < 0)
            return;
        const bool initialize = editorSession->items().at(index).properties.isEmpty();
        if (!initialize && !effectPreviewOverrides.isEmpty())
            return;
        editorSession->updatePreviewResult(index, properties, code);
        if (initialize)
            rebuildProperties();
        rebuildCode();
    });
    connect(propertyInspector, &StylePropertyInspector::valueEdited, this, [this](const QString& name, const QVariant& value) {
        editorSession->setPropertyValue(currentItemIndex(), name, value);
    });
    connect(propertyInspector, &StylePropertyInspector::valuesEdited, this,
            [this](const QList<QPair<QString, QVariant>>& changes) {
                editorSession->setPropertyValues(currentItemIndex(), changes);
            });
    connect(propertyInspector, &StylePropertyInspector::effectPreviewChanged, this,
            [this](const QList<QPair<QString, QVariant>>& previewOverrides) {
                effectPreviewOverrides = previewOverrides;
                refreshDocumentPreview();
            });
}

void StyleEditorPage::hideEvent(QHideEvent* event) {
    if (propertyInspector)
        propertyInspector->dismissEffectPopup();
    WorkspacePage::hideEvent(event);
}

void StyleEditorPage::on_tree_currentChanged(const QModelIndex& index) {
    if (index.isValid() && !index.parent().isValid())
        return;

    if (propertyInspector)
        propertyInspector->dismissEffectPopup();

    currentItemId = index.data(StyleWidgetTreeModel::ItemIdRole).toString();
    const int itemIndex = currentItemIndex();
    if (itemIndex < 0) {
        currentItemId.clear();
        ui.selectedControlLabel->setText(QStringLiteral("Current item: None"));
        propertyInspector->clear();
        rebuildCode();
        refreshDocumentPreview();
        return;
    }

    ui.selectedControlLabel->setText(QStringLiteral("Current item: %1").arg(editorSession->items().at(itemIndex).displayName));
    refreshDocumentPreview();
    rebuildProperties();
    rebuildCode();
}

void StyleEditorPage::refreshDocumentTree() {
    const QList<StyleEditorItem>& items = editorSession->items();
    const QString filter = ui.documentSearchEdit->text().trimmed();
    const QSignalBlocker selectionBlocker(ui.widgetTree->selectionModel());
    const QSignalBlocker treeBlocker(ui.widgetTree);
    treeModel->rebuild(pluginRegistry->widgetTypes(), editorSession->collectItems(), filter);
    ui.documentCountLabel->setText(QString::number(items.size()));

    QModelIndex selected = treeModel->indexForItem(currentItemId);
    for (int row = 0; row < treeModel->rowCount(); ++row) {
        const QModelIndex category = treeModel->index(row, 0);
        const bool expanded = !filter.isEmpty() || !collapsedCategories.contains(category.data(StyleWidgetTreeModel::CategoryRole).toString());
        ui.widgetTree->setExpanded(category, expanded);
        if (!selected.isValid() && expanded && treeModel->rowCount(category) > 0)
            selected = treeModel->index(0, 0, category);
    }

    ui.widgetTree->setCurrentIndex(selected);
    on_tree_currentChanged(selected);
}

int StyleEditorPage::currentItemIndex() const {
    return editorSession->indexOfItem(currentItemId);
}

void StyleEditorPage::selectTreeItem(const QModelIndex& index) {
    auto* selection = ui.widgetTree->selectionModel();
    const bool currentUnchanged = selection->currentIndex() == index;
    selection->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
    if (currentUnchanged)
        on_tree_currentChanged(index);
}

void StyleEditorPage::refreshDocumentPreview() {
    const int index = currentItemIndex();
    if (index >= 0) {
        if (effectPreviewOverrides.isEmpty()) {
            const StyleEditorItem& item = editorSession->items().at(index);
            ui.previewPanel->setPreview(&item, editorSession->resourceSettings());
            return;
        }
        StyleEditorItem previewItem = editorSession->items().at(index);
        for (const auto& entry : effectPreviewOverrides) {
            for (auto& property : previewItem.properties) {
                if (property.name == entry.first) {
                    property.value = entry.second;
                    break;
                }
            }
        }
        ui.previewPanel->setPreview(&previewItem, editorSession->resourceSettings());
        return;
    }
    ui.previewPanel->setPreview(nullptr);
}

void StyleEditorPage::on_tree_addRequested(const QString& category) {
    showItemPopup(category);
}

void StyleEditorPage::on_tree_editRequested(const QString& itemId) {
    const int index = editorSession->indexOfItem(itemId);
    if (index < 0)
        return;

    const auto* type = pluginRegistry->findType(editorSession->items().at(index).widgetTypeId);
    showItemPopup(type ? StyleWidgetTreeModel::categoryName(*type) : QString(), itemId);
}

void StyleEditorPage::on_tree_removeRequested(const QPersistentModelIndex& index) {
    if (itemPopup || !index.isValid() || index.model() != treeModel || !index.parent().isValid())
        return;

    const QString itemId = index.data(StyleWidgetTreeModel::ItemIdRole).toString();
    auto* popup = new StyleMessagePopup(tr("Remove widget style"),
        tr("Remove “%1” from this document?").arg(index.data().toString()), window());
    itemPopup = popup;
    popup->setPrimaryAction(StyleMessagePopup::Action::Cancel, tr("Cancel"));
    popup->setSecondaryAction(StyleMessagePopup::Action::Accept, tr("Remove"));
    connect(popup, &StyleMessagePopup::actionSelected, this, [this, index, itemId](StyleMessagePopup::Action action) {
        if (action == StyleMessagePopup::Action::Accept && index.isValid())
            removeItem(itemId);
    });
    emit dialogRequested(popup);
}

void StyleEditorPage::removeItem(const QString& itemId) {
    const int removedIndex = editorSession->indexOfItem(itemId);
    const QModelIndex index = treeModel->indexForItem(itemId);
    if (removedIndex < 0 || !index.isValid())
        return;

    const bool wasCurrent = currentItemId == itemId;
    QString nextItemId;
    if (wasCurrent) {
        const QModelIndex parent = index.parent();
        QModelIndex sibling = treeModel->index(index.row() + 1, 0, parent);
        if (!sibling.isValid())
            sibling = treeModel->index(index.row() - 1, 0, parent);
        nextItemId = sibling.data(StyleWidgetTreeModel::ItemIdRole).toString();
    }

    if (!editorSession->removeItem(removedIndex))
        return;

    {
        const QSignalBlocker blocker(ui.widgetTree->selectionModel());
        treeModel->removeStyle(itemId);
    }
    ui.documentCountLabel->setText(QString::number(editorSession->items().size()));
    if (wasCurrent)
        selectTreeItem(treeModel->indexForItem(nextItemId));
}

void StyleEditorPage::showItemPopup(const QString& category, const QString& itemId) {
    if (itemPopup)
        return;

    QList<animatedwidgets::styleeditor::StyleEditorWidgetType> types;
    for (const auto& type : pluginRegistry->widgetTypes()) {
        if (category.isEmpty() || StyleWidgetTreeModel::categoryName(type) == category)
            types.append(type);
    }
    if (types.isEmpty())
        return;

    auto* popup = new StyleWidgetItemPopup(category.isEmpty() ? QStringLiteral("Widget styles") : category, types, window());
    itemPopup = popup;
    const int index = editorSession->indexOfItem(itemId);
    if (index >= 0) {
        const StyleEditorItem& item = editorSession->items().at(index);
        popup->setItem(item.widgetTypeId, item.displayName);
    }

    connect(popup, &StyleWidgetItemPopup::itemAccepted, this, [this, itemId](const QString& typeId, const QString& displayName) {
        applyItemChanges(itemId, typeId, displayName);
    });
    emit dialogRequested(popup);
}

void StyleEditorPage::applyItemChanges(const QString& itemId, const QString& typeId, const QString& displayName) {
    int index = -1;
    if (itemId.isEmpty()) {
        index = editorSession->addItem(typeId, displayName);
    } else {
        index = editorSession->indexOfItem(itemId);
        if (!editorSession->updateItem(index, typeId, displayName))
            index = -1;
    }
    if (index < 0) {
        rebuildProperties();
        emit dialogRequested(new StyleMessagePopup(QStringLiteral("Widget style unavailable"),
            QStringLiteral("The selected widget style could not be created. The current document has been preserved."), window()));
        return;
    }

    const auto& item = editorSession->items().at(index);
    if (itemId.isEmpty()) {
        const QModelIndex inserted = treeModel->appendStyle(item);
        ui.documentCountLabel->setText(QString::number(editorSession->items().size()));
        if (inserted.isValid()) {
            auto* tree = ui.widgetTree;
            const QModelIndex group = inserted.parent();
            if (!tree->isExpanded(group)) {
                const bool animated = tree->expansionAnimationEnabled();
                tree->setExpansionAnimationEnabled(false);
                tree->setExpanded(group, true);
                tree->setExpansionAnimationEnabled(animated);
            }

            selectTreeItem(inserted);
            tree->flushPendingRelayout();
            const QRect itemRect = tree->visualRect(inserted);
            if (itemRect.isEmpty() || itemRect.bottom() >= tree->viewport()->height())
                tree->scrollTo(inserted, viv::VirtualItemView::PositionAtBottom);
            else if (itemRect.top() < 0)
                tree->scrollTo(inserted, viv::VirtualItemView::PositionAtTop);
        }
        return;
    }

    currentItemId = item.id;
    {
        const QSignalBlocker blocker(ui.documentSearchEdit);
        ui.documentSearchEdit->clear();
    }
    if (const auto* type = pluginRegistry->findType(typeId))
        collapsedCategories.remove(StyleWidgetTreeModel::categoryName(*type));
    refreshDocumentTree();
    ui.widgetTree->scrollTo(treeModel->indexForItem(currentItemId));
}

void StyleEditorPage::rebuildProperties() {
    const int index = currentItemIndex();
    if (index < 0) {
        propertyInspector->clear();
        return;
    }
    propertyInspector->setProperties(editorSession->items().at(index).properties);
}

void StyleEditorPage::rebuildCode() {
    const int index = currentItemIndex();
    const StyleCodePreview code = index >= 0 ? editorSession->items().at(index).generatedCode : StyleCodePreview{};
    const bool mixed = ui.codeModeCombo->currentIndex() == 1;
    const bool inspect = ui.codeModeCombo->currentIndex() == 2;
    const QString& cpp = inspect ? code.styleSources : mixed ? code.mixedCpp : code.cpp;
    ui.codeTitle->setText(inspect ? tr("Style sources") : tr("Generated code"));
    ui.copyButton->setText(inspect ? tr("Copy sources") : tr("Copy C++"));

    cppCodeView->setText(cpp);
    styleSheetCodeView->setText(mixed ? code.styleSheet : QString());
    if (ui.styleSheetCodePanel->isHidden() == mixed) {
        ui.styleSheetCodePanel->setVisible(mixed);
        if (mixed)
            ui.codeSplitter->setSizes({1, 1});
    }
    ui.copyButton->setEnabled(!cpp.isEmpty());
    ui.copyStyleSheetButton->setEnabled(!code.styleSheet.isEmpty());
}

void StyleEditorPage::on_resetAllButton_clicked() {
    if (propertyInspector)
        propertyInspector->dismissEffectPopup();
    editorSession->resetProperties(currentItemIndex());
}

void StyleEditorPage::on_copyButton_clicked() {
    QApplication::clipboard()->setText(cppCodeView->text());
}

void StyleEditorPage::on_copyStyleSheetButton_clicked() {
    QApplication::clipboard()->setText(styleSheetCodeView->text());
}

void StyleEditorPage::on_codeModeCombo_currentIndexChanged(int index) {
    if (index < 0)
        return;
    if (index < 2)
        StyleEditorSettings::setUseStyleSheetForCodePreview(index == 1);
    rebuildCode();
}

void StyleEditorPage::on_documentSearchEdit_textChanged() {
    refreshDocumentTree();
}

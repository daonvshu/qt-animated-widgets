#pragma once

#include "workspacepage.h"

#include "ui_styleeditorpage.h"

#include <QList>
#include <QPair>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QSet>

class StyleCodeView;
class StyleEditorSession;
class StylePluginRegistry;
class StylePropertyInspector;
class StylePopupDialog;
class StyleWidgetTreeModel;

class StyleEditorPage : public WorkspacePage {
    Q_OBJECT

public:
    Q_INVOKABLE explicit StyleEditorPage(const QVariant& data, QWidget* parent = nullptr);

    void loadDocument(const StyleDocument& document) override;
    void collectDocument(StyleDocument& document) const override;

protected:
    void hideEvent(QHideEvent* event) override;

private slots:
    void on_resetAllButton_clicked();
    void on_copyButton_clicked();
    void on_copyStyleSheetButton_clicked();
    void on_codeModeCombo_currentIndexChanged(int index);

    void on_documentSearchEdit_textChanged();

private:
    void createLayout();
    void createCodeViews();
    void connectEditorSignals();
    void on_tree_currentChanged(const QModelIndex& index);
    void on_tree_addRequested(const QString& category);
    void on_tree_editRequested(const QString& itemId);
    void on_tree_removeRequested(const QPersistentModelIndex& index);

    void refreshDocumentTree();
    void refreshDocumentPreview();
    void rebuildProperties();
    void rebuildCode();
    void showItemPopup(const QString& category, const QString& itemId = QString());
    void applyItemChanges(const QString& itemId, const QString& typeId, const QString& displayName);
    void removeItem(const QString& itemId);
    int currentItemIndex() const;
    void selectTreeItem(const QModelIndex& index);

    Ui::StyleEditorPage ui;

    StylePluginRegistry* pluginRegistry = nullptr;
    StyleEditorSession* editorSession = nullptr;
    StylePropertyInspector* propertyInspector = nullptr;
    StyleWidgetTreeModel* treeModel = nullptr;
    StyleCodeView* cppCodeView = nullptr;
    StyleCodeView* styleSheetCodeView = nullptr;

    QPointer<StylePopupDialog> itemPopup;
    QSet<QString> collapsedCategories;
    QString currentItemId;
    QList<QPair<QString, QVariant>> effectPreviewOverrides;
};

Q_DECLARE_METATYPE(StyleEditorPage*)

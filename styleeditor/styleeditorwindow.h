#pragma once

#include "ui_styleeditorwindow.h"

#include <QMainWindow>
#include <QPointer>

#include <functional>

class QCloseEvent;
class QDragEnterEvent;
class QDropEvent;
class QMimeData;
class QTimer;

class StyleDocumentSession;
class StylePluginRegistry;
class StylePopupDialog;
class StyleThemeManager;
class StyleWorkspaceRouter;
class WorkspacePage;

class StyleEditorWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit StyleEditorWindow(QWidget* parent = nullptr);
    ~StyleEditorWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void on_styleEditorNavButton_clicked();
    void on_componentLibraryNavButton_clicked();
    void on_themeManagerNavButton_clicked();
    void on_exportNavButton_clicked();
    void on_guidelineNavButton_clicked();
    void on_helpNavButton_clicked();

    void on_newDocumentButton_clicked();
    void on_openDocumentButton_clicked();

    void on_page_contentChanged();

private:
    void createLayout();
    void updateDocumentHeader();
    void updateSaveStatus();

    void restoreLastDocument();
    void createNewDocument();
    void showOpenMenu();
    void chooseAndOpenDocument();
    void requestOpenDocument(const QString& filePath);
    void openDocument(const QString& filePath);

    void initializePage(WorkspacePage* page);
    void reloadPages();
    void collectPageContent(WorkspacePage* page);

    void scheduleAutoSave();
    bool flushAutoSave();
    bool writeCurrentDocument(bool notifyFailure = true);
    bool writeDocumentTo(const QString& filePath);

    void confirmReplaceTemporaryDocument(const std::function<void()>& continuation);
    bool saveTemporaryDocument();
    QString dialogDirectory() const;

    void runAfterPopupClosed(std::function<void()> action);
    void showPopup(StylePopupDialog* popup);
    void showError(const QString& title, const QString& message);

    static QString documentPathFromMimeData(const QMimeData* mimeData);

    Ui::StyleEditorWindow ui;

    StylePluginRegistry* pluginRegistry = nullptr;
    StyleDocumentSession* documentSession = nullptr;
    StyleWorkspaceRouter* workspaceRouter = nullptr;
    StyleThemeManager* themeManager = nullptr;
    QTimer* autoSaveTimer = nullptr;

    QPointer<StylePopupDialog> activePopup;
    bool saveFailureReported = false;
    bool saveFailureNotified = false;
    bool closeApproved = false;
};

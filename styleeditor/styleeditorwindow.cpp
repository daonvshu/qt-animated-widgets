#include "styleeditorwindow.h"

#include "document/styledocumentsession.h"
#include "dialogs/styleeffectpopup.h"
#include "dialogs/stylemessagepopup.h"
#include "navigation/styleworkspacerouter.h"
#include "pages/exportprojectpage.h"
#include "pages/thememanagerpage.h"
#include "pages/workspacepage.h"
#include "plugins/stylepluginregistry.h"
#include "settings/styleeditorsettings.h"
#include "themes/stylethememanager.h"

#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenuitem.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QMimeData>
#include <QModelIndex>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <memory>
#include <utility>

namespace {

constexpr int kAutoSaveDelay = 400;
constexpr int kOpenMenuVisibleItems = 12;
constexpr int kOpenMenuMaximumWidth = 560;
constexpr int kOpenMenuTextPadding = 56;
constexpr int kDocumentPathRole = Qt::UserRole + 100;

}

StyleEditorWindow::StyleEditorWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Animated Widgets Style Editor"));
    resize(1600, 920);
    setAcceptDrops(true);

    autoSaveTimer = new QTimer(this);
    autoSaveTimer->setSingleShot(true);
    autoSaveTimer->setInterval(kAutoSaveDelay);
    connect(autoSaveTimer, &QTimer::timeout, this, [this] {
        if (documentSession->document().modified)
            writeCurrentDocument();
    });

    createLayout();

    QTimer::singleShot(200, this, &StyleEditorWindow::restoreLastDocument);
}

StyleEditorWindow::~StyleEditorWindow() {
    // Detach and unload plugins before child QObject destruction tears down StyleThemeManager's ThemeContext.
    if (pluginRegistry) {
        pluginRegistry->unloadAll();
        pluginRegistry->setThemeContext(nullptr);
    }
}

void StyleEditorWindow::closeEvent(QCloseEvent* event) {
    if (activePopup) {
        if (activePopup->windowModality() == Qt::NonModal) {
            if (auto* effectPopup = qobject_cast<StyleEffectPopup*>(activePopup.data()))
                effectPopup->dismissWithoutAnimation();
            else
                activePopup->close();
            activePopup = nullptr;
        } else {
            event->ignore();
            activePopup->raise();
            activePopup->activateWindow();
            return;
        }
    }
    if (closeApproved) {
        event->accept();
        return;
    }

    if (!documentSession->document().filePath.isEmpty()) {
        autoSaveTimer->stop();
        if (!documentSession->document().modified || writeCurrentDocument(false)) {
            event->accept();
            return;
        }

        event->ignore();
        auto* popup = new StyleMessagePopup(QStringLiteral("Save failed"),
            QStringLiteral("The document could not be saved. Close without saving?"), this);
        popup->setPrimaryAction(StyleMessagePopup::Action::Discard, QStringLiteral("Close without saving"));
        popup->setCancelVisible(true);
        connect(popup, &StyleMessagePopup::actionSelected, this, [this](StyleMessagePopup::Action action) {
            if (action != StyleMessagePopup::Action::Discard)
                return;
            runAfterPopupClosed([this] {
                closeApproved = true;
                close();
            });
        });
        showPopup(popup);
        return;
    }

    if (!documentSession->document().modified) {
        event->accept();
        return;
    }

    event->ignore();
    auto* popup = new StyleMessagePopup(QStringLiteral("Unsaved changes"),
        QStringLiteral("Save changes to the current document?"), this);
    popup->setPrimaryAction(StyleMessagePopup::Action::Save, QStringLiteral("Save"));
    popup->setSecondaryAction(StyleMessagePopup::Action::Discard, QStringLiteral("Discard"));
    popup->setCancelVisible(true);
    connect(popup, &StyleMessagePopup::actionSelected, this, [this](StyleMessagePopup::Action action) {
        if (action == StyleMessagePopup::Action::Discard) {
            runAfterPopupClosed([this] {
                closeApproved = true;
                close();
            });
        } else if (action == StyleMessagePopup::Action::Save) {
            runAfterPopupClosed([this] {
                if (saveTemporaryDocument()) {
                    closeApproved = true;
                    close();
                }
            });
        }
    });
    showPopup(popup);
}

void StyleEditorWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (documentPathFromMimeData(event->mimeData()).isEmpty()) {
        event->ignore();
        return;
    }
    event->acceptProposedAction();
}

void StyleEditorWindow::dropEvent(QDropEvent* event) {
    const QString filePath = documentPathFromMimeData(event->mimeData());
    if (filePath.isEmpty())
        return;

    event->acceptProposedAction();
    requestOpenDocument(filePath);
}

void StyleEditorWindow::createLayout() {
    ui.setupUi(this);

    themeManager = new StyleThemeManager(this, ui.centralWidget);

    pluginRegistry = new StylePluginRegistry(this);
    connect(themeManager, &StyleThemeManager::themeContextAboutToDestroy, pluginRegistry,
            [registry = pluginRegistry] {
                if (!registry)
                    return;
                registry->unloadAll();
                registry->setThemeContext(nullptr);
            });
    pluginRegistry->setThemeContext(&themeManager->themeContext());
    pluginRegistry->load(QApplication::applicationDirPath() + QStringLiteral("/plugins/styleeditor"));

    documentSession = new StyleDocumentSession(this);
    connect(documentSession, &StyleDocumentSession::metadataChanged, this, [this] {
        updateDocumentHeader();
        if (workspaceRouter) {
            for (auto* page : workspaceRouter->pages()) {
                if (auto* exportPage = qobject_cast<ExportProjectPage*>(page))
                    exportPage->loadDocument(documentSession->document());
            }
        }
        if (documentSession->document().modified && !documentSession->document().filePath.isEmpty())
            scheduleAutoSave();
    });

    workspaceRouter = new StyleWorkspaceRouter(ui.workspaceStack, pluginRegistry, this);
    connect(workspaceRouter, &StyleWorkspaceRouter::pageCreated, this, &StyleEditorWindow::initializePage);
    connect(workspaceRouter, &StyleWorkspaceRouter::sectionChanged, this, [this](const QString& title, const QString& description) {
        ui.pageTitle->setText(title);
        ui.pageDescription->setText(description);
    });
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::StyleEditor);

    updateDocumentHeader();
}

void StyleEditorWindow::on_styleEditorNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::StyleEditor);
}

void StyleEditorWindow::on_componentLibraryNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::ComponentLibrary);
}

void StyleEditorWindow::on_themeManagerNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::ThemeManager);
}

void StyleEditorWindow::on_exportNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::ExportProject);
}

void StyleEditorWindow::on_guidelineNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::DesignGuidelines);
}

void StyleEditorWindow::on_helpNavButton_clicked() {
    workspaceRouter->navigate(StyleWorkspaceRouter::Section::HelpDocumentation);
}

void StyleEditorWindow::on_newDocumentButton_clicked() {
    if (!flushAutoSave())
        return;

    createNewDocument();
}

void StyleEditorWindow::on_openDocumentButton_clicked() {
    showOpenMenu();
}

void StyleEditorWindow::createNewDocument() {
    QFileDialog dialog(this, QStringLiteral("New style document"), dialogDirectory(),
        QStringLiteral("Style documents (*.json)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDefaultSuffix(QStringLiteral("json"));
    dialog.selectFile(QStringLiteral("untitled.json"));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;

    const QString filePath = dialog.selectedFiles().first();
    if (documentSession->document().filePath.isEmpty()) {
        writeDocumentTo(filePath);
        return;
    }

    documentSession->newDocument();
    saveFailureReported = false;
    saveFailureNotified = false;
    reloadPages();

    QString errorMessage;
    if (!documentSession->saveTo(filePath, errorMessage)) {
        showError(QStringLiteral("Save failed"), errorMessage);
        return;
    }

    StyleEditorSettings::rememberDocument(filePath);
    updateDocumentHeader();
}

void StyleEditorWindow::showOpenMenu() {
    QList<animatedwidgets::PopupMenuItem> items;
    for (const QString& filePath : StyleEditorSettings::recentFiles()) {
        animatedwidgets::PopupMenuItem item;
        item.text = QDir::toNativeSeparators(filePath);
        item.values.insert(kDocumentPathRole, filePath);
        items.append(item);
    }
    if (!items.isEmpty()) {
        animatedwidgets::PopupMenuItem separator;
        separator.separator = true;
        items.append(separator);
    }

    animatedwidgets::PopupMenuItem openItem;
    openItem.text = QStringLiteral("Open style document...");
    items.append(openItem);

    auto* popup = new animatedwidgets::PopupMenu(this);
    popup->setItems(items);
    StyleThemeManager::preparePopup(popup);
    if (auto* view = popup->view())
        view->setTextElideMode(Qt::ElideMiddle);

    const QFontMetrics metrics(popup->view() ? popup->view()->font() : popup->font());
    int textWidth = 0;
    for (const auto& item : items) {
        if (!item.separator)
            textWidth = qMax(textWidth, metrics.horizontalAdvance(item.text));
    }
    popup->setAdaptiveHeight(qBound(ui.openDocumentButton->width(), textWidth + kOpenMenuTextPadding,
        kOpenMenuMaximumWidth), kOpenMenuVisibleItems);
    popup->moveToTargetBottom(ui.openDocumentButton, Qt::AlignLeft);

    auto requestedPath = std::make_shared<QString>();
    auto openDialogRequested = std::make_shared<bool>(false);
    connect(popup, &animatedwidgets::PopupMenu::itemTriggered, this,
        [requestedPath, openDialogRequested](const QModelIndex& index) {
            const QString filePath = index.data(kDocumentPathRole).toString();
            if (filePath.isEmpty())
                *openDialogRequested = true;
            else
                *requestedPath = filePath;
        });
    connect(popup, &animatedwidgets::PopupMenu::popClosed, this,
        [this, requestedPath, openDialogRequested] {
            if (*openDialogRequested) {
                runAfterPopupClosed([this] {
                    chooseAndOpenDocument();
                });
            } else if (!requestedPath->isEmpty()) {
                const QString filePath = *requestedPath;
                runAfterPopupClosed([this, filePath] {
                    requestOpenDocument(filePath);
                });
            }
        });
    popup->show();
}

void StyleEditorWindow::chooseAndOpenDocument() {
    const QString filePath = QFileDialog::getOpenFileName(this, QStringLiteral("Open style document"),
        dialogDirectory(), QStringLiteral("Style documents (*.json)"));
    if (filePath.isEmpty())
        return;

    requestOpenDocument(filePath);
}

void StyleEditorWindow::requestOpenDocument(const QString& filePath) {
    if (!QFileInfo::exists(filePath)) {
        showError(QStringLiteral("Open failed"),
            QStringLiteral("The document does not exist:\n%1").arg(QDir::toNativeSeparators(filePath)));
        return;
    }

    confirmReplaceTemporaryDocument([this, filePath] {
        openDocument(filePath);
    });
}

void StyleEditorWindow::openDocument(const QString& filePath) {
    if (!flushAutoSave())
        return;

    QString errorMessage;
    if (!documentSession->open(filePath, errorMessage, &themeManager->themeContext().codecContext())) {
        showError(QStringLiteral("Open failed"), errorMessage);
        return;
    }

    StyleEditorSettings::rememberDocument(filePath);
    saveFailureReported = false;
    saveFailureNotified = false;
    reloadPages();
    updateDocumentHeader();
}

void StyleEditorWindow::restoreLastDocument() {
    const QString filePath = StyleEditorSettings::lastDocumentPath();
    if (filePath.isEmpty())
        return;
    if (!QFileInfo::exists(filePath)) {
        StyleEditorSettings::forgetLastDocument();
        return;
    }

    openDocument(filePath);
}

void StyleEditorWindow::updateDocumentHeader() {
    const StyleDocument& document = documentSession->document();
    const QString path = document.filePath.isEmpty() ? QStringLiteral("Temporary document")
        : QDir::toNativeSeparators(document.filePath);
    ui.documentPathLabel->setText(path);

    const QString name = document.name.isEmpty() ? QStringLiteral("Untitled") : document.name;
    setWindowTitle(QStringLiteral("%1 - Animated Widgets Style Editor").arg(name));
    updateSaveStatus();
}

void StyleEditorWindow::updateSaveStatus() {
    const StyleDocument& document = documentSession->document();
    QString status;
    if (saveFailureReported) {
        status = QStringLiteral("Save failed");
    } else if (document.filePath.isEmpty()) {
        status = QStringLiteral("Not saved yet");
    } else if (document.modified) {
        status = QStringLiteral("Saving...");
    } else {
        status = QStringLiteral("All changes saved");
    }
    ui.documentHintLabel->setText(status);
}

void StyleEditorWindow::initializePage(WorkspacePage* page) {
    StyleThemeManager::prepareWidget(page);
    if (auto* exportPage = qobject_cast<ExportProjectPage*>(page)) {
        exportPage->setEditorTheme(themeManager->theme());
        connect(themeManager, &StyleThemeManager::themeChanged, exportPage, &ExportProjectPage::setEditorTheme);
    }
    if (auto* themePage = qobject_cast<ThemeManagerPage*>(page)) {
        themePage->setTheme(themeManager->theme());
        connect(themePage, &ThemeManagerPage::themeRequested, themeManager, &StyleThemeManager::setTheme);
        connect(themeManager, &StyleThemeManager::themeChanged, themePage, &ThemeManagerPage::setTheme);
    }

    {
        const QSignalBlocker blocker(page);
        page->loadDocument(documentSession->document());
    }
    connect(page, &WorkspacePage::contentChanged, this, &StyleEditorWindow::on_page_contentChanged);
    connect(page, &WorkspacePage::dialogRequested, this, &StyleEditorWindow::showPopup);
}

void StyleEditorWindow::reloadPages() {
    for (WorkspacePage* page : workspaceRouter->pages()) {
        const QSignalBlocker blocker(page);
        page->loadDocument(documentSession->document());
    }
    themeManager->setProjectTheme(documentSession->document().projectTheme);
}

void StyleEditorWindow::on_page_contentChanged() {
    collectPageContent(qobject_cast<WorkspacePage*>(sender()));
}

void StyleEditorWindow::collectPageContent(WorkspacePage* page) {
    if (!page)
        return;

    StyleDocument content = documentSession->document();
    page->collectDocument(content);
    documentSession->updateContent(content);
    if (qobject_cast<ThemeManagerPage*>(page))
        themeManager->setProjectTheme(content.projectTheme);
}

void StyleEditorWindow::scheduleAutoSave() {
    autoSaveTimer->start();
}

bool StyleEditorWindow::flushAutoSave() {
    autoSaveTimer->stop();
    if (documentSession->document().filePath.isEmpty() || !documentSession->document().modified)
        return true;

    return writeCurrentDocument();
}

bool StyleEditorWindow::writeCurrentDocument(bool notifyFailure) {
    if (documentSession->document().filePath.isEmpty())
        return false;

    collectPageContent(workspaceRouter->currentPage());

    QString errorMessage;
    if (!documentSession->save(errorMessage)) {
        saveFailureReported = true;
        updateSaveStatus();
        if (notifyFailure && !saveFailureNotified) {
            saveFailureNotified = true;
            showError(QStringLiteral("Save failed"), errorMessage);
        }
        return false;
    }

    saveFailureReported = false;
    saveFailureNotified = false;
    updateSaveStatus();
    return true;
}

bool StyleEditorWindow::writeDocumentTo(const QString& filePath) {
    collectPageContent(workspaceRouter->currentPage());

    QString errorMessage;
    if (!documentSession->saveTo(filePath, errorMessage)) {
        saveFailureReported = true;
        saveFailureNotified = true;
        updateSaveStatus();
        showError(QStringLiteral("Save failed"), errorMessage);
        return false;
    }

    saveFailureReported = false;
    saveFailureNotified = false;
    StyleEditorSettings::rememberDocument(filePath);
    updateDocumentHeader();
    return true;
}

void StyleEditorWindow::confirmReplaceTemporaryDocument(const std::function<void()>& continuation) {
    const StyleDocument& document = documentSession->document();
    if (!document.filePath.isEmpty() || !document.modified) {
        continuation();
        return;
    }

    auto* popup = new StyleMessagePopup(QStringLiteral("Unsaved changes"),
        QStringLiteral("Save changes to the current document?"), this);
    popup->setPrimaryAction(StyleMessagePopup::Action::Save, QStringLiteral("Save"));
    popup->setSecondaryAction(StyleMessagePopup::Action::Discard, QStringLiteral("Discard"));
    popup->setCancelVisible(true);
    connect(popup, &StyleMessagePopup::actionSelected, this,
        [this, continuation](StyleMessagePopup::Action action) {
            if (action == StyleMessagePopup::Action::Discard) {
                runAfterPopupClosed([continuation] {
                    continuation();
                });
            } else if (action == StyleMessagePopup::Action::Save) {
                runAfterPopupClosed([this, continuation] {
                    if (saveTemporaryDocument())
                        continuation();
                });
            }
        });
    showPopup(popup);
}

bool StyleEditorWindow::saveTemporaryDocument() {
    QFileDialog dialog(this, QStringLiteral("Save style document"), dialogDirectory(),
        QStringLiteral("Style documents (*.json)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDefaultSuffix(QStringLiteral("json"));
    dialog.selectFile(QStringLiteral("untitled.json"));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return false;

    return writeDocumentTo(dialog.selectedFiles().first());
}

QString StyleEditorWindow::dialogDirectory() const {
    const QString currentPath = documentSession->document().filePath;
    if (!currentPath.isEmpty())
        return QFileInfo(currentPath).absolutePath();

    const QString lastPath = StyleEditorSettings::lastDocumentPath();
    if (!lastPath.isEmpty())
        return QFileInfo(lastPath).absolutePath();

    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString StyleEditorWindow::documentPathFromMimeData(const QMimeData* mimeData) {
    if (!mimeData || !mimeData->hasUrls())
        return QString();

    for (const QUrl& url : mimeData->urls()) {
        if (!url.isLocalFile())
            continue;

        const QString filePath = url.toLocalFile();
        if (QFileInfo(filePath).suffix().compare(QStringLiteral("json"), Qt::CaseInsensitive) == 0)
            return filePath;
    }
    return QString();
}

void StyleEditorWindow::runAfterPopupClosed(std::function<void()> action) {
    // A popup handles its own input grab until it is hidden, so a modal dialog
    // opened from its close handler would leave the application unresponsive.
    QTimer::singleShot(0, this, std::move(action));
}

void StyleEditorWindow::showPopup(StylePopupDialog* popup) {
    if (activePopup && activePopup != popup && activePopup->windowModality() == Qt::NonModal) {
        if (auto* effectPopup = qobject_cast<StyleEffectPopup*>(activePopup.data()))
            effectPopup->dismissWithoutAnimation();
        else
            activePopup->close();
    }
    activePopup = popup;
    connect(popup, &StylePopupDialog::finished, this, [this, popup] {
        if (activePopup == popup)
            activePopup = nullptr;
    });
    popup->showDialog();
}

void StyleEditorWindow::showError(const QString& title, const QString& message) {
    showPopup(new StyleMessagePopup(title, message, this));
}

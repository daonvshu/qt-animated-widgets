#include "exportprojectpage.h"

#include "../document/styledocument.h"
#include "../utils/stylecodegenerator.h"
#include "animatedwidgets/style/themecodec.h"
#include "animatedwidgets/style/themepresets.h"

#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QSaveFile>

ExportProjectPage::ExportProjectPage(const QVariant& data, QWidget* parent)
    : WorkspacePage(data, parent)
{
    createLayout();
}

void ExportProjectPage::createLayout() {
    ui.setupUi(this);
    ui.setupCode->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
}

void ExportProjectPage::loadDocument(const StyleDocument& document) {
    m_documentPath = document.filePath;
    if (m_theme.isEmpty() || m_followEditor != document.projectTheme.isEmpty() || (!m_followEditor && m_theme != document.projectTheme)) {
        m_theme = document.projectTheme;
        m_followEditor = m_theme.isEmpty();
        setEditorTheme(m_editorTheme);
    }
    ui.status->setText(!document.themeDraft.isNull() ? tr("Unapplied edits are excluded from the export.")
        : tr("Use this setup after creating widget. Copy instance overrides from the style editor."));
}

void ExportProjectPage::setEditorTheme(const QString& name) {
    m_editorTheme = name;
    if (m_followEditor) {
        const auto preset = name == QLatin1String("dark") ? animatedwidgets::ThemePresets::dark()
                                                          : animatedwidgets::ThemePresets::light();
        m_theme = animatedwidgets::ThemeCodec::themeToJsonObject(preset);
    }
    ui.themeName->setText(m_theme.value(QStringLiteral("name")).toString());
    ui.copyButton->setEnabled(!m_theme.isEmpty());
    ui.saveButton->setEnabled(!m_theme.isEmpty());
    ui.setupCode->setPlainText(StyleCodeGenerator::themeSetup(m_theme));
}

void ExportProjectPage::on_copyButton_clicked() {
    QApplication::clipboard()->setText(ui.setupCode->toPlainText());
}

void ExportProjectPage::on_saveButton_clicked() {
    const auto bytes = QJsonDocument(m_theme).toJson();
    const auto path = QFileDialog::getSaveFileName(this, tr("Export project theme"), QStringLiteral("theme.json"),
                                                   tr("Theme files (*.json)"));
    if (path.isEmpty())
        return;
    if (!m_documentPath.isEmpty() && QFileInfo(path) == QFileInfo(m_documentPath)) {
        ui.status->setText(tr("Choose a different file to keep the current project."));
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        ui.status->setText(file.errorString());
        return;
    }
    ui.status->setText(tr("Theme exported."));
}

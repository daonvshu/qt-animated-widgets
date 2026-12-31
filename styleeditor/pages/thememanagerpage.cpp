#include "thememanagerpage.h"

#include "../document/styledocument.h"
#include "../plugins/stylepluginregistry.h"
#include "animatedwidgets/style/themecodec.h"
#include "animatedwidgets/theme/themecontext.h"

#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QSignalBlocker>

ThemeManagerPage::ThemeManagerPage(const QVariant& data, QWidget* parent)
    : WorkspacePage(data, parent)
    , m_registry(static_cast<StylePluginRegistry*>(data.value<QObject*>()))
{
    createLayout();
}

void ThemeManagerPage::createLayout() {
    ui.setupUi(this);
    ui.themeJson->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    ui.themeCombo->addItem(QStringLiteral("Light"), QStringLiteral("light"));
    ui.themeCombo->addItem(QStringLiteral("Dark"), QStringLiteral("dark"));
}

void ThemeManagerPage::setTheme(const QString& theme) {
    const QSignalBlocker blocker(ui.themeCombo);
    const int index = ui.themeCombo->findData(theme);
    if (index >= 0)
        ui.themeCombo->setCurrentIndex(index);
}

void ThemeManagerPage::on_themeCombo_activated(int index) {
    if (index >= 0)
        emit themeRequested(ui.themeCombo->itemData(index).toString());
}

void ThemeManagerPage::loadDocument(const StyleDocument& document) {
    m_theme = document.projectTheme;
    showTheme(document.themeDraft);
}

void ThemeManagerPage::collectDocument(StyleDocument& document) const {
    document.projectTheme = m_theme;
    document.themeDraft = m_draft;
}

void ThemeManagerPage::showTheme(const QString& draft) {
    const QSignalBlocker blocker(ui.themeJson);
    m_draft = draft;
    const auto text = m_theme.isEmpty() ? QString() : QString::fromUtf8(QJsonDocument(m_theme).toJson());
    ui.themeJson->setPlainText(draft.isNull() ? text : draft);
    if (!draft.isNull())
        ui.sectionStatus->setText(tr("Draft saved in the document. Apply it to update previews and exports."));
    else if (m_theme.isEmpty())
        ui.sectionStatus->setText(tr("Previews follow the editor appearance. Enter or import a theme to override it."));
    else
        ui.sectionStatus->setText(tr("Applied theme: %1").arg(m_theme.value(QStringLiteral("name")).toString()));
}

void ThemeManagerPage::on_themeJson_textChanged() {
    m_draft = ui.themeJson->toPlainText();
    if (m_draft.isNull())
        m_draft = QStringLiteral("");
    ui.sectionStatus->setText(tr("Unapplied changes. Previews and exports use the last applied theme."));
    emit contentChanged();
}

void ThemeManagerPage::applyJson(const QByteArray& bytes) {
    using namespace animatedwidgets;
    const auto* context = m_registry ? m_registry->themeContext() : nullptr;
    const auto catalog = context ? context->codecContext() : ThemeCodecContext::builtIn();
    ThemeLoadError issue;
    const auto theme = Theme::fromJson(bytes, catalog, &issue);
    if (!theme.isValid()) {
        ui.sectionStatus->setText(issue.message());
        return;
    }
    const auto json = ThemeCodec::themeToJsonObject(theme, catalog, &issue);
    if (json.isEmpty()) {
        ui.sectionStatus->setText(issue.message());
        return;
    }
    m_theme = json;
    showTheme();
    emit contentChanged();
}

void ThemeManagerPage::on_importButton_clicked() {
    const auto path = QFileDialog::getOpenFileName(this, tr("Import project theme"), {}, tr("Theme files (*.json)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        ui.sectionStatus->setText(file.errorString());
        return;
    }
    const auto bytes = file.readAll();
    if (file.error() != QFile::NoError) {
        ui.sectionStatus->setText(file.errorString());
        return;
    }
    applyJson(bytes);
}

void ThemeManagerPage::on_applyButton_clicked() {
    applyJson(ui.themeJson->toPlainText().toUtf8());
}

void ThemeManagerPage::on_clearButton_clicked() {
    m_theme = {};
    showTheme();
    emit contentChanged();
}

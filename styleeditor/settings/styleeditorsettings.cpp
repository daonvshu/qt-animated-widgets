#include "styleeditorsettings.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

QSettings& StyleEditorSettings::store() {
    static QSettings settings(QStringLiteral("AnimatedWidgets"), QStringLiteral("StyleEditor"));
    return settings;
}

QString StyleEditorSettings::normalizedPath(const QString& filePath) {
    if (filePath.isEmpty())
        return QString();
    return QDir::cleanPath(QFileInfo(filePath).absoluteFilePath());
}

bool StyleEditorSettings::samePath(const QString& left, const QString& right) {
#ifdef Q_OS_WIN
    return QString::compare(left, right, Qt::CaseInsensitive) == 0;
#else
    return left == right;
#endif
}

QStringList StyleEditorSettings::recentFiles() {
    QStringList files;
    const QStringList stored = store().value(QStringLiteral("documents/recentFiles")).toStringList();
    for (const QString& filePath : stored) {
        const QString normalized = normalizedPath(filePath);
        if (normalized.isEmpty())
            continue;

        bool duplicate = false;
        for (const QString& existing : files) {
            if (samePath(existing, normalized)) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
            files.append(normalized);
    }
    return files;
}

QString StyleEditorSettings::lastDocumentPath() {
    return normalizedPath(store().value(QStringLiteral("documents/lastDocumentPath")).toString());
}

void StyleEditorSettings::rememberDocument(const QString& filePath) {
    const QString normalized = normalizedPath(filePath);
    if (normalized.isEmpty())
        return;

    QStringList files = recentFiles();
    for (int index = files.size() - 1; index >= 0; --index) {
        if (samePath(files.at(index), normalized))
            files.removeAt(index);
    }
    files.prepend(normalized);
    while (files.size() > kRecentFileLimit)
        files.removeLast();

    QSettings& settings = store();
    settings.setValue(QStringLiteral("documents/recentFiles"), files);
    settings.setValue(QStringLiteral("documents/lastDocumentPath"), normalized);
}

void StyleEditorSettings::forgetLastDocument() {
    store().remove(QStringLiteral("documents/lastDocumentPath"));
}

bool StyleEditorSettings::useStyleSheetForCodePreview() {
    return store().value(QStringLiteral("codePreview/useStyleSheet"), false).toBool();
}

void StyleEditorSettings::setUseStyleSheetForCodePreview(bool enabled) {
    store().setValue(QStringLiteral("codePreview/useStyleSheet"), enabled);
}

bool StyleEditorSettings::showPreviewBounds() {
    return store().value(QStringLiteral("preview/showBounds"), false).toBool();
}

void StyleEditorSettings::setShowPreviewBounds(bool enabled) {
    store().setValue(QStringLiteral("preview/showBounds"), enabled);
}

QColor StyleEditorSettings::previewBoundsColor() {
    const QString raw = store().value(QStringLiteral("preview/boundsColor")).toString();
    return raw.isEmpty() ? QColor() : QColor(raw);
}

void StyleEditorSettings::setPreviewBoundsColor(const QColor& color) {
    if (color.isValid())
        store().setValue(QStringLiteral("preview/boundsColor"), color.name(QColor::HexArgb));
    else
        store().remove(QStringLiteral("preview/boundsColor"));
}

StylePreviewLayoutMode StyleEditorSettings::previewLayoutMode() {
    const QString raw = store().value(QStringLiteral("preview/layoutMode")).toString();
    if (raw == QStringLiteral("layout") || raw == QStringLiteral("vertical") || raw == QStringLiteral("horizontal"))
        return StylePreviewLayoutMode::Layout;
    return StylePreviewLayoutMode::Fixed;
}

void StyleEditorSettings::setPreviewLayoutMode(StylePreviewLayoutMode mode) {
    store().setValue(QStringLiteral("preview/layoutMode"),
                     mode == StylePreviewLayoutMode::Layout ? QStringLiteral("layout") : QStringLiteral("fixed"));
}

QString StyleEditorSettings::previewBackgroundImage() {
    return normalizedPath(store().value(QStringLiteral("preview/backgroundImage")).toString());
}

void StyleEditorSettings::setPreviewBackgroundImage(const QString& filePath) {
    const QString normalized = normalizedPath(filePath);
    if (normalized.isEmpty())
        store().remove(QStringLiteral("preview/backgroundImage"));
    else
        store().setValue(QStringLiteral("preview/backgroundImage"), normalized);
}

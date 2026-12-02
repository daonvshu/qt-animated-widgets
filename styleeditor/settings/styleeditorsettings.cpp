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

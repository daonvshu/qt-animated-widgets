#pragma once

#include <QString>
#include <QStringList>

class QSettings;

class StyleEditorSettings {
public:
    static QStringList recentFiles();
    static QString lastDocumentPath();
    static void rememberDocument(const QString& filePath);
    static void forgetLastDocument();

    static bool useStyleSheetForCodePreview();
    static void setUseStyleSheetForCodePreview(bool enabled);

private:
    static QSettings& store();
    static QString normalizedPath(const QString& filePath);
    static bool samePath(const QString& left, const QString& right);

    static constexpr int kRecentFileLimit = 20;
};

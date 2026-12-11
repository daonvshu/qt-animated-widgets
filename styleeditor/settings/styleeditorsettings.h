#pragma once

#include "../document/stylepreviewsettings.h"

#include <QColor>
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

    static bool showPreviewBounds();
    static void setShowPreviewBounds(bool enabled);
    static QColor previewBoundsColor();
    static void setPreviewBoundsColor(const QColor& color);
    static StylePreviewLayoutMode previewLayoutMode();
    static void setPreviewLayoutMode(StylePreviewLayoutMode mode);
    static QString previewBackgroundImage();
    static void setPreviewBackgroundImage(const QString& filePath);

private:
    static QSettings& store();
    static QString normalizedPath(const QString& filePath);
    static bool samePath(const QString& left, const QString& right);

    static constexpr int kRecentFileLimit = 20;
};

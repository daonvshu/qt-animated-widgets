#pragma once

#include "animatedwidgets/styleeditor/api/styleeditorplugin.h"

class StylePreviewCatalog {
public:
    static const animatedwidgets::styleeditor::StyleEditorWidgetType* findType(const QString& id);
    static QString styleSources(QWidget* widget, int previewState);
};

#pragma once

#include "../document/styleeditoritem.h"

class QObject;

class StyleCodeGenerator {
public:
    static QString generate(const StyleEditorItem& item, const QString& projectDirectory = {});
    static StyleCodePreview generatePreview(const StyleEditorItem& item, const QString& projectDirectory, const QObject* widget);

private:
    static QString styleSheetValue(const animatedwidgets::styleeditor::StyleProperty& property, const QVariant& value, const QObject& widget);
    static QString combineStyleSheet(const QString& selector, const QString& declarations, const QString& custom);
};

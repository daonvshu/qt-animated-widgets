#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"

class QWidget;

class StylePropertyEditorUtils {
public:
    using ValueChanged = std::function<void(const QVariant&)>;

    struct Editor {
        QWidget* widget;
        ValueChanged setValue;
    };

    static Editor createEditor(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent, const ValueChanged& changed);

private:
    static Editor createAlignmentEditor(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent, const ValueChanged& changed);
    static Editor createSizeEditor(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent, const ValueChanged& changed);
};

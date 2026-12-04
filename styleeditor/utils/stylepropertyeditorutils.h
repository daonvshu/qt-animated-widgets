#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"

#include <functional>

class QWidget;

class StylePropertyEditorUtils {
public:
    using ValueChanged = std::function<void(const QVariant&)>;
    using PropertyBinder = std::function<void(const animatedwidgets::styleeditor::StyleProperty&, bool)>;

    struct Editor {
        QWidget* widget;
        PropertyBinder bind;
    };

    static Editor createEditor(animatedwidgets::styleeditor::StylePropertyType type, QWidget* parent, const ValueChanged& changed);

private:
    static Editor createAlignmentEditor(QWidget* parent, const ValueChanged& changed);
    static Editor createSizeEditor(QWidget* parent, const ValueChanged& changed);
};

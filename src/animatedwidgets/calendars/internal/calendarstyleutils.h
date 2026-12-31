#pragma once

class QWidget;

namespace animatedwidgets {

class CalendarAppearance;

class CalendarStyleUtils {
public:
    static void applyChildren(QWidget* widget, const CalendarAppearance& style, QWidget* hostAnchor = nullptr);
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QIcon>
#include <QSize>

namespace animatedwidgets {

struct TagAppearance {
    QColor background = QColor(QStringLiteral("#f2f3f5"));
    SurfaceFill backgroundFill;
    bool hasBackgroundFill = false;
    QColor border = Qt::transparent;
    QColor content = QColor(QStringLiteral("#404752"));
    QColor disabledContent = QColor(QStringLiteral("#9298a2"));
    int borderWidth = 0;
    int cornerRadius = 3;
    int contentPadding = 6;
    QSize iconSize = QSize(14, 14);
    int iconSpacing = 4;
    QIcon closeIcon; // A null icon uses the built-in close SVG.
    QSize closeIconSize = QSize(12, 12);
    int closeButtonSize = 18;
    bool closeButtonVisible = true;
    bool iconHint = false;

    SurfaceFill resolvedBackgroundFill() const {
        if (hasBackgroundFill)
            return backgroundFill;
        return background.isValid() ? SurfaceFill::solid(background) : SurfaceFill::none();
    }

    void setBackgroundFillValue(const SurfaceFill& fill) {
        backgroundFill = fill;
        hasBackgroundFill = true;
        background = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }
};

} // namespace animatedwidgets

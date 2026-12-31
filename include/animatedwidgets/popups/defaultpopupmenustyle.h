#pragma once

#include "animatedwidgets/popups/ipopupmenustyle.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QString>

namespace animatedwidgets {

class DefaultPopupMenuStyle : public IPopupMenuStyle {
public:
    void applyPopup(QWidget* popup) const override;
    QMargins margins() const override;

    SurfaceFill resolvedBackgroundFill() const {
        if (hasPopupBackgroundFill)
            return popupBackgroundFill;
        return popupBackground.isValid() ? SurfaceFill::solid(popupBackground) : SurfaceFill::none();
    }

    QString popupBackgroundCss() const {
        return resolvedBackgroundFill().toCssString();
    }

    void setPopupBackgroundFillValue(const SurfaceFill& fill) {
        popupBackgroundFill = fill;
        hasPopupBackgroundFill = true;
        popupBackground = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }

    bool setPopupBackgroundCss(const QString& css) {
        bool ok = false;
        const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
        if (!ok)
            return false;
        setPopupBackgroundFillValue(fill);
        return true;
    }

    QColor popupBackground = QColor(Qt::white); // Popup body background.
    SurfaceFill popupBackgroundFill; // Optional gradient or image popup body fill.
    bool hasPopupBackgroundFill = false; // Whether popupBackgroundFill overrides popupBackground.
    QColor popupBorder = QColor(QStringLiteral("#d5dae0")); // Popup border color.
    QColor shadowColor = QColor(QStringLiteral("#a9acb6")); // Outer shadow color, including opacity.

    int popupBorderWidth = 1; // Border width in logical pixels.
    int popupCornerRadius = 8; // Corner radius shared by the body and shadow shape.
    int shadowRadius = 12; // Shadow blur radius and reserved outer margin.

    bool shadowVisible = true; // Reserve and draw the outer shadow.
    bool borderVisible = true; // Draw the popup border.
};

} // namespace animatedwidgets

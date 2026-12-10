#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QMargins>
#include <QMetaType>
#include <QObject>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QVector>

#include <functional>

namespace animatedwidgets {
Q_NAMESPACE

enum class SliderHandleShape {
    Circle,
    RoundedRect,
    Rect,
    None
};
Q_ENUM_NS(SliderHandleShape)

enum class SliderTooltipTrigger {
    Never,
    OnHover,
    OnDrag,
    Always
};
Q_ENUM_NS(SliderTooltipTrigger)

enum class SliderTooltipPlacement {
    Auto,
    Top,
    Bottom,
    Left,
    Right
};
Q_ENUM_NS(SliderTooltipPlacement)

using SliderTooltipFormatter = std::function<QString(int value, int handleIndex)>;

struct SliderMark {
    int value = 0;
    QString label;
    QColor color;
    QColor activeColor;
    QColor labelColor;
    QColor activeLabelColor;
    QFont font;
    bool hasCustomFont = false;

    bool operator==(const SliderMark& other) const {
        return value == other.value && label == other.label && color == other.color
            && activeColor == other.activeColor && labelColor == other.labelColor
            && activeLabelColor == other.activeLabelColor && hasCustomFont == other.hasCustomFont
            && (!hasCustomFont || font == other.font);
    }

    bool operator!=(const SliderMark& other) const {
        return !(*this == other);
    }
};

struct SliderRailStyle {
    QColor normal = QColor(QStringLiteral("#e5e7eb"));
    QColor hover = QColor(QStringLiteral("#d1d5db"));
    QColor disabled = QColor(QStringLiteral("#f1f5f9"));
    int thickness = 4;
    int cornerRadius = 2;
};

struct SliderTrackStyle {
    QColor normal = QColor(QStringLiteral("#3478f6"));
    QColor hover = QColor(QStringLiteral("#2563eb"));
    QColor pressed = QColor(QStringLiteral("#1d4ed8"));
    QColor disabled = QColor(QStringLiteral("#cbd5e1"));
    int thickness = 4;
    int cornerRadius = 2;
};

struct SliderHandleStyle {
    QColor normal = QColor(QStringLiteral("#ffffff"));
    QColor hover = QColor(QStringLiteral("#ffffff"));
    QColor pressed = QColor(QStringLiteral("#ffffff"));
    QColor disabled = QColor(QStringLiteral("#f8fafc"));

    QColor borderNormal = QColor(QStringLiteral("#3478f6"));
    QColor borderHover = QColor(QStringLiteral("#2563eb"));
    QColor borderPressed = QColor(QStringLiteral("#1d4ed8"));
    QColor borderDisabled = QColor(QStringLiteral("#cbd5e1"));
    int borderWidth = 2;

    QColor focusRingColor = QColor(52, 120, 246, 64);
    int focusRingWidth = 3;

    int normalSize = 14;
    int hoverSize = 16;
    int pressedSize = 16;
    SliderHandleShape shape = SliderHandleShape::Circle;
    int cornerRadius = 4;

    QIcon icon;
    QSize iconSize = QSize(10, 10);
    bool iconHint = false;
    QColor iconNormal;
    QColor iconHover;
    QColor iconPressed;
    QColor iconDisabled;
    int hitRadius = 12;
};

struct SliderMarkStyle {
    QColor dotNormal = QColor(QStringLiteral("#ffffff"));
    QColor dotActive = QColor(QStringLiteral("#ffffff"));
    QColor dotDisabled = QColor(QStringLiteral("#f1f5f9"));
    QColor dotBorderNormal = QColor(QStringLiteral("#cbd5e1"));
    QColor dotBorderActive = QColor(QStringLiteral("#3478f6"));
    QColor dotBorderDisabled = QColor(QStringLiteral("#e2e8f0"));
    int dotSize = 8;
    int dotBorderWidth = 2;

    QFont labelFont;
    bool hasCustomLabelFont = false;
    QColor labelColor = QColor(QStringLiteral("#64748b"));
    QColor activeLabelColor = QColor(QStringLiteral("#1e293b"));
    QColor disabledLabelColor = QColor(QStringLiteral("#94a3b8"));
    int labelSpacing = 8;
};

struct SliderTickStyle {
    QColor normal;
    QColor disabled;
    int width = 1;
    int height = 4;
    int spacing = 2;
};

struct SliderTooltipStyle {
    SliderTooltipTrigger trigger = SliderTooltipTrigger::OnHover;
    SliderTooltipPlacement placement = SliderTooltipPlacement::Auto;

    QColor background = QColor(QStringLiteral("#1e293b"));
    QColor textColor = QColor(QStringLiteral("#ffffff"));
    QColor borderColor = Qt::transparent;
    int borderWidth = 0;
    int cornerRadius = 6;
    QMargins padding = QMargins(8, 4, 8, 4);

    QColor shadowColor = QColor(15, 23, 42, 48);
    int shadowRadius = 8;
    int offset = 8;
    int arrowSize = 5;

    QFont font;
    bool hasCustomFont = false;
};

struct SliderDecorationStyle {
    QIcon startIcon;
    QIcon endIcon;
    QSize iconSize = QSize(16, 16);
    int spacing = 8;
    int iconTextSpacing = 4;
    QColor iconColor = QColor(QStringLiteral("#64748b"));
    QColor activeIconColor = QColor(QStringLiteral("#3478f6"));
    QColor disabledIconColor = QColor(QStringLiteral("#cbd5e1"));
    bool iconHint = false;

    QString minimumText;
    QString maximumText;
    QColor textColor = QColor(QStringLiteral("#64748b"));
    QColor disabledTextColor = QColor(QStringLiteral("#94a3b8"));
};

struct SliderStyle {
    SliderRailStyle rail;
    SliderTrackStyle track;
    SliderHandleStyle handle;
    SliderMarkStyle mark;
    SliderTickStyle tick;
    SliderTooltipStyle tooltip;
    SliderDecorationStyle decoration;
    int stateAnimationDuration = 300;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::SliderHandleShape)
Q_DECLARE_METATYPE(animatedwidgets::SliderTooltipTrigger)
Q_DECLARE_METATYPE(animatedwidgets::SliderTooltipPlacement)
Q_DECLARE_METATYPE(animatedwidgets::SliderMark)
Q_DECLARE_METATYPE(QVector<animatedwidgets::SliderMark>)
Q_DECLARE_METATYPE(animatedwidgets::SliderStyle)

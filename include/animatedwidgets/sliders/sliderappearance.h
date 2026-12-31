#pragma once

#include "animatedwidgets/style/surfacefill.h"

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
    QColor hover;
    QColor disabled = QColor(QStringLiteral("#f1f5f9"));
    SurfaceFill normalFill;
    SurfaceFill hoverFill;
    SurfaceFill disabledFill;
    bool hasNormalFill = false;
    bool hasHoverFill = false;
    bool hasDisabledFill = false;
    int thickness = 4;
    int cornerRadius = 2;

    SurfaceFill resolvedNormalFill() const {
        return hasNormalFill ? normalFill : (normal.isValid() ? SurfaceFill::solid(normal) : SurfaceFill::none());
    }

    SurfaceFill resolvedHoverFill() const {
        return hasHoverFill ? hoverFill : (hover.isValid() ? SurfaceFill::solid(hover) : SurfaceFill::none());
    }

    SurfaceFill resolvedDisabledFill() const {
        return hasDisabledFill ? disabledFill : (disabled.isValid() ? SurfaceFill::solid(disabled) : SurfaceFill::none());
    }

    SurfaceFill resolveStateFill(bool enabled, bool hovered) const {
        const SurfaceFill n = resolvedNormalFill();
        if (!enabled) {
            const SurfaceFill d = resolvedDisabledFill();
            return !d.isEmpty() ? d : (!n.isEmpty() ? n.adjusted(100, 0.45) : SurfaceFill::none());
        }
        if (hovered) {
            const SurfaceFill h = resolvedHoverFill();
            return !h.isEmpty() ? h : (!n.isEmpty() ? n.adjusted(110) : SurfaceFill::none());
        }
        return n;
    }

    QString normalCss() const { return resolvedNormalFill().toCssString(); }
    QString hoverCss() const { return resolvedHoverFill().toCssString(); }
    QString disabledCss() const { return resolvedDisabledFill().toCssString(); }

    void setNormalFillValue(const SurfaceFill& fill) { setFillValue(normal, normalFill, hasNormalFill, fill); }
    void setHoverFillValue(const SurfaceFill& fill) { setFillValue(hover, hoverFill, hasHoverFill, fill); }
    void setDisabledFillValue(const SurfaceFill& fill) { setFillValue(disabled, disabledFill, hasDisabledFill, fill); }

    void setNormalCss(const QString& css) { setNormalFillValue(SurfaceFill::fromCssString(css)); }
    void setHoverCss(const QString& css) { setHoverFillValue(SurfaceFill::fromCssString(css)); }
    void setDisabledCss(const QString& css) { setDisabledFillValue(SurfaceFill::fromCssString(css)); }

private:
    static void setFillValue(QColor& color, SurfaceFill& fillSlot, bool& hasFill, const SurfaceFill& fill) {
        fillSlot = fill;
        hasFill = true;
        color = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }
};

struct SliderTrackStyle {
    QColor normal = QColor(QStringLiteral("#3478f6"));
    QColor hover;
    QColor pressed;
    QColor disabled = QColor(QStringLiteral("#cbd5e1"));
    SurfaceFill normalFill;
    SurfaceFill hoverFill;
    SurfaceFill pressedFill;
    SurfaceFill disabledFill;
    bool hasNormalFill = false;
    bool hasHoverFill = false;
    bool hasPressedFill = false;
    bool hasDisabledFill = false;
    int thickness = 4;
    int cornerRadius = 2;

    SurfaceFill resolvedNormalFill() const {
        return hasNormalFill ? normalFill : (normal.isValid() ? SurfaceFill::solid(normal) : SurfaceFill::none());
    }

    SurfaceFill resolvedHoverFill() const {
        return hasHoverFill ? hoverFill : (hover.isValid() ? SurfaceFill::solid(hover) : SurfaceFill::none());
    }

    SurfaceFill resolvedPressedFill() const {
        return hasPressedFill ? pressedFill : (pressed.isValid() ? SurfaceFill::solid(pressed) : SurfaceFill::none());
    }

    SurfaceFill resolvedDisabledFill() const {
        return hasDisabledFill ? disabledFill : (disabled.isValid() ? SurfaceFill::solid(disabled) : SurfaceFill::none());
    }

    SurfaceFill resolveStateFill(bool enabled, bool hovered, bool isPressed) const {
        const SurfaceFill n = resolvedNormalFill();
        const SurfaceFill h = resolvedHoverFill();
        if (!enabled) {
            const SurfaceFill d = resolvedDisabledFill();
            return !d.isEmpty() ? d : (!n.isEmpty() ? n.adjusted(100, 0.45) : SurfaceFill::none());
        }
        if (isPressed) {
            const SurfaceFill p = resolvedPressedFill();
            if (!p.isEmpty())
                return p;
            if (!h.isEmpty())
                return h.adjusted(112);
            return !n.isEmpty() ? n.adjusted(124) : SurfaceFill::none();
        }
        if (hovered)
            return !h.isEmpty() ? h : (!n.isEmpty() ? n.adjusted(112) : SurfaceFill::none());
        return n;
    }

    QString normalCss() const { return resolvedNormalFill().toCssString(); }
    QString hoverCss() const { return resolvedHoverFill().toCssString(); }
    QString pressedCss() const { return resolvedPressedFill().toCssString(); }
    QString disabledCss() const { return resolvedDisabledFill().toCssString(); }

    void setNormalFillValue(const SurfaceFill& fill) { setFillValue(normal, normalFill, hasNormalFill, fill); }
    void setHoverFillValue(const SurfaceFill& fill) { setFillValue(hover, hoverFill, hasHoverFill, fill); }
    void setPressedFillValue(const SurfaceFill& fill) { setFillValue(pressed, pressedFill, hasPressedFill, fill); }
    void setDisabledFillValue(const SurfaceFill& fill) { setFillValue(disabled, disabledFill, hasDisabledFill, fill); }

    void setNormalCss(const QString& css) { setNormalFillValue(SurfaceFill::fromCssString(css)); }
    void setHoverCss(const QString& css) { setHoverFillValue(SurfaceFill::fromCssString(css)); }
    void setPressedCss(const QString& css) { setPressedFillValue(SurfaceFill::fromCssString(css)); }
    void setDisabledCss(const QString& css) { setDisabledFillValue(SurfaceFill::fromCssString(css)); }

private:
    static void setFillValue(QColor& color, SurfaceFill& fillSlot, bool& hasFill, const SurfaceFill& fill) {
        fillSlot = fill;
        hasFill = true;
        color = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }
};

struct SliderHandleStyle {
    QColor normal = QColor(QStringLiteral("#ffffff"));
    QColor hover;
    QColor pressed;
    QColor disabled = QColor(QStringLiteral("#f8fafc"));
    SurfaceFill normalFill;
    SurfaceFill hoverFill;
    SurfaceFill pressedFill;
    SurfaceFill disabledFill;
    bool hasNormalFill = false;
    bool hasHoverFill = false;
    bool hasPressedFill = false;
    bool hasDisabledFill = false;

    QColor borderNormal = QColor(QStringLiteral("#3478f6"));
    QColor borderHover;
    QColor borderPressed;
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

    SurfaceFill resolvedNormalFill() const {
        return hasNormalFill ? normalFill : (normal.isValid() ? SurfaceFill::solid(normal) : SurfaceFill::none());
    }

    SurfaceFill resolvedHoverFill() const {
        return hasHoverFill ? hoverFill : (hover.isValid() ? SurfaceFill::solid(hover) : SurfaceFill::none());
    }

    SurfaceFill resolvedPressedFill() const {
        return hasPressedFill ? pressedFill : (pressed.isValid() ? SurfaceFill::solid(pressed) : SurfaceFill::none());
    }

    SurfaceFill resolvedDisabledFill() const {
        return hasDisabledFill ? disabledFill : (disabled.isValid() ? SurfaceFill::solid(disabled) : SurfaceFill::none());
    }

    SurfaceFill resolveStateFill(bool enabled, bool hovered, bool isPressed) const {
        const SurfaceFill n = resolvedNormalFill();
        const SurfaceFill h = resolvedHoverFill();
        if (!enabled) {
            const SurfaceFill d = resolvedDisabledFill();
            return !d.isEmpty() ? d : (!n.isEmpty() ? n.adjusted(100, 0.45) : SurfaceFill::none());
        }
        if (isPressed) {
            const SurfaceFill p = resolvedPressedFill();
            if (!p.isEmpty())
                return p;
            if (!h.isEmpty())
                return h.adjusted(112);
            return !n.isEmpty() ? n.adjusted(124) : SurfaceFill::none();
        }
        if (hovered)
            return !h.isEmpty() ? h : (!n.isEmpty() ? n.adjusted(112) : SurfaceFill::none());
        return n;
    }

    QColor resolveBorderColor(bool enabled, bool hovered, bool isPressed) const {
        return resolveColorState(borderNormal, borderHover, borderPressed, borderDisabled, enabled, hovered, isPressed);
    }

    QColor resolveIconColor(bool enabled, bool hovered, bool isPressed, const QColor& fallbackBorder) const {
        const QColor resolved = resolveColorState(iconNormal, iconHover, iconPressed, iconDisabled, enabled, hovered, isPressed);
        return resolved.isValid() ? resolved : fallbackBorder;
    }

    QString normalCss() const { return resolvedNormalFill().toCssString(); }
    QString hoverCss() const { return resolvedHoverFill().toCssString(); }
    QString pressedCss() const { return resolvedPressedFill().toCssString(); }
    QString disabledCss() const { return resolvedDisabledFill().toCssString(); }

    void setNormalFillValue(const SurfaceFill& fill) { setFillValue(normal, normalFill, hasNormalFill, fill); }
    void setHoverFillValue(const SurfaceFill& fill) { setFillValue(hover, hoverFill, hasHoverFill, fill); }
    void setPressedFillValue(const SurfaceFill& fill) { setFillValue(pressed, pressedFill, hasPressedFill, fill); }
    void setDisabledFillValue(const SurfaceFill& fill) { setFillValue(disabled, disabledFill, hasDisabledFill, fill); }

    void setNormalCss(const QString& css) { setNormalFillValue(SurfaceFill::fromCssString(css)); }
    void setHoverCss(const QString& css) { setHoverFillValue(SurfaceFill::fromCssString(css)); }
    void setPressedCss(const QString& css) { setPressedFillValue(SurfaceFill::fromCssString(css)); }
    void setDisabledCss(const QString& css) { setDisabledFillValue(SurfaceFill::fromCssString(css)); }

private:
    static QColor adjustedSolidColor(const QColor& base, int darkerFactor, qreal opacityMultiplier = 1.0) {
        if (!base.isValid())
            return {};
        const SurfaceFill adjusted = SurfaceFill::solid(base).adjusted(darkerFactor, opacityMultiplier);
        QColor color = adjusted.solidColor();
        if (color.isValid() && adjusted.opacity() < 1.0 - 1e-4)
            color.setAlpha(qBound(0, qRound(color.alpha() * adjusted.opacity()), 255));
        return color;
    }

    static QColor resolveColorState(const QColor& normalColor, const QColor& hoverColor,
                                    const QColor& pressedColor, const QColor& disabledColor,
                                    bool enabled, bool hovered, bool isPressed) {
        if (!enabled)
            return disabledColor.isValid() ? disabledColor : adjustedSolidColor(normalColor, 100, 0.45);
        if (isPressed) {
            if (pressedColor.isValid())
                return pressedColor;
            if (hoverColor.isValid())
                return adjustedSolidColor(hoverColor, 112);
            return adjustedSolidColor(normalColor, 124);
        }
        if (hovered)
            return hoverColor.isValid() ? hoverColor : adjustedSolidColor(normalColor, 112);
        return normalColor;
    }

    static void setFillValue(QColor& color, SurfaceFill& fillSlot, bool& hasFill, const SurfaceFill& fill) {
        fillSlot = fill;
        hasFill = true;
        color = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }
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
    SurfaceFill backgroundFill;
    bool hasBackgroundFill = false;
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

    SurfaceFill resolvedBackgroundFill() const {
        return hasBackgroundFill ? backgroundFill : (background.isValid() ? SurfaceFill::solid(background) : SurfaceFill::none());
    }

    QString backgroundCss() const { return resolvedBackgroundFill().toCssString(); }

    void setBackgroundFillValue(const SurfaceFill& fill) {
        backgroundFill = fill;
        hasBackgroundFill = true;
        background = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }

    void setBackgroundCss(const QString& css) { setBackgroundFillValue(SurfaceFill::fromCssString(css)); }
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

struct SliderAppearance {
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
Q_DECLARE_METATYPE(animatedwidgets::SliderAppearance)

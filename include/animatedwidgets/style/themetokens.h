#pragma once

#include "animatedwidgets/style/patchvalue.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QEasingCurve>
#include <QHash>
#include <QPoint>
#include <QString>
#include <QVariant>

namespace animatedwidgets {

struct ThemeTokens {
    QColor canvas = QColor(QStringLiteral("#f8fafc"));
    QColor surface = QColor(QStringLiteral("#ffffff"));
    QColor surfaceRaised = QColor(QStringLiteral("#ffffff"));
    QColor surfaceHover = QColor(QStringLiteral("#f1f5f9"));
    QColor surfacePressed = QColor(QStringLiteral("#e2e8f0"));
    QColor accent = QColor(QStringLiteral("#3478f6"));
    QColor accentHover = QColor(QStringLiteral("#2563eb"));
    QColor accentPressed = QColor(QStringLiteral("#1d4ed8"));
    QColor textPrimary = QColor(QStringLiteral("#0f172a"));
    QColor textSecondary = QColor(QStringLiteral("#475569"));
    QColor textDisabled = QColor(QStringLiteral("#94a3b8"));
    QColor border = QColor(QStringLiteral("#cbd5e1"));
    QColor borderHover = QColor(QStringLiteral("#94a3b8"));
    QColor focusRing = QColor(52, 120, 246, 96);
    QColor success = QColor(QStringLiteral("#22c55e"));
    QColor warning = QColor(QStringLiteral("#f59e0b"));
    QColor error = QColor(QStringLiteral("#ef4444"));

    QColor shadowColor = QColor(15, 23, 42, 42);
    int shadowRadius = 14;
    QPoint shadowOffset = QPoint(0, 0);

    QColor glassTint = QColor(255, 255, 255, 48);
    qreal glassBlurRadius = 6.0;
    qreal glassDownsampleRatio = 0.5;
    qreal glassSaturation = 1.15;
    qreal glassBrightness = 1.0;
    qreal glassHueDegrees = 0.0;
    QColor glassEdgeHighlightColor = QColor(255, 255, 255, 84);

    int cornerRadius = 6;
    qreal borderWidth = 1.0;
    int animationDuration = 300;
    QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;

    QHash<QString, QVariant> customTokens;

    static ThemeTokens light();
    static ThemeTokens dark();
    static QString tokenName(const TokenRef& ref);

    void setCustom(const QString& key, const QVariant& value);
    bool hasToken(const TokenRef& ref) const;
    QVariant lookup(const TokenRef& ref, bool* found = nullptr) const;
    ThemeTokens detachedCopy() const;

    bool operator==(const ThemeTokens& other) const;
    bool operator!=(const ThemeTokens& other) const;
};

} // namespace animatedwidgets

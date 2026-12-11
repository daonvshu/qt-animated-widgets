#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"

#include <QColor>
#include <QObject>
#include <QSize>
#include <QString>

#include <functional>
#include <memory>

class QAbstractScrollArea;
class QEvent;
class QPaintEvent;
class QPainter;
class QRect;
class QRectF;
class QWidget;

namespace animatedwidgets {

class GlassSurface;

class MultilineInputAppearance {
public:
    explicit MultilineInputAppearance(QAbstractScrollArea* owner, std::function<void(int)> applyMargin);
    ~MultilineInputAppearance();

    void initialize();
    void handleEvent(QEvent* event);
    void paintFrame(QPainter& painter, const QRectF& rect) const;
    void paintViewportBackground(QPainter& painter, const QRect& rect) const;
    QColor currentBorderColor() const;
    QColor currentBackgroundColor() const;
    QSize sizeHint(const QSize& baseHint, const QString& text, const QString& placeholder) const;
    QSize minimumSizeHint(const QSize& baseHint) const;

    bool hasError() const;
    bool setHasError(bool error);

    QColor borderNormal() const;
    void setBorderNormal(const QColor& color);
    QColor borderHover() const;
    void setBorderHover(const QColor& color);
    QColor borderFocus() const;
    void setBorderFocus(const QColor& color);
    QColor borderError() const;
    void setBorderError(const QColor& color);
    QColor borderDisabled() const;
    void setBorderDisabled(const QColor& color);

    QColor backgroundNormal() const;
    void setBackgroundNormal(const QColor& color);
    QColor backgroundHover() const;
    void setBackgroundHover(const QColor& color);
    QColor backgroundFocus() const;
    void setBackgroundFocus(const QColor& color);
    QColor backgroundError() const;
    void setBackgroundError(const QColor& color);
    QColor backgroundDisabled() const;
    void setBackgroundDisabled(const QColor& color);

    QColor textColor() const;
    void setTextColor(const QColor& color);
    QColor disabledTextColor() const;
    void setDisabledTextColor(const QColor& color);

    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    int animationDuration() const;
    void setAnimationDuration(int duration);

    const ScrollBarStyle& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarStyle& style);

    GlassStyle glassStyle() const;
    void setGlassStyle(const GlassStyle& style);
    GlassSurface* glassSurface() const;
    void refreshGlassBackdrop();

private:
    void initializeScrollBars();
    void updateScrollBarStyles();
    void syncHiddenScrollBarTheme(bool repolish);
    void scheduleHiddenScrollBarThemeSync();
    ScrollBarStyle fitScrollBarStyle(const ScrollBarStyle& style, Qt::Orientation orientation) const;
    static void makeScrollSurfaceTransparent(QWidget* widget);

    QColor targetBorderColor() const;
    QColor targetBackgroundColor() const;
    void refreshInputState(bool immediate = false);
    void updateTextPalette();
    void updateContentMargins();

    QAbstractScrollArea* m_owner;
    std::function<void(int)> m_applyMargin;

    ScrollBarStyle m_scrollBarStyle;

    ValueTransition m_borderTransition;
    ValueTransition m_backgroundTransition;
    std::unique_ptr<GlassSurface> m_glass;

    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));

    QColor m_normalBackgroundColor = QColor(Qt::white);
    QColor m_hoverBackgroundColor;
    QColor m_focusBackgroundColor = QColor(Qt::white);
    QColor m_errorBackgroundColor = QColor(QStringLiteral("#fff8f8"));
    QColor m_disabledBackgroundColor = QColor(QStringLiteral("#f3f5f7"));

    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));

    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    bool m_hasError = false;
    bool m_hovered = false;
    bool m_hiddenScrollBarSyncPending = false;

    QObject m_connections;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/shadow/shadowwidget.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QPoint>
#include <QScopedPointer>
#include <QString>

namespace animatedwidgets {

class CardBox : public ShadowWidget {
    Q_OBJECT
    Q_PROPERTY(QString backgroundColor READ backgroundColor WRITE setBackgroundColor)
    Q_PROPERTY(QColor borderColor READ borderColor WRITE setBorderColor)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)

public:
    explicit CardBox(QWidget* parent = nullptr);
    ~CardBox() override;

    QString backgroundColor() const;
    QColor backgroundColorValue() const;
    void setBackgroundColor(const QString& css);
    void setBackgroundColor(const QColor& color);
    SurfaceFill backgroundFill() const;
    void setBackgroundFill(const SurfaceFill& fill);

    QColor borderColor() const;
    void setBorderColor(const QColor& color);
    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);

    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);

    QColor shadowColor() const;
    void setShadowColor(const QColor& color);
    int shadowRadius() const;
    void setShadowRadius(int radius);
    int shadowOffsetX() const;
    void setShadowOffsetX(int x);
    int shadowOffsetY() const;
    void setShadowOffsetY(int y);

    QRect contentRect() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    void clearBackgroundOverride();
    void clearBorderOverride();
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();

protected:
    QString themeFamily() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;

    QMargins effectiveContentsMargins() const override;
    qreal glassEdgeHighlightBorderWidth() const override;
    void initLayoutOption(ShadowSurfaceLayoutOption& option) const override;
    void initPaintOption(ShadowSurfacePaintOption& option) const override;
    SurfaceFillPainter::Cache* surfaceFillCache() const override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CardBox = animatedwidgets::CardBox;
#endif

#pragma once

#include "animatedwidgets/effects/sheeneffect.h"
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
    Q_PROPERTY(bool shadowVisible READ isShadowVisible WRITE setShadowVisible)
    Q_PROPERTY(QColor shadowColor READ shadowColor WRITE setShadowColor)
    Q_PROPERTY(int shadowRadius READ shadowRadius WRITE setShadowRadius)
    Q_PROPERTY(QPoint shadowOffset READ shadowOffset WRITE setShadowOffset)
    Q_PROPERTY(int shadowOffsetX READ shadowOffsetX WRITE setShadowOffsetX)
    Q_PROPERTY(int shadowOffsetY READ shadowOffsetY WRITE setShadowOffsetY)
    Q_PROPERTY(bool sheenEnabled READ isSheenEnabled WRITE setSheenEnabled)
    Q_PROPERTY(animatedwidgets::SheenEffect::Trigger sheenTrigger READ sheenTrigger WRITE setSheenTrigger)
    Q_PROPERTY(QColor sheenColor READ sheenColor WRITE setSheenColor)
    Q_PROPERTY(double sheenAngle READ sheenAngle WRITE setSheenAngle)
    Q_PROPERTY(double sheenWidth READ sheenWidth WRITE setSheenWidth)
    Q_PROPERTY(int sheenDuration READ sheenDuration WRITE setSheenDuration)
    Q_PROPERTY(int sheenInterval READ sheenInterval WRITE setSheenInterval)
    Q_PROPERTY(bool spotlightEnabled READ isSpotlightEnabled WRITE setSpotlightEnabled)
    Q_PROPERTY(QColor spotlightColor READ spotlightColor WRITE setSpotlightColor)
    Q_PROPERTY(double spotlightRadius READ spotlightRadius WRITE setSpotlightRadius)
    Q_PROPERTY(bool spotlightBorderHighlight READ spotlightBorderHighlight WRITE setSpotlightBorderHighlight)
    Q_PROPERTY(QColor spotlightBorderColor READ spotlightBorderColor WRITE setSpotlightBorderColor)
    Q_PROPERTY(int spotlightFadeDuration READ spotlightFadeDuration WRITE setSpotlightFadeDuration)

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

    bool isSheenEnabled() const;
    void setSheenEnabled(bool enabled);
    SheenEffect::Trigger sheenTrigger() const;
    void setSheenTrigger(SheenEffect::Trigger trigger);
    QColor sheenColor() const;
    void setSheenColor(const QColor& color);
    double sheenAngle() const;
    void setSheenAngle(double degrees);
    double sheenWidth() const;
    void setSheenWidth(double normalizedWidth);
    int sheenDuration() const;
    void setSheenDuration(int milliseconds);
    int sheenInterval() const;
    void setSheenInterval(int milliseconds);
    bool isSpotlightEnabled() const;
    void setSpotlightEnabled(bool enabled);
    QColor spotlightColor() const;
    void setSpotlightColor(const QColor& color);
    double spotlightRadius() const;
    void setSpotlightRadius(double radius);
    bool spotlightBorderHighlight() const;
    void setSpotlightBorderHighlight(bool enabled);
    QColor spotlightBorderColor() const;
    void setSpotlightBorderColor(const QColor& color);
    int spotlightFadeDuration() const;
    void setSpotlightFadeDuration(int milliseconds);

    QRect contentRect() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    void clearBackgroundOverride();
    void clearBorderOverride();
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();

public slots:
    void playSheen();
    void stopSheen();

protected:
    QString themeFamily() const override;
    void captureSurfaceThemeDefaults(ResolvedStyle& defaults) const override;
    void applySurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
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

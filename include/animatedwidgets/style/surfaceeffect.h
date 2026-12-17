#pragma once

#include "animatedwidgets/style/surfaceeffectstyle.h"

#include <QObject>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QScopedPointer>

class QPainter;
class QWidget;

namespace animatedwidgets {

class SurfaceEffect : public QObject {
    Q_OBJECT

public:
    explicit SurfaceEffect(QWidget* target, QObject* parent = nullptr);
    ~SurfaceEffect() override;

    const SurfaceEffectStyle& effectStyle() const;
    void setEffectStyle(const SurfaceEffectStyle& style);

    bool isActive() const;

    bool isSheenEnabled() const;
    void setSheenEnabled(bool enabled);
    SurfaceEffectStyle::SheenTrigger sheenTrigger() const;
    void setSheenTrigger(SurfaceEffectStyle::SheenTrigger trigger);
    QColor sheenColor() const;
    void setSheenColor(const QColor& color);
    qreal sheenAngle() const;
    void setSheenAngle(qreal degrees);
    qreal sheenWidth() const;
    void setSheenWidth(qreal normalizedWidth);
    int sheenDuration() const;
    void setSheenDuration(int milliseconds);
    int sheenInterval() const;
    void setSheenInterval(int milliseconds);

    bool isSpotlightEnabled() const;
    void setSpotlightEnabled(bool enabled);
    QColor spotlightColor() const;
    void setSpotlightColor(const QColor& color);
    qreal spotlightRadius() const;
    void setSpotlightRadius(qreal radius);
    bool spotlightBorderHighlight() const;
    void setSpotlightBorderHighlight(bool enabled);
    QColor spotlightBorderColor() const;
    void setSpotlightBorderColor(const QColor& color);
    int spotlightFadeDuration() const;
    void setSpotlightFadeDuration(int milliseconds);

    qreal sheenProgress() const;
    bool isSheenRunning() const;
    QPointF spotlightPosition() const;
    qreal spotlightOpacity() const;

    void setSheenProgress(qreal progress);
    void setSpotlightState(const QPointF& position, qreal opacity);

    void paintOverlay(QPainter& painter, const QRectF& rect, qreal cornerRadius = 0.0, bool circle = false) const;
    void paintOverlay(QPainter& painter, const QPainterPath& clipPath, const QRectF& bounds) const;
    void paintBorderOverlay(QPainter& painter, const QRectF& rect, qreal cornerRadius = 0.0,
                            qreal borderWidth = 1.0, bool circle = false) const;

public slots:
    void playSheen();
    void stopSheen();

signals:
    void updated();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

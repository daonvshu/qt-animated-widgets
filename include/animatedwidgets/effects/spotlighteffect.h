#pragma once

#include "animatedwidgets/effects/visualeffect.h"

#include <QColor>
#include <QPointF>
#include <QScopedPointer>

namespace animatedwidgets {

class SpotlightEffect final : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY changed)
    Q_PROPERTY(bool borderHighlight READ borderHighlight WRITE setBorderHighlight NOTIFY changed)
    Q_PROPERTY(QColor borderColor READ borderColor WRITE setBorderColor NOTIFY changed)
    Q_PROPERTY(int fadeDuration READ fadeDuration WRITE setFadeDuration NOTIFY changed)

public:
    explicit SpotlightEffect(QObject* parent = nullptr);
    ~SpotlightEffect() override;

    static QString staticEffectId();
    static QColor defaultColor();
    static qreal defaultRadius();
    static bool defaultBorderHighlight();
    static QColor defaultBorderColor();
    static int defaultFadeDuration();

    QString effectId() const override;
    RenderPasses renderPasses() const override;
    bool wantsHoverEvents() const override;
    bool isActive() const override;

    QColor color() const;
    void setColor(const QColor& color);
    qreal radius() const;
    void setRadius(qreal radius);
    bool borderHighlight() const;
    void setBorderHighlight(bool enabled);
    QColor borderColor() const;
    void setBorderColor(const QColor& color);
    int fadeDuration() const;
    void setFadeDuration(int milliseconds);

    QPointF position() const;
    qreal opacity() const;
    void setState(const QPointF& position, qreal opacity);

    void detachHost(QWidget* host) override;
    void handleHostEvent(QWidget* host, QEvent* event) override;
    void paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const override;

protected:
    void onEnabledChanged(bool enabled) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

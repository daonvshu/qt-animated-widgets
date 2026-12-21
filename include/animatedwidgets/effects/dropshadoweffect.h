#pragma once

#include "animatedwidgets/effects/visualeffect.h"

#include <QColor>
#include <QMargins>
#include <QPainterPath>
#include <QPointF>
#include <QScopedPointer>

#include <functional>

namespace animatedwidgets {

// Paints a blurred outer drop shadow in the BehindSurface pass. Because QWidget clips painting to its own bounds,
// hosts must reserve requiredMargins() around the surface outerRect() so the shadow is not clipped.
class DropShadowEffect final : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(qreal blurRadius READ blurRadius WRITE setBlurRadius NOTIFY changed)
    Q_PROPERTY(QPointF offset READ offset WRITE setOffset NOTIFY changed)
    Q_PROPERTY(Qt::Edges edges READ edges WRITE setEdges NOTIFY changed)

public:
    using ShapePathProvider = std::function<QPainterPath(const SurfaceGeometry&)>;

    explicit DropShadowEffect(QObject* parent = nullptr);
    ~DropShadowEffect() override;

    static QString staticEffectId();
    static QColor defaultColor();
    static qreal defaultBlurRadius();
    static QPointF defaultOffset();
    static Qt::Edges defaultEdges();

    QString effectId() const override;
    RenderPasses renderPasses() const override;
    bool isActive() const override;

    QColor color() const;
    void setColor(const QColor& color);
    qreal blurRadius() const;
    void setBlurRadius(qreal radius);
    QPointF offset() const;
    void setOffset(const QPointF& offset);
    Qt::Edges edges() const;
    void setEdges(Qt::Edges edges);

    // Logical outer margins the host widget should reserve around the surface bounds for this shadow.
    QMargins requiredMargins() const;

    // Optional callback to extend the shadow silhouette beyond geometry.outerClipPath() (for example, popup arrows).
    void setShapePathProvider(ShapePathProvider provider);
    void invalidateCache();

    void paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const override;

protected:
    void onEnabledChanged(bool enabled) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

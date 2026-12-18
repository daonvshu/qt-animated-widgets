#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/visualeffect.h"

#include <QObject>
#include <QScopedPointer>
#include <QString>
#include <QVector>

#include <functional>
#include <memory>

class QPainter;
class QWidget;

namespace animatedwidgets {

class GlassSurface;

class SurfacePipeline : public QObject {
    Q_OBJECT

public:
    using LayerCallback = std::function<void(QPainter&)>;
    using GlassInitializer = std::function<void(GlassSurface&)>;

    explicit SurfacePipeline(QWidget* host, QObject* parent = nullptr);
    ~SurfacePipeline() override;

    QWidget* hostWidget() const;

    GlassSurface* glass(bool createIfMissing = false) const;
    void setGlassInitializer(GlassInitializer initializer);
    bool hasGlass() const;
    bool isGlassEnabled() const;

    VisualEffect* addEffect(std::unique_ptr<VisualEffect> effect);
    bool removeEffect(const QString& id);
    void clearEffects();
    VisualEffect* effect(const QString& id) const;
    QVector<VisualEffect*> effects() const;
    bool hasActiveEffects() const;
    bool hasEffectInPass(VisualEffect::RenderPass pass) const;

    template <typename T>
    T* effect() const {
        return qobject_cast<T*>(effect(T::staticEffectId()));
    }

    template <typename T>
    T* ensureEffect() {
        if (T* existing = effect<T>())
            return existing;
        return qobject_cast<T*>(addEffect(std::make_unique<T>()));
    }

    void paintPass(QPainter& painter, VisualEffect::RenderPass pass, const SurfaceGeometry& geometry) const;
    void paintBackdrop(QPainter& painter, const SurfaceGeometry& geometry) const;
    void paintBorderEffects(QPainter& painter, const SurfaceGeometry& geometry) const;
    void paintBeforeContent(QPainter& painter, const SurfaceGeometry& geometry,
                            const LayerCallback& paintFill = {},
                            const LayerCallback& paintBorder = {}) const;
    void paintAfterContent(QPainter& painter, const SurfaceGeometry& geometry) const;

signals:
    void effectsChanged();
    void updated();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

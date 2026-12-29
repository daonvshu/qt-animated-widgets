#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/visualeffect.h"

#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QStringList>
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
    enum class EffectOwnership {
        ThemeManaged,
        ExplicitOwned
    };

    struct ThemeEffectOrigin {
        quintptr registryIdentity = 0;
        quint64 factoryGeneration = 0;

        bool operator==(const ThemeEffectOrigin& other) const {
            return registryIdentity == other.registryIdentity
                && factoryGeneration == other.factoryGeneration;
        }

        bool operator!=(const ThemeEffectOrigin& other) const {
            return !(*this == other);
        }
    };

    // Keeps retired effects alive and coalesces host hooks and effectsChanged notifications across a batch.
    class BatchGuard {
    public:
        explicit BatchGuard(SurfacePipeline* pipeline);
        ~BatchGuard();

        BatchGuard(const BatchGuard&) = delete;
        BatchGuard& operator=(const BatchGuard&) = delete;

    private:
        QPointer<SurfacePipeline> m_pipeline;
    };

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
    VisualEffect* addThemeManagedEffect(std::unique_ptr<VisualEffect> effect,
                                        ThemeEffectOrigin origin = {});
    bool removeEffect(const QString& id);
    bool removeThemeManagedEffect(const QString& id);
    bool clearThemeManagedEffects();
    void clearEffects();
    VisualEffect* effect(const QString& id) const;
    QVector<VisualEffect*> effects() const;
    bool hasActiveEffects() const;
    bool hasEffectInPass(VisualEffect::RenderPass pass) const;

    EffectOwnership effectOwnership(const QString& id) const;
    ThemeEffectOrigin themeEffectOrigin(const QString& id) const;
    bool isThemeManagedEffect(const QString& id) const;
    bool takeEffectOwnership(const QString& id);
    void suppressThemeEffect(const QString& id);
    void unsuppressThemeEffect(const QString& id);
    void clearSuppressedThemeEffects();
    bool isThemeEffectSuppressed(const QString& id) const;
    void setEffectProtected(const QString& id, bool isProtected = true);
    bool isEffectProtected(const QString& id) const;
    bool reorderEffects(const QStringList& themeEffectOrder);
    quint64 effectTopologyVersion() const;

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

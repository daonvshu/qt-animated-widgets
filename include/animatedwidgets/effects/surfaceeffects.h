#pragma once

#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/style/glasspatch.h"

#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QVariant>
#include <QVector>

#include <functional>
#include <memory>
#include <type_traits>

class QWidget;

namespace animatedwidgets {

class GlassSurface;
class SurfaceEffectsBridge;
class SurfacePipeline;

// Public per-widget facade for configuring visual effects and glass backdrop without exposing SurfacePipeline internals.
class SurfaceEffects : public QObject {
    Q_OBJECT

public:
    ~SurfaceEffects() override;

    // Transfers ownership of an explicit effect instance; returns nullptr for protected built-in effect IDs.
    VisualEffect* add(std::unique_ptr<VisualEffect> effect);

    // Returns the existing instance after promoting it to explicit ownership, or creates a new explicit instance.
    // Returns nullptr when the effect ID is protected by the host widget (e.g. ShadowWidget's built-in drop shadow).
    // Explicit-owned effects are excluded from subsequent theme synchronization.
    template <typename T>
    T* add() {
        const QString id = T::staticEffectId();
        if (VisualEffect* existing = effect(id)) {
            if (auto* typed = qobject_cast<T*>(existing)) {
                if (!takeOwnership(id))
                    return nullptr;
                return typed;
            }
        }
        return qobject_cast<T*>(add(std::make_unique<T>()));
    }

    // Batches creation/ownership takeover and configuration so effectsChanged fires once.
    // The callback is not invoked if adding or taking ownership fails (for example, on a protected effect).
    template <typename T, typename Fn>
    T* add(Fn&& configure) {
        QPointer<T> result;
        runInBatch([&] {
            T* eff = add<T>();
            result = eff;
            if (eff)
                configure(*eff);
        });
        return result.data();
    }

    bool remove(const QString& id);

    template <typename T>
    bool remove() {
        return remove(T::staticEffectId());
    }

    // Removes all non-protected effects; host-protected effects (such as ShadowWidget's built-in drop shadow) are preserved.
    void clear();

    // Queries the currently mounted instance. Returned pointers are borrowed and become invalid if the effect
    // is removed, cleared, replaced, or removed by theme synchronization; do not mutate protected host effects directly.
    VisualEffect* effect(const QString& id) const;

    template <typename T>
    T* effect() const {
        return qobject_cast<T*>(effect(T::staticEffectId()));
    }

    bool has(const QString& id) const;

    template <typename T>
    bool has() const {
        return effect<T>() != nullptr;
    }

    // Returns borrowed pointers to all currently mounted effects in render order (including host-protected effects).
    QVector<VisualEffect*> all() const;
    bool hasActive() const;

    bool isEnabled(const QString& id) const;

    template <typename T>
    bool isEnabled() const {
        return isEnabled(T::staticEffectId());
    }

    // Records an enabled override without taking explicit ownership. Enabling a registered effect creates a
    // theme-managed instance using any previously stored deferred property overrides; disabling an unmounted
    // effect remains deferred. Ignored for suppressed or protected effect IDs.
    void setEnabled(const QString& id, bool enabled);

    template <typename T>
    void setEnabled(bool enabled) {
        setEnabled(T::staticEffectId(), enabled);
    }

    // Reads the live property when mounted, otherwise any stored deferred override, otherwise defaultValue.
    QVariant property(const QString& id, const QString& propertyName,
                      const QVariant& defaultValue = {}) const;

    template <typename T>
    QVariant property(const QString& propertyName, const QVariant& defaultValue = {}) const {
        return property(T::staticEffectId(), propertyName, defaultValue);
    }

    // Validates and stores a field-level override (applied immediately if mounted, or deferred until enabled).
    // Registered effects strictly enforce EffectRegistry schema validation; unregistered custom effects fall back
    // to QMetaProperty writes only when already mounted. Returns false on validation failure or protected IDs.
    bool setProperty(const QString& id, const QString& propertyName, const QVariant& value);

    template <typename T>
    bool setProperty(const QString& propertyName, const QVariant& value) {
        return setProperty(T::staticEffectId(), propertyName, value);
    }

    template <typename T, typename V,
              std::enable_if_t<!std::is_same_v<std::decay_t<V>, QVariant>, int> = 0>
    bool setProperty(const QString& propertyName, const V& value) {
        if constexpr (std::is_enum_v<std::decay_t<V>>)
            return setProperty(T::staticEffectId(), propertyName, QVariant(static_cast<int>(value)));
        else
            return setProperty(T::staticEffectId(), propertyName, QVariant::fromValue(value));
    }

    bool isThemeManaged(const QString& id) const;

    template <typename T>
    bool isThemeManaged() const {
        return isThemeManaged(T::staticEffectId());
    }

    // Promotes an already-mounted effect to explicit ownership so future theme updates skip it.
    // Returns false if no effect with id is mounted or if id is protected.
    bool takeOwnership(const QString& id);

    template <typename T>
    bool takeOwnership() {
        return takeOwnership(T::staticEffectId());
    }

    // Prevents themes from mounting or updating id and removes any currently mounted theme-managed instance.
    // Explicit-owned and protected instances are unaffected.
    void suppress(const QString& id);

    template <typename T>
    void suppress() {
        suppress(T::staticEffectId());
    }

    void unsuppress(const QString& id);

    template <typename T>
    void unsuppress() {
        unsuppress(T::staticEffectId());
    }

    bool isSuppressed(const QString& id) const;

    template <typename T>
    bool isSuppressed() const {
        return isSuppressed(T::staticEffectId());
    }

    // Clears field overrides and suppression for id, then resyncs from the active theme (or removes the
    // theme-managed instance when no theme is active). Explicit-owned instances are preserved.
    void resetOverride(const QString& id);

    template <typename T>
    void resetOverride() {
        resetOverride(T::staticEffectId());
    }

    // Clears all field overrides and suppressions across effects, resyncing from the active theme (or removing
    // all theme-managed instances when no theme is active). Explicit-owned instances are preserved.
    void resetOverrides();

    bool isGlassSupported() const;
    bool hasGlass() const;
    bool isGlassEnabled() const;
    void setGlassEnabled(bool enabled);

    GlassStyle glassStyle() const;

    // Replaces all glass fields as explicit overrides (blocking theme inheritance until clearGlassOverrides()).
    void setGlass(const GlassStyle& style);

    // Applies only the specified fields in patch; Inherit fields keep following the active theme, Clear reverts
    // to widget defaults, and TokenRef fields resolve immediately when a ThemeBinding is active (ignored on
    // hosts without theme resolution).
    void setGlass(const GlassPatch& patch);

    // Convenience callback overload:
    // - Invocable with GlassPatch&: records only assigned fields, including explicitly locking a field to its current value.
    // - Invocable with GlassStyle&: computes and applies only the diff relative to the current glassStyle().
    template <typename Fn,
              std::enable_if_t<!std::is_convertible_v<std::decay_t<Fn>, GlassStyle>
                                   && !std::is_convertible_v<std::decay_t<Fn>, GlassPatch>,
                               int> = 0>
    void setGlass(Fn&& edit) {
        if constexpr (std::is_invocable_v<Fn, GlassPatch&> && !std::is_invocable_v<Fn, GlassStyle&>) {
            GlassPatch patch;
            edit(patch);
            setGlass(patch);
        } else {
            const GlassStyle before = glassStyle();
            GlassStyle after = before;
            edit(after);
            applyGlassDiff(before, after);
        }
    }

    void clearGlassOverrides();

    GlassSurface* glassSurface(bool createIfMissing = true) const;
    QWidget* glassBackdropOwner() const;
    void setGlassBackdropOwner(QWidget* owner);
    void refreshGlassBackdrop();

signals:
    void effectsChanged();
    void updated();
    void glassChanged();

private:
    friend class SurfaceEffectsBridge;

    explicit SurfaceEffects(SurfacePipeline* pipeline, QObject* parent = nullptr);

    void runInBatch(const std::function<void()>& fn);
    void applyGlassDiff(const GlassStyle& before, const GlassStyle& after);

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

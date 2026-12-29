#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/styleprimitives.h"

#include <QColor>
#include <QMap>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <optional>

namespace animatedwidgets {

// Sparse explicit property overrides attached to a canonical StateSet.
struct StatePropertyBag {
    StateSet states;
    QVariantMap properties;

    bool isEmpty() const;

    void setProperty(const QString& name, const QVariant& value);
    void clearProperty(const QString& name);
    bool hasProperty(const QString& name) const;
    QVariant property(const QString& name) const;

    StatePropertyBag detachedCopy() const;

    bool operator==(const StatePropertyBag& other) const;
    bool operator!=(const StatePropertyBag& other) const;
};

// Pure-data sparse storage for a widget style rule keyed by (widgetType, role).
class WidgetStyleData {
public:
    WidgetStyleData() = default;
    explicit WidgetStyleData(const StyleTargetKey& target);

    const StyleTargetKey& target() const;
    void setTarget(const StyleTargetKey& target);
    bool isEmpty() const;

    void setProperty(const QString& name, const QVariant& value);
    void clearProperty(const QString& name);
    bool hasProperty(const QString& name) const;
    QVariant property(const QString& name) const;
    const QVariantMap& baseProperties() const;

    void setStateProperty(StateSet states, const QString& name, const QVariant& value);
    void clearStateProperty(StateSet states, const QString& name);
    bool hasStateProperty(StateSet states, const QString& name) const;
    QVariant stateProperty(StateSet states, const QString& name) const;
    const QMap<StateSet, StatePropertyBag>& stateProperties() const;

    void setEffect(const EffectStyleData& effect);
    void disableEffect(const QString& effectId);
    bool removeEffect(const QString& effectId);
    bool containsEffect(const QString& effectId) const;
    const EffectStyleData* findEffect(const QString& effectId) const;
    const QVector<EffectStyleData>& effects() const;

    void setRenderer(const RendererRef& renderer);
    void clearRenderer();
    bool hasRenderer() const;
    std::optional<RendererRef> renderer() const;

    WidgetStyleData detachedCopy() const;

    // Preserves explicit transparent colors as solid SurfaceFill while keeping invalid QColor diagnosable.
    static QVariant encodeFillColor(const QColor& color);

    bool operator==(const WidgetStyleData& other) const;
    bool operator!=(const WidgetStyleData& other) const;

private:
    StyleTargetKey m_target;
    QVariantMap m_baseProperties;
    QMap<StateSet, StatePropertyBag> m_stateProperties;
    QVector<EffectStyleData> m_effects;
    std::optional<RendererRef> m_renderer;
};

} // namespace animatedwidgets

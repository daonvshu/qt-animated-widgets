#include "animatedwidgets/theme/themebinding.h"

#include "animatedwidgets/theme/customstyles.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/widgetpropertybinding.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QEvent>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <cstring>
#include <utility>

namespace animatedwidgets {

namespace {

class SafeFlagGuard final {
public:
    SafeFlagGuard(ThemeBinding* binding, bool& flagRef)
        : m_binding(binding)
        , m_flag(flagRef)
        , m_previous(flagRef)
    {
        flagRef = true;
    }

    ~SafeFlagGuard() {
        if (m_binding)
            m_flag = m_previous;
    }

private:
    QPointer<ThemeBinding> m_binding;
    bool& m_flag;
    bool m_previous = false;
};

class DeferredExtensions final {
public:
    static QStringList filter(ResolvedStyleV2& style, const ThemeCodecContext& catalog) {
        QStringList unavailable;
        const auto renderer = style.renderer;
        if (renderer && renderer->isDeferred() && catalog.rendererFamily(renderer->rendererId()).isEmpty()) {
            unavailable.append(renderer->rendererId());
            style.renderer.reset();
        }
        for (const auto& effect : style.effects) {
            if (!effect.deferred || !effect.isEnabled() || catalog.effectSchemas().contains(effect.effectId))
                continue;
            const int index = style.indexOfResolvedEffect(effect.effectId);
            if (index >= 0)
                style.resolvedEffects.removeAt(index);
            unavailable.append(effect.effectId);
        }
        return unavailable;
    }
};

class ScopeHashUtils final {
public:
    static quint64 mix(quint64 seed, quint64 value) {
        seed ^= value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
        return seed;
    }
};

} // namespace

bool ThemeWidgetDefaults::operator==(const ThemeWidgetDefaults& other) const {
    return style == other.style && glass == other.glass && shadow == other.shadow;
}

bool ThemeWidgetDefaults::operator!=(const ThemeWidgetDefaults& other) const {
    return !(*this == other);
}

GlassStyle::Fields GlassFieldOverrides::allFields() {
    return GlassStyle::Fields(GlassStyle::Field::Enabled)
        | GlassStyle::Field::BlurRadius
        | GlassStyle::Field::DownsampleRatio
        | GlassStyle::Field::Tint
        | GlassStyle::Field::Saturation
        | GlassStyle::Field::Brightness
        | GlassStyle::Field::HueDegrees
        | GlassStyle::Field::EdgeHighlight
        | GlassStyle::Field::EdgeHighlightColor
        | GlassStyle::Field::Realtime
        | GlassStyle::Field::BlurAlgorithm
        | GlassStyle::Field::BlurOutput;
}

bool GlassFieldOverrides::isEmpty() const {
    return overriddenFields == GlassStyle::Fields(GlassStyle::Field::None);
}

void GlassFieldOverrides::clear() {
    values = GlassStyle{};
    overriddenFields = GlassStyle::Field::None;
}

void GlassFieldOverrides::replaceAll(const GlassStyle& style) {
    values = style.sanitized();
    overriddenFields = allFields();
}

void GlassFieldOverrides::mergeFrom(const GlassStyle& style, GlassStyle::Fields fields) {
    const GlassStyle sanitized = style.sanitized();
    if (fields.testFlag(GlassStyle::Field::Enabled))
        values.enabled = sanitized.enabled;
    if (fields.testFlag(GlassStyle::Field::BlurRadius))
        values.blurRadius = sanitized.blurRadius;
    if (fields.testFlag(GlassStyle::Field::DownsampleRatio))
        values.downsampleRatio = sanitized.downsampleRatio;
    if (fields.testFlag(GlassStyle::Field::Tint))
        values.tint = sanitized.tint;
    if (fields.testFlag(GlassStyle::Field::Saturation))
        values.saturation = sanitized.saturation;
    if (fields.testFlag(GlassStyle::Field::Brightness))
        values.brightness = sanitized.brightness;
    if (fields.testFlag(GlassStyle::Field::HueDegrees))
        values.hueDegrees = sanitized.hueDegrees;
    if (fields.testFlag(GlassStyle::Field::EdgeHighlight))
        values.edgeHighlight = sanitized.edgeHighlight;
    if (fields.testFlag(GlassStyle::Field::EdgeHighlightColor))
        values.edgeHighlightColor = sanitized.edgeHighlightColor;
    if (fields.testFlag(GlassStyle::Field::Realtime))
        values.realtime = sanitized.realtime;
    if (fields.testFlag(GlassStyle::Field::BlurAlgorithm))
        values.blurAlgorithm = sanitized.blurAlgorithm;
    if (fields.testFlag(GlassStyle::Field::BlurOutput))
        values.blurOutput = sanitized.blurOutput;
    overriddenFields |= fields;
}

void GlassFieldOverrides::clearFields(GlassStyle::Fields fields) {
    overriddenFields &= ~fields;
}

ResolvedGlass GlassFieldOverrides::applyTo(ResolvedGlass base) const {
    if (isEmpty())
        return base;
    if (overriddenFields.testFlag(GlassStyle::Field::Enabled))
        base.enabled = values.enabled;
    if (overriddenFields.testFlag(GlassStyle::Field::BlurRadius))
        base.blurRadius = values.blurRadius;
    if (overriddenFields.testFlag(GlassStyle::Field::DownsampleRatio))
        base.downsampleRatio = values.downsampleRatio;
    if (overriddenFields.testFlag(GlassStyle::Field::Tint))
        base.tint = values.tint;
    if (overriddenFields.testFlag(GlassStyle::Field::Saturation))
        base.saturation = values.saturation;
    if (overriddenFields.testFlag(GlassStyle::Field::Brightness))
        base.brightness = values.brightness;
    if (overriddenFields.testFlag(GlassStyle::Field::HueDegrees))
        base.hueDegrees = values.hueDegrees;
    if (overriddenFields.testFlag(GlassStyle::Field::EdgeHighlight))
        base.edgeHighlight = values.edgeHighlight;
    if (overriddenFields.testFlag(GlassStyle::Field::EdgeHighlightColor))
        base.edgeHighlightColor = values.edgeHighlightColor;
    if (overriddenFields.testFlag(GlassStyle::Field::Realtime))
        base.realtime = values.realtime;
    if (overriddenFields.testFlag(GlassStyle::Field::BlurAlgorithm))
        base.blurAlgorithm = values.blurAlgorithm;
    if (overriddenFields.testFlag(GlassStyle::Field::BlurOutput))
        base.blurOutput = values.blurOutput;
    return base;
}

bool GlassFieldOverrides::operator==(const GlassFieldOverrides& other) const {
    return overriddenFields == other.overriddenFields && values == other.values;
}

bool GlassFieldOverrides::operator!=(const GlassFieldOverrides& other) const {
    return !(*this == other);
}

bool ShadowFieldOverrides::isEmpty() const {
    return !visible.has_value() && !color.has_value() && !blurRadius.has_value()
        && !offset.has_value() && !edges.has_value();
}

void ShadowFieldOverrides::clear() {
    *this = {};
}

ResolvedShadowV2 ShadowFieldOverrides::applyTo(ResolvedShadowV2 base) const {
    if (visible.has_value())
        base.visible = *visible;
    if (color.has_value())
        base.color = *color;
    if (blurRadius.has_value())
        base.blurRadius = qMax<qreal>(0.0, *blurRadius);
    if (offset.has_value())
        base.offset = *offset;
    if (edges.has_value())
        base.edges = *edges;
    return base;
}

bool ShadowFieldOverrides::operator==(const ShadowFieldOverrides& other) const {
    return visible == other.visible && color == other.color && blurRadius == other.blurRadius
        && offset == other.offset && edges == other.edges;
}

bool ShadowFieldOverrides::operator!=(const ShadowFieldOverrides& other) const {
    return !(*this == other);
}

ThemeBinding::ThemeBinding(QWidget* widget, WidgetThemeSpec spec, IThemeStyleAdapter* adapter,
                           ThemeContext* explicitContext)
    : QObject(widget)
    , m_widget(widget)
    , m_adapter(adapter)
    , m_explicitManager(explicitContext ? &explicitContext->themeManager() : nullptr)
    , m_spec(std::move(spec))
    , m_nativeTypes(m_spec.typeChain)
{
    if (!m_adapter) {
        m_propertyBinding = QSharedPointer<WidgetPropertyBinding>::create();
        m_adapter = m_propertyBinding.data();
    }
    if (m_adapter)
        m_defaults = m_adapter->captureThemeDefaults();

    setProperty("_aw_themeBinding", QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(this)));

    if (m_widget)
        m_widget->installEventFilter(this);

    refreshContextBinding();

    const ScopeSnapshot snapshot = captureScopeSnapshot();
    if (adapter && m_widget && QString::fromUtf8(m_widget->metaObject()->className()).startsWith(QStringLiteral("animatedwidgets::"))) {
        m_observedMeta = m_widget->metaObject();
        m_propertyContext = snapshot.context;
        m_catalogRevision = snapshot.context->codecContext().revision();
    }
    if (snapshot.effectiveTheme || snapshot.hasActiveScopePatches) {
        m_localDirty = true;
        if (adapter && m_widget && m_widget->isVisible())
            syncNow(true);
    } else {
        m_appliedGlobalRevision = m_boundManager ? m_boundManager->revision() : 0;
        m_appliedScopeHash = snapshot.scopeHash;
        m_appliedContext = snapshot.context;
        m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
        m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
        m_appliedPipelineTopologyVersion = m_adapter ? m_adapter->pipelineTopologyVersion() : 0;
        m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
        m_localDirty = false;
    }
}

ThemeBinding::~ThemeBinding() {
    setProperty("_aw_themeBinding", QVariant());
    if (m_anchorWidget)
        m_anchorWidget->removeEventFilter(this);
    anchoredBindings().remove(this);
    if (m_anchorDestroyedConnection)
        disconnect(m_anchorDestroyedConnection);
    if (m_boundManager)
        m_boundManager->unregisterBinding(this);
}

QSet<ThemeBinding*>& ThemeBinding::anchoredBindings() {
    static QSet<ThemeBinding*> registry;
    return registry;
}

QVector<ThemeBinding*> ThemeBinding::collectSubtreeBindings(QWidget* root) {
    QVector<ThemeBinding*> result;
    if (!root)
        return result;

    QSet<ThemeBinding*> seen;
    const QList<QObject*> objects = root->findChildren<QObject*>();
    result.reserve(objects.size() + anchoredBindings().size());
    for (QObject* obj : objects) {
        if (!obj)
            continue;
        ThemeBinding* binding = qobject_cast<ThemeBinding*>(obj);
        if (!binding && std::strcmp(obj->metaObject()->className(), "animatedwidgets::ThemeBinding") == 0) {
            const QVariant prop = obj->property("_aw_themeBinding");
            if (prop.isValid())
                binding = reinterpret_cast<ThemeBinding*>(prop.value<quintptr>());
        }
        if (binding && !seen.contains(binding)) {
            seen.insert(binding);
            result.append(binding);
        }
    }
    for (ThemeBinding* binding : anchoredBindings()) {
        if (binding && !seen.contains(binding) && binding->isInSubtree(root)) {
            seen.insert(binding);
            result.append(binding);
        }
    }
    return result;
}

ThemeBinding* ThemeBinding::attach(QWidget* widget, const QStringList& properties, ThemeContext* context,
                                   QString* error) {
    return attach(widget, QString(), properties, context, error);
}

ThemeBinding* ThemeBinding::attach(QWidget* widget, const QString& id, const QStringList& properties,
                                   ThemeContext* context, QString* error) {
    if (!widget) {
        if (error)
            *error = QStringLiteral("A widget is required");
        return nullptr;
    }
    QPointer<ThemeBinding> binding = find(widget);
    if (binding && (binding->m_initializingProperties || binding->m_inSync || binding->m_applying)) {
        if (error)
            *error = QStringLiteral("Cannot attach properties during theme initialization or synchronization");
        return nullptr;
    }
    const bool created = !binding;
    if (created) {
        WidgetThemeSpec spec;
        spec.supportedStates = StateSet::fromKey(QStringLiteral("hover:pressed:focus:checked:disabled"));
        spec.derivableProperties.clear();
        binding = new ThemeBinding(widget, spec, nullptr, context);
    }
    ThemeContext* target = context ? context : binding->context();
    const QString className = QString::fromUtf8(widget->metaObject()->className());
    const QString styleId = id.trimmed();
    const auto* known = target->codecContext().widget(styleId);
    const QString registeredId = target->codecContext().widgetId(className);
    if (!id.isEmpty() && (styleId.isEmpty() || (known && known->className != className)
                          || (!registeredId.isEmpty() && registeredId != styleId))) {
        if (error)
            *error = QStringLiteral("Conflicting widget style ID '%1'").arg(id);
        if (created)
            delete binding.data();
        return nullptr;
    }
    WidgetStyleSchema schema;
    if (!WidgetPropertyBinding::describe(*widget->metaObject(), properties, target->codecContext(), schema, error)) {
        if (created)
            delete binding.data();
        return nullptr;
    }
    binding->m_explicitStyleId = styleId;
    binding->m_explicitProperties = properties;
    binding->m_observedMeta = nullptr;
    if (context)
        binding->setExplicitContext(context);
    if (!binding)
        return nullptr;
    if (!binding->refreshPropertyBinding(binding->context(), error)) {
        if (created && binding)
            delete binding.data();
        return nullptr;
    }
    binding->markLocalDirty();
    ThemeCommitDiagnostic diagnostic;
    if (binding->syncNow(true, &diagnostic) == SyncOutcome::Failed && error)
        *error = diagnostic.reason;
    return binding.data();
}

bool ThemeBinding::refreshPropertyBinding(ThemeContext* context, QString* error) {
    const auto* meta = m_widget->metaObject();
    const auto& catalog = context->codecContext();
    const auto revision = catalog.revision();
    if (m_observedMeta == meta && m_propertyContext == context && m_catalogRevision == revision)
        return true;

    const QString className = QString::fromUtf8(meta->className());
    const bool native = className.startsWith(QStringLiteral("animatedwidgets::"))
        && meta->indexOfClassInfo("AW.StyleProperties") < 0 && meta->indexOfClassInfo("AW.StyleName") < 0;
    if (m_propertyBinding || !native || !m_explicitProperties.isEmpty() || !m_explicitStyleId.isEmpty()
        || !catalog.widgetId(className).isEmpty()) {
        if (!m_propertyBinding)
            m_propertyBinding = QSharedPointer<WidgetPropertyBinding>::create();
        QPointer<ThemeBinding> guard(this);
        QPointer<ThemeManager> manager(&context->themeManager());
        const auto properties = m_propertyBinding;
        SafeFlagGuard initializingGuard(this, m_initializingProperties);
        properties->explicitId = m_explicitStyleId;
        if (!properties->initialize(m_widget, catalog, m_explicitProperties, m_nativeTypes, error) || !guard)
            return false;
        // Property getters and restoration setters can change or destroy the active context.
        if (!manager || manager != m_boundManager || revision != manager->context().codecContext().revision()) {
            m_observedMeta = nullptr;
            if (error)
                *error = QStringLiteral("Theme context changed during property initialization");
            return false;
        }
        m_spec.typeChain = properties->types;
        m_forceFullSyncNextPass = true;
        if (properties->stateful() && !m_stateSignalsConnected) {
            if (auto* button = qobject_cast<QAbstractButton*>(m_widget.data())) {
                connect(button, &QAbstractButton::toggled, this, &ThemeBinding::refreshPropertyStates);
                connect(button, &QAbstractButton::pressed, this, &ThemeBinding::refreshPropertyStates);
                connect(button, &QAbstractButton::released, this, &ThemeBinding::refreshPropertyStates);
            }
            m_stateSignalsConnected = true;
        }
    }
    m_observedMeta = meta;
    m_propertyContext = context;
    m_catalogRevision = revision;
    return true;
}

void ThemeBinding::refreshPropertyStates() {
    if (m_initializingProperties || m_applying || m_inSync || !m_widget || !m_propertyBinding || !m_propertyBinding->stateful() || !m_hasAppliedStyle)
        return;
    if (isDirty()) {
        m_forceFullSyncNextPass = true;
        syncNow(true);
        return;
    }
    QPointer<ThemeBinding> guard(this);
    const auto properties = m_propertyBinding;
    {
        SafeFlagGuard syncGuard(this, m_inSync);
        SafeFlagGuard applyGuard(this, m_applying);
        QString error;
        properties->apply(this, m_lastAppliedStyle, &error);
    }
    if (guard && (m_resyncRequested || isDirty()))
        syncNow(true);
}

bool ThemeBinding::setPropertyOverride(const QString& name, const QVariant& value, QString* error) {
    if (m_initializingProperties || m_inSync || m_applying) {
        if (error)
            *error = QStringLiteral("Cannot override properties during theme initialization or synchronization");
        return false;
    }
    if (!m_widget || !refreshPropertyBinding(context(), error) || !m_propertyBinding
        || !m_propertyBinding->validateValue(name, value, error))
        return false;
    m_propertyBinding->release(name);
    const auto outcome = editExplicitOverrides([&](WidgetStyleData& overrides) {
        overrides.setProperty(name, value);
    }, true);
    return outcome != SyncOutcome::Destroyed && outcome != SyncOutcome::Failed;
}

void ThemeBinding::clearPropertyOverride(const QString& name) {
    if (m_propertyBinding)
        m_propertyBinding->release(name);
    editExplicitOverrides([&](WidgetStyleData& overrides) { overrides.clearProperty(name); }, true);
}

bool ThemeBinding::hasManagedProperties() const {
    return m_propertyBinding && !m_propertyBinding->empty();
}

QWidget* ThemeBinding::widget() const {
    return m_widget;
}

ThemeContext* ThemeBinding::context() const {
    if (m_boundManager)
        return &m_boundManager->context();
    return captureScopeSnapshot().context;
}

ThemeContext* ThemeBinding::explicitContext() const {
    return m_explicitManager ? &m_explicitManager->context() : nullptr;
}

void ThemeBinding::setExplicitContext(ThemeContext* context) {
    ThemeManager* nextManager = context ? &context->themeManager() : nullptr;
    if (m_explicitManager.data() == nextManager)
        return;

    m_explicitManager = nextManager;
    markLocalDirty();
    refreshContextBinding();
    if (m_widget && m_widget->isVisible()) {
        if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
            scheduleDeferredGlassRefresh();
    }
}

QWidget* ThemeBinding::anchorWidget() const {
    return m_anchorWidget;
}

void ThemeBinding::setAnchorWidget(QWidget* anchor) {
    if (m_anchorWidget.data() == anchor)
        return;

    if (m_anchorWidget)
        m_anchorWidget->removeEventFilter(this);
    if (m_anchorDestroyedConnection)
        disconnect(m_anchorDestroyedConnection);

    m_anchorWidget = anchor;
    if (m_anchorWidget) {
        anchoredBindings().insert(this);
        m_anchorWidget->installEventFilter(this);
        m_anchorDestroyedConnection = connect(m_anchorWidget, &QObject::destroyed, this, [this] {
            m_anchorWidget.clear();
            anchoredBindings().remove(this);
            markLocalDirty();
            refreshContextBinding();
            if (m_widget && m_widget->isVisible()) {
                if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                    scheduleDeferredGlassRefresh();
            }
        });
    } else {
        anchoredBindings().remove(this);
    }

    markLocalDirty();
    refreshContextBinding();
}

const WidgetThemeSpec& ThemeBinding::widgetSpec() const {
    return m_spec;
}

void ThemeBinding::setAutoDerivation(const AutoDerivationConfig& config) {
    if (m_spec.autoDerivation == config)
        return;

    m_spec.autoDerivation = config;
    ++m_mutationCounter;
    markLocalDirty();
    if (m_hasAppliedStyle || hasAppliedResolvedSnapshot()) {
        // Refresh derived fills even when unthemed if an earlier restore wrote resolved defaults (D-054).
        m_explicitRestoreRequested = true;
        (void)syncNow(true);
    }
}

void ThemeBinding::setDerivableProperties(const QStringList& properties) {
    if (m_spec.derivableProperties == properties)
        return;

    m_spec.derivableProperties = properties;
    ++m_mutationCounter;
    markLocalDirty();
    if (m_hasAppliedStyle || hasAppliedResolvedSnapshot()) {
        m_explicitRestoreRequested = true;
        (void)syncNow(true);
    }
}

QString ThemeBinding::selectorString() const {
    const QString primary = m_spec.typeChain.isEmpty() ? QString() : m_spec.typeChain.first();
    if (m_role.isEmpty())
        return primary;
    return primary.isEmpty() ? m_role : (primary + QLatin1Char('.') + m_role);
}

QString ThemeBinding::role() const {
    return m_role;
}

void ThemeBinding::setRole(const QString& role) {
    const QString normalized = role.trimmed();
    if (m_role == normalized)
        return;
    m_role = normalized;
    markLocalDirty();
    if (m_widget && m_widget->isVisible()) {
        if (syncNow(false) == SyncOutcome::Applied && hasActiveGlass())
            scheduleDeferredGlassRefresh();
    }
}

const ThemeWidgetDefaults& ThemeBinding::defaults() const {
    return m_defaults;
}

void ThemeBinding::setDefaults(const ThemeWidgetDefaults& defaults) {
    if (m_defaults == defaults)
        return;
    m_defaults = defaults;
    markLocalDirty();
}

void ThemeBinding::setDefaultGlass(const ResolvedGlass& glass) {
    if (m_defaults.glass == glass)
        return;
    m_defaults.glass = glass;
    markLocalDirty();
}

const ResolvedStyleV2& ThemeBinding::lastAppliedStyle() const {
    return m_lastAppliedStyle;
}

StyleResolveInputV2 ThemeBinding::resolveInput(const ThemeSnapshotPtr& globalTheme, const QVector<ScopeLayerV2>& scopes,
                                               ThemeContext* ctx) const {
    StyleResolveInputV2 input;
    input.typeChain = m_spec.typeChain;
    input.role = m_role;
    input.defaults = m_defaults.style;
    input.semanticBindings = m_spec.semanticBindings;
    input.propertyFallbacks = m_spec.propertyFallbacks;
    input.derivableProperties = m_spec.derivableProperties;
    input.stateProperties = m_spec.stateProperties;
    input.supportedStates = m_spec.supportedStates;
    input.globalTheme = globalTheme;
    input.scopes = scopes;
    input.instanceOverrides = effectiveInstanceOverrides();
    input.autoDerivation = m_spec.autoDerivation;
    input.effectSchemas = ctx ? &ctx->effectSchemas() : nullptr;
    input.defaultGlass = m_defaults.glass;
    input.defaultShadow = m_defaults.shadow;
    input.handlesShadowBuiltIn = m_spec.handlesShadowBuiltIn;
    return input;
}

StyleResolveTrace ThemeBinding::inspectStyle(StateSet states) const {
    auto input = resolveInput(m_appliedGlobalSnapshot, m_appliedScopeLayers, context());
    input.collectTrace = true;
    if (!states.isEmpty())
        input.requestedStates.append(states);
    return StyleResolverV2::resolve(input).trace;
}

ResolvedStyleV2 ThemeBinding::resolveStyleForCurrentOverrides() const {
    auto* ctx = context();
    const auto input = resolveInput(m_appliedGlobalSnapshot, m_appliedScopeLayers, ctx);
    StyleResolveResultV2 resolved = StyleResolverV2::resolve(input);
    if (!m_explicitGlassOverrides.isEmpty())
        resolved.style.glass = m_explicitGlassOverrides.applyTo(resolved.style.glass);
    if (!m_explicitShadowOverrides.isEmpty())
        resolved.style.shadow = m_explicitShadowOverrides.applyTo(resolved.style.shadow);
    if (ctx)
        DeferredExtensions::filter(resolved.style, ctx->codecContext());
    return resolved.style;
}

bool ThemeBinding::hasAppliedStyle() const {
    return m_hasAppliedStyle;
}

const WidgetStyleData& ThemeBinding::explicitOverrides() const {
    return m_explicitOverrides;
}

ThemeBinding::SyncOutcome ThemeBinding::editExplicitOverrides(
    const std::function<void(WidgetStyleData&)>& editor,
    bool syncImmediately) {
    if (!editor)
        return SyncOutcome::Unchanged;

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    editor(m_explicitOverrides);
    if (!selfGuard || !widgetGuard)
        return SyncOutcome::Destroyed;

    m_explicitModifiedSinceSync = true;
    markLocalDirty();
    if (!syncImmediately)
        return SyncOutcome::Deferred;

    // Immediate override edits and clears always resolve and restore even when unthemed (D-003).
    m_explicitRestoreRequested = true;
    const SyncOutcome outcome = syncNow(true);
    if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
        scheduleDeferredGlassRefresh();
    return outcome;
}

const WidgetStyleData& ThemeBinding::hostManagedProperties() const {
    return m_hostManagedProperties;
}

ThemeBinding::SyncOutcome ThemeBinding::setHostManagedProperties(
    const WidgetStyleData& properties, bool syncImmediately) {
    if (m_hostManagedProperties == properties) {
        if (!syncImmediately || (!m_localDirty && hasAppliedResolvedSnapshot()))
            return SyncOutcome::Unchanged;
    }

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    m_hostManagedProperties = properties.detachedCopy();
    m_explicitRestoreRequested = true;
    markLocalDirty();
    if (!syncImmediately)
        return SyncOutcome::Deferred;

    const SyncOutcome outcome = syncNow(true);
    if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
        scheduleDeferredGlassRefresh();
    return outcome;
}

ThemeBinding::SyncOutcome ThemeBinding::editHostManagedProperties(
    const std::function<void(WidgetStyleData&)>& editor, bool syncImmediately) {
    if (!editor)
        return SyncOutcome::Unchanged;

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    WidgetStyleData next = m_hostManagedProperties.detachedCopy();
    editor(next);
    if (!selfGuard || !widgetGuard)
        return SyncOutcome::Destroyed;

    return setHostManagedProperties(next, syncImmediately);
}

ThemeBinding::SyncOutcome ThemeBinding::clearHostManagedProperties(bool syncImmediately) {
    if (m_hostManagedProperties.isEmpty())
        return SyncOutcome::Unchanged;
    return setHostManagedProperties(WidgetStyleData{}, syncImmediately);
}

const GlassFieldOverrides& ThemeBinding::explicitGlassOverrides() const {
    return m_explicitGlassOverrides;
}

ThemeBinding::SyncOutcome ThemeBinding::editExplicitGlassOverrides(
    const std::function<void(GlassFieldOverrides&)>& editor,
    bool syncImmediately) {
    if (!editor)
        return SyncOutcome::Unchanged;

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    editor(m_explicitGlassOverrides);
    if (!selfGuard || !widgetGuard)
        return SyncOutcome::Destroyed;

    m_explicitModifiedSinceSync = true;
    markLocalDirty();
    if (!syncImmediately)
        return SyncOutcome::Deferred;

    m_explicitRestoreRequested = true;
    const SyncOutcome outcome = syncNow(true);
    if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
        scheduleDeferredGlassRefresh();
    return outcome;
}

const ShadowFieldOverrides& ThemeBinding::explicitShadowOverrides() const {
    return m_explicitShadowOverrides;
}

ThemeBinding::SyncOutcome ThemeBinding::editExplicitShadowOverrides(
    const std::function<void(ShadowFieldOverrides&)>& editor,
    bool syncImmediately) {
    if (!editor)
        return SyncOutcome::Unchanged;

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    editor(m_explicitShadowOverrides);
    if (!selfGuard || !widgetGuard)
        return SyncOutcome::Destroyed;

    m_explicitModifiedSinceSync = true;
    markLocalDirty();
    if (!syncImmediately)
        return SyncOutcome::Deferred;

    m_explicitRestoreRequested = true;
    const SyncOutcome outcome = syncNow(true);
    if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
        scheduleDeferredGlassRefresh();
    return outcome;
}

void ThemeBinding::resetExplicitOverrides() {
    if (!hasAnyExplicitOverrides() && !hasManagedProperties())
        return;
    if (m_propertyBinding)
        m_propertyBinding->resetOverrides();

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    m_explicitOverrides = WidgetStyleData{};
    m_explicitGlassOverrides.clear();
    m_explicitShadowOverrides.clear();
    m_explicitModifiedSinceSync = true;
    m_explicitRestoreRequested = true;
    markLocalDirty();

    const SyncOutcome outcome = syncNow(true);
    if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
        scheduleDeferredGlassRefresh();
}

bool ThemeBinding::hasAnyExplicitOverrides() const {
    return (m_propertyBinding && m_propertyBinding->hasOverrides()) || !m_explicitOverrides.isEmpty() || !m_explicitGlassOverrides.isEmpty()
        || !m_explicitShadowOverrides.isEmpty();
}

bool ThemeBinding::hasAnyEffectiveOverrides() const {
    return hasAnyExplicitOverrides() || !m_hostManagedProperties.isEmpty();
}

WidgetStyleData ThemeBinding::effectiveInstanceOverrides() const {
    if (m_hostManagedProperties.isEmpty())
        return m_explicitOverrides;
    if (m_explicitOverrides.isEmpty())
        return m_hostManagedProperties;

    // Host-managed properties apply above theme/scope rules for internal child widgets,
    // while direct user overrides on the child widget still take highest precedence.
    WidgetStyleData merged = m_hostManagedProperties.detachedCopy();
    for (auto it = m_explicitOverrides.baseProperties().constBegin();
         it != m_explicitOverrides.baseProperties().constEnd(); ++it) {
        merged.setProperty(it.key(), it.value());
    }
    for (auto it = m_explicitOverrides.stateProperties().constBegin();
         it != m_explicitOverrides.stateProperties().constEnd(); ++it) {
        for (auto propIt = it.value().properties.constBegin();
             propIt != it.value().properties.constEnd(); ++propIt) {
            merged.setStateProperty(it.key(), propIt.key(), propIt.value());
        }
    }
    for (const EffectStyleData& fx : m_explicitOverrides.effects())
        merged.setEffect(fx);
    if (m_explicitOverrides.hasRenderer())
        merged.setRenderer(*m_explicitOverrides.renderer());
    return merged;
}

bool ThemeBinding::hasAppliedResolvedSnapshot() const {
    return m_lastAppliedStyle.statePlan != nullptr
        || !m_lastAppliedStyle.baseProperties.isEmpty()
        || !m_lastAppliedStyle.states.isEmpty();
}

bool ThemeBinding::isApplying() const {
    return m_applying;
}

bool ThemeBinding::isDirty() const {
    if (!m_widget)
        return false;
    if (m_localDirty || m_explicitRestoreRequested)
        return true;

    const ScopeSnapshot snapshot = captureScopeSnapshot();
    if (!snapshot.context)
        return false;
    if (!m_boundManager || &m_boundManager->context() != snapshot.context)
        return true;
    if (snapshot.context != m_appliedContext || m_observedMeta != m_widget->metaObject()
        || m_catalogRevision != snapshot.context->codecContext().revision())
        return true;
    if (snapshot.rendererRegistryRevision != m_appliedRendererRegistryRevision)
        return true;
    if (snapshot.effectRegistryRevision != m_appliedEffectRegistryRevision)
        return true;
    if (m_adapter && m_adapter->pipelineTopologyVersion() != m_appliedPipelineTopologyVersion)
        return true;
    if (snapshot.scopeHash != m_appliedScopeHash)
        return true;
    if (snapshot.dependsOnGlobalTheme != m_appliedDependsOnGlobal)
        return true;

    if (snapshot.dependsOnGlobalTheme
        && snapshot.context->themeManager().revision() != m_appliedGlobalRevision) {
        return true;
    }

    return false;
}

bool ThemeBinding::isFailedForCurrentTarget() const {
    return m_failedForCurrentTarget;
}

bool ThemeBinding::isInSubtree(const QWidget* ancestor) const {
    if (!ancestor || !m_widget)
        return false;
    for (const QWidget* cursor = m_widget; cursor; cursor = cursor->parentWidget()) {
        if (cursor == ancestor)
            return true;
    }
    for (const QWidget* cursor = m_anchorWidget; cursor; cursor = cursor->parentWidget()) {
        if (cursor == ancestor)
            return true;
    }
    return false;
}

bool ThemeBinding::hasActiveGlass() const {
    return m_adapter && m_adapter->hasActiveGlass();
}

void ThemeBinding::scheduleDeferredGlassRefresh() {
    if (!m_widget || !m_adapter || !m_widget->isVisible() || !m_adapter->hasActiveGlass())
        return;

    const QPointer<QWidget> widgetGuard(m_widget);
    const ThemeContext* expectedContext = m_appliedContext;
    const quint64 expectedGlobalRev = m_appliedGlobalRevision;
    const quint64 expectedScopeHash = m_appliedScopeHash;
    const quint64 expectedGeneration = ++m_glassRefreshGeneration;

    QTimer::singleShot(0, this, [=] {
        if (!widgetGuard || !m_adapter)
            return;
        if (m_glassRefreshGeneration != expectedGeneration)
            return;
        if (!widgetGuard->isVisible() || !m_adapter->hasActiveGlass())
            return;

        const ScopeSnapshot live = captureScopeSnapshot();
        if (live.context != expectedContext || live.scopeHash != expectedScopeHash)
            return;
        if (live.dependsOnGlobalTheme && live.context
            && live.context->themeManager().revision() != expectedGlobalRev) {
            return;
        }
        m_adapter->refreshGlassBackdrop();
    });
}

void ThemeBinding::markLocalDirty() {
    m_localDirty = true;
    m_failedForCurrentTarget = false;
    ++m_mutationCounter;
    if (m_inSync)
        m_resyncRequested = true;
}

void ThemeBinding::markEffectsDirty() {
    m_effectsDirty = true;
    markLocalDirty();
}

void ThemeBinding::clearFailureState() {
    m_failedForCurrentTarget = false;
}

void ThemeBinding::refreshContextBinding() {
    const ScopeSnapshot snapshot = captureScopeSnapshot();
    rebindManager(snapshot.context);
}

void ThemeBinding::handleContextDestroyed(ThemeContext* dyingContext) {
    if (m_explicitManager && &m_explicitManager->context() == dyingContext)
        m_explicitManager.clear();
    if (m_boundManager && &m_boundManager->context() == dyingContext)
        m_boundManager.clear();
    if (m_propertyContext == dyingContext)
        m_propertyContext = nullptr;
    if (m_appliedContext == dyingContext)
        m_appliedContext = nullptr;

    markLocalDirty();
    if (!QCoreApplication::closingDown() && m_widget)
        refreshContextBinding();
}

void ThemeBinding::syncAuxiliaryState() {
    if (!m_widget || !m_adapter)
        return;
    m_adapter->syncAuxiliaryState();
}

ThemeBinding* ThemeBinding::find(QWidget* widget) {
    if (!widget)
        return nullptr;
    return widget->findChild<ThemeBinding*>(QString(), Qt::FindDirectChildrenOnly);
}

ThemeBinding::SyncOutcome ThemeBinding::ensureCurrentOutcome(bool immediate) {
    if (!m_widget || !m_adapter)
        return SyncOutcome::Destroyed;

    if (m_inSync)
        return SyncOutcome::Deferred;

    refreshContextBinding();
    m_failedForCurrentTarget = false;
    if (!isDirty()) {
        QPointer<ThemeBinding> selfGuard(this);
        QPointer<QWidget> widgetGuard(m_widget);
        m_adapter->syncAuxiliaryState();
        return (selfGuard && widgetGuard) ? SyncOutcome::Unchanged : SyncOutcome::Destroyed;
    }

    return syncNow(immediate);
}

ThemeBinding::SyncOutcome ThemeBinding::ensureCurrentOutcome(QWidget* widget, QWidget* anchor, bool immediate) {
    ThemeBinding* binding = find(widget);
    if (!binding)
        return SyncOutcome::Unchanged;
    if (anchor)
        binding->setAnchorWidget(anchor);
    return binding->ensureCurrentOutcome(immediate);
}

bool ThemeBinding::ensureCurrent(bool immediate) {
    const SyncOutcome outcome = ensureCurrentOutcome(immediate);
    return outcome != SyncOutcome::Failed && outcome != SyncOutcome::Destroyed;
}

bool ThemeBinding::ensureCurrent(QWidget* widget, QWidget* anchor, bool immediate) {
    const SyncOutcome outcome = ensureCurrentOutcome(widget, anchor, immediate);
    return outcome != SyncOutcome::Failed && outcome != SyncOutcome::Destroyed;
}

ThemeBinding::SyncOutcome ThemeBinding::syncNow(bool immediate, ThemeCommitDiagnostic* diagnosticOut) {
    if (!m_widget || !m_adapter)
        return SyncOutcome::Destroyed;

    if (m_inSync || m_initializingProperties) {
        m_resyncRequested = true;
        return SyncOutcome::Deferred;
    }

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    SafeFlagGuard syncGuard(this, m_inSync);

    bool anyApplied = false;
    constexpr int kMaxResyncPasses = 4;

    for (int pass = 0; pass < kMaxResyncPasses; ++pass) {
        m_resyncRequested = false;

        const quint64 preMutation = m_mutationCounter;
        const ScopeSnapshot snapshot = captureScopeSnapshot();
        rebindManager(snapshot.context);

        const QPointer<ThemeManager> contextGuard = m_boundManager;
        const auto catalogRevision = snapshot.context->codecContext().revision();
        const auto contextChanged = [&] {
            return !contextGuard || contextGuard != m_boundManager
                || contextGuard->context().codecContext().revision() != catalogRevision;
        };
        QString propertyError;
        const bool initialized = refreshPropertyBinding(snapshot.context, &propertyError);
        if (!selfGuard || !widgetGuard)
            return SyncOutcome::Destroyed;
        if (contextChanged())
            continue;
        if (!initialized) {
            m_failedForCurrentTarget = true;
            if (diagnosticOut) {
                diagnosticOut->widget = m_widget;
                diagnosticOut->selector = selectorString();
                diagnosticOut->field = QStringLiteral("properties");
                diagnosticOut->reason = propertyError;
            }
            return SyncOutcome::Failed;
        }
        const auto extension = m_propertyBinding;
        const quint64 currentGlobalRev =
            snapshot.context ? snapshot.context->themeManager().revision() : 0;
        const quint64 currentPipelineTopology = m_adapter->pipelineTopologyVersion();

        // Unthemed mode preserves direct setter values until a theme, scope, host-managed set, or explicit restore activates.
        const bool activeThemeOrScope = snapshot.effectiveTheme || snapshot.hasActiveScopePatches;
        if (!activeThemeOrScope && !m_hasAppliedStyle && !m_explicitRestoreRequested && m_hostManagedProperties.isEmpty()) {
            m_appliedGlobalRevision = currentGlobalRev;
            m_appliedScopeHash = snapshot.scopeHash;
            m_appliedContext = snapshot.context;
            m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
            m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
            m_appliedPipelineTopologyVersion = currentPipelineTopology;
            m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
            m_localDirty = false;
            m_failedForCurrentTarget = false;
            if (immediate) {
                m_adapter->syncAuxiliaryState();
                if (!selfGuard || !widgetGuard)
                    return SyncOutcome::Destroyed;
                if (m_resyncRequested || m_mutationCounter != preMutation)
                    continue;
            }
            return anyApplied ? SyncOutcome::Applied : SyncOutcome::Unchanged;
        }

        // Capture the immutable global snapshot once for this pass so resolution and post-apply
        // bookkeeping use the same snapshot and never dereference a destroyed ThemeContext (D-056).
        const ThemeSnapshotPtr capturedGlobalSnapshot =
            snapshot.context ? snapshot.context->themeManager().currentSnapshot() : ThemeSnapshotPtr{};

        const auto input = resolveInput(capturedGlobalSnapshot, snapshot.layers, snapshot.context);
        QString propertyField;
        const bool prepared = !extension || extension->prepare(m_widget, input, snapshot.context->codecContext(),
                                                               &propertyField, &propertyError);
        if (!selfGuard || !widgetGuard)
            return SyncOutcome::Destroyed;
        if (contextChanged())
            continue;
        if (!prepared) {
            m_failedForCurrentTarget = true;
            if (diagnosticOut) {
                diagnosticOut->widget = m_widget;
                diagnosticOut->selector = selectorString();
                diagnosticOut->field = propertyField;
                diagnosticOut->reason = propertyError;
            }
            return SyncOutcome::Failed;
        }
        StyleResolveResultV2 resolved = StyleResolverV2::resolve(input);
        if (!selfGuard || !widgetGuard)
            return SyncOutcome::Destroyed;

        const ScopeSnapshot postResolveSnapshot = captureScopeSnapshot();
        if (m_resyncRequested || m_mutationCounter != preMutation
            || postResolveSnapshot.context != snapshot.context
            || postResolveSnapshot.scopeHash != snapshot.scopeHash) {
            continue;
        }

        if (!resolved.ok) {
            m_failedForCurrentTarget = true;
            if (diagnosticOut) {
                diagnosticOut->widget = m_widget;
                if (!resolved.errors.isEmpty()) {
                    const StyleValidationError& err = resolved.errors.first();
                    diagnosticOut->selector = err.selector.isEmpty() ? selectorString() : err.selector;
                    diagnosticOut->field = err.field;
                    diagnosticOut->reason = err.message;
                } else {
                    diagnosticOut->selector = selectorString();
                    diagnosticOut->reason = QStringLiteral("Style resolution failed");
                }
            }
            return SyncOutcome::Failed;
        }

        // Layer single-field instance glass/shadow overrides on top of resolved effects so single-field Inherit
        // restores the resolved lower-layer value while preserving other fields.
        if (!m_explicitGlassOverrides.isEmpty())
            resolved.style.glass = m_explicitGlassOverrides.applyTo(resolved.style.glass);
        if (!m_explicitShadowOverrides.isEmpty())
            resolved.style.shadow = m_explicitShadowOverrides.applyTo(resolved.style.shadow);

        const auto unavailable = DeferredExtensions::filter(resolved.style, snapshot.context
            ? snapshot.context->codecContext() : ThemeCodecContext::builtIn());
        if (diagnosticOut && !unavailable.isEmpty()) {
            diagnosticOut->widget = m_widget;
            diagnosticOut->selector = selectorString();
            diagnosticOut->field = QStringLiteral("extensions");
            diagnosticOut->reason = QStringLiteral("Unregistered extensions skipped: %1").arg(unavailable.join(QStringLiteral(", ")));
        }
        const StyleDiffV2 diff = StyleDiffV2::compute(m_lastAppliedStyle, resolved.style);
        const bool forceFullSync =
            !m_hasAppliedStyle || m_explicitModifiedSinceSync || m_explicitRestoreRequested || m_forceFullSyncNextPass;
        const bool forceRendererRebind =
            m_forceFullSyncNextPass
            || (snapshot.context != m_appliedContext)
            || (snapshot.rendererRegistryRevision != m_appliedRendererRegistryRevision);
        const bool forceEffectsRebind =
            m_forceFullSyncNextPass
            || m_effectsDirty
            || (snapshot.context != m_appliedContext)
            || (snapshot.effectRegistryRevision != m_appliedEffectRegistryRevision)
            || (currentPipelineTopology != m_appliedPipelineTopologyVersion);

        bool appliedThisPass = false;
        if (!diff.isEmpty() || forceFullSync || forceRendererRebind || forceEffectsRebind) {
            StyleApplyOptions applyOptions;
            applyOptions.immediate = immediate;
            applyOptions.forceFullSync = forceFullSync;
            applyOptions.forceRendererRebind = forceRendererRebind;
            applyOptions.forceEffectsRebind = forceEffectsRebind;

            QString applyError;
            AdapterApplyResult applyResult = AdapterApplyResult::Unchanged;
            {
                SafeFlagGuard applyGuard(this, m_applying);
                applyResult = m_adapter->applyResolvedStyle(resolved.style, diff, applyOptions, &applyError);
                if (extension && selfGuard && widgetGuard && !contextChanged()
                    && (applyResult == AdapterApplyResult::Applied || applyResult == AdapterApplyResult::Unchanged)) {
                    const auto result = extension->apply(this, resolved.style, &applyError);
                    if (result != AdapterApplyResult::Unchanged)
                        applyResult = result;
                }
            }

            if (!selfGuard || !widgetGuard || applyResult == AdapterApplyResult::Destroyed)
                return SyncOutcome::Destroyed;

            if (applyResult == AdapterApplyResult::PrecheckFailed
                || applyResult == AdapterApplyResult::ApplyFailed) {
                if (contextChanged()) {
                    m_forceFullSyncNextPass = true;
                    m_explicitRestoreRequested = true;
                    continue;
                }
                m_failedForCurrentTarget = true;
                if (diagnosticOut) {
                    diagnosticOut->widget = m_widget;
                    diagnosticOut->selector = selectorString();
                    diagnosticOut->field = QStringLiteral("adapter");
                    diagnosticOut->reason = applyError.isEmpty()
                        ? QStringLiteral("Style adapter rejected resolved style")
                        : applyError;
                }
                return SyncOutcome::Failed;
            }

            if (applyResult == AdapterApplyResult::Applied) {
                anyApplied = true;
                appliedThisPass = true;
            }
        } else {
            m_adapter->syncAuxiliaryState();
            if (!selfGuard || !widgetGuard)
                return SyncOutcome::Destroyed;
        }

        const ScopeSnapshot postApplySnapshot = captureScopeSnapshot();
        const quint64 postGlobalRev =
            postApplySnapshot.context ? postApplySnapshot.context->themeManager().revision() : 0;
        if (m_resyncRequested || m_mutationCounter != preMutation || contextChanged()
            || postApplySnapshot.context != snapshot.context
            || postApplySnapshot.scopeHash != snapshot.scopeHash
            || (snapshot.dependsOnGlobalTheme && postGlobalRev != currentGlobalRev)) {
            if (appliedThisPass) {
                m_lastAppliedStyle = resolved.style;
                m_appliedGlobalSnapshot = capturedGlobalSnapshot;
                m_appliedScopeLayers = snapshot.layers;
                m_hasAppliedStyle = activeThemeOrScope || hasAnyEffectiveOverrides();
                m_forceFullSyncNextPass = true;
            }
            continue;
        }

        m_lastAppliedStyle = resolved.style;
        m_appliedGlobalSnapshot = capturedGlobalSnapshot;
        m_appliedScopeLayers = snapshot.layers;
        m_hasAppliedStyle = activeThemeOrScope || hasAnyEffectiveOverrides();
        m_appliedGlobalRevision = currentGlobalRev;
        m_appliedScopeHash = snapshot.scopeHash;
        m_appliedContext = snapshot.context;
        m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
        m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
        m_appliedPipelineTopologyVersion = currentPipelineTopology;
        m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
        ++m_glassRefreshGeneration;
        m_localDirty = false;
        m_effectsDirty = false;
        m_explicitModifiedSinceSync = false;
        m_explicitRestoreRequested = false;
        m_forceFullSyncNextPass = false;
        m_failedForCurrentTarget = false;
        return anyApplied ? SyncOutcome::Applied : SyncOutcome::Unchanged;
    }

    m_localDirty = true;
    return SyncOutcome::Deferred;
}

bool ThemeBinding::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_anchorWidget && event && event->type() == QEvent::ParentChange) {
        QPointer<QObject> watchedGuard(watched);
        QPointer<ThemeBinding> selfGuard(this);
        markLocalDirty();
        refreshContextBinding();
        if (m_widget && m_widget->isVisible()) {
            if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                scheduleDeferredGlassRefresh();
        }
        if (!watchedGuard || !selfGuard)
            return true;
    }
    if (watched == m_widget && event) {
        QPointer<QObject> watchedGuard(watched);
        QPointer<ThemeBinding> selfGuard(this);
        if (event->type() == QEvent::ParentChange) {
            markLocalDirty();
            refreshContextBinding();
            if (m_widget && m_widget->isVisible()) {
                if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                    scheduleDeferredGlassRefresh();
            }
            if (!watchedGuard || !selfGuard)
                return true;
        } else if (event->type() == QEvent::Show || event->type() == QEvent::Polish) {
            ensureCurrent(true);
            if (!watchedGuard || !selfGuard)
                return true;
            if (event->type() == QEvent::Show && hasActiveGlass())
                scheduleDeferredGlassRefresh();
        } else if (m_propertyBinding && m_propertyBinding->stateful() && !m_propertyStatePending
                   && (event->type() == QEvent::Enter || event->type() == QEvent::Leave
                       || event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut
                       || event->type() == QEvent::EnabledChange)) {
            m_propertyStatePending = true;
            QTimer::singleShot(0, this, [this] {
                m_propertyStatePending = false;
                refreshPropertyStates();
            });
        }
    }
    return QObject::eventFilter(watched, event);
}

ThemeBinding::ScopeSnapshot ThemeBinding::captureScopeSnapshot() const {
    ScopeSnapshot snapshot;
    QVector<const ThemeScope*> leafToRoot;
    if (m_widget) {
        if (const ThemeScope* selfScope = ThemeScope::find(m_widget))
            leafToRoot.append(selfScope);
    }

    const QWidget* startCursor = m_anchorWidget
        ? m_anchorWidget.data()
        : (m_widget ? m_widget->parentWidget() : nullptr);
    for (const QWidget* cursor = startCursor; cursor; cursor = cursor->parentWidget()) {
        if (const ThemeScope* scope = ThemeScope::find(cursor)) {
            if (!leafToRoot.contains(scope))
                leafToRoot.append(scope);
        }
    }

    ThemeContext* resolvedContext =
        m_explicitManager ? &m_explicitManager->context() : nullptr;
    if (!resolvedContext) {
        for (const ThemeScope* scope : leafToRoot) {
            if (ThemeContext* scopeCtx = scope->context()) {
                resolvedContext = scopeCtx;
                break;
            }
        }
    }
    if (!resolvedContext)
        resolvedContext = &ThemeContext::defaultContext();

    QVector<const ThemeScope*> chain;
    chain.reserve(leafToRoot.size());
    for (const ThemeScope* scope : leafToRoot) {
        if (scope->context() != resolvedContext)
            break;
        chain.append(scope);
    }
    std::reverse(chain.begin(), chain.end());

    snapshot.context = resolvedContext;
    snapshot.rendererRegistryRevision = resolvedContext->rendererRegistry().revision();
    snapshot.effectRegistryRevision = resolvedContext->effectRegistry().revision();
    snapshot.layers.reserve(chain.size());

    int activeStart = 0;
    snapshot.dependsOnGlobalTheme = true;
    snapshot.effectiveTheme = resolvedContext->themeManager().currentSnapshot();
    for (int i = chain.size() - 1; i >= 0; --i) {
        if (chain.at(i)->mode() == ScopeMode::Replace) {
            activeStart = i;
            snapshot.dependsOnGlobalTheme = false;
            snapshot.effectiveTheme = chain.at(i)->themeSnapshot();
            break;
        }
    }

    quint64 hash = 0x517cc1b727220a95ULL;
    hash = ScopeHashUtils::mix(hash, reinterpret_cast<quintptr>(resolvedContext));
    hash = ScopeHashUtils::mix(hash, snapshot.dependsOnGlobalTheme ? 1ULL : 0ULL);
    for (int i = activeStart; i < chain.size(); ++i) {
        const ThemeScope* scope = chain.at(i);
        snapshot.layers.append(scope->toLayerV2());
        hash = ScopeHashUtils::mix(hash, scope->scopeIdentity());
        hash = ScopeHashUtils::mix(hash, scope->revision());

        if (scope->hasLocalOverrides() || scope->mode() == ScopeMode::Replace)
            snapshot.hasActiveScopePatches = true;
    }
    snapshot.scopeHash = hash;
    return snapshot;
}

void ThemeBinding::rebindManager(ThemeContext* newContext) {
    ThemeManager* nextManager = newContext ? &newContext->themeManager() : nullptr;
    if (m_boundManager.data() == nextManager)
        return;

    if (m_boundManager)
        m_boundManager->unregisterBinding(this);
    m_boundManager = nextManager;
    if (m_boundManager)
        m_boundManager->registerBinding(this);
}

} // namespace animatedwidgets

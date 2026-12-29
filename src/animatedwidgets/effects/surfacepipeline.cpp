#include "animatedwidgets/effects/surfacepipeline.h"

#include "animatedwidgets/glass/glasssurface.h"

#include <QEvent>
#include <QHash>
#include <QPainter>
#include <QPointer>
#include <QSet>
#include <QWidget>

#include <algorithm>
#include <vector>

namespace animatedwidgets {

struct SurfacePipeline::Private {
    struct Entry {
        std::unique_ptr<VisualEffect> effect;
        EffectOwnership ownership = EffectOwnership::ExplicitOwned;
        ThemeEffectOrigin origin;
        bool attached = false;
    };

    struct DispatchGuard {
        explicit DispatchGuard(const Private* state)
            : m_owner(state->m_owner)
            , m_state(state)
        {
            ++m_state->m_dispatchDepth;
        }

        ~DispatchGuard() {
            if (!m_owner)
                return;
            if (--m_state->m_dispatchDepth == 0 && !m_state->m_retiredEffects.empty()) {
                std::vector<std::unique_ptr<VisualEffect>> retired;
                retired.swap(m_state->m_retiredEffects);
            }
        }

        QPointer<SurfacePipeline> m_owner;
        const Private* m_state = nullptr;
    };

    explicit Private(SurfacePipeline* owner, QWidget* host)
        : m_owner(owner)
        , m_host(host)
    {
    }

    Entry* findEntryByPointer(const VisualEffect* effect) {
        if (!effect)
            return nullptr;
        for (Entry& item : m_effects) {
            if (item.effect.get() == effect)
                return &item;
        }
        return nullptr;
    }

    bool isRegistered(const VisualEffect* effect) const {
        if (!effect)
            return false;
        for (const Entry& item : m_effects) {
            if (item.effect.get() == effect)
                return true;
        }
        return false;
    }

    Entry* findEntry(const QString& id) {
        if (id.isEmpty())
            return nullptr;
        for (Entry& item : m_effects) {
            if (item.effect && item.effect->effectId() == id)
                return &item;
        }
        return nullptr;
    }

    const Entry* findEntry(const QString& id) const {
        if (id.isEmpty())
            return nullptr;
        for (const Entry& item : m_effects) {
            if (item.effect && item.effect->effectId() == id)
                return &item;
        }
        return nullptr;
    }

    void retireEffect(std::unique_ptr<VisualEffect> effect, bool wasAttached) {
        if (!effect)
            return;

        QPointer<SurfacePipeline> self(m_owner);
        effect->disconnect(m_owner);
        if (wasAttached && m_host)
            effect->detachHost(m_host);

        if (self && m_dispatchDepth > 0)
            m_retiredEffects.push_back(std::move(effect));
    }

    void syncHostHooks() {
        if (!m_host || m_destroying)
            return;

        bool anyEnabled = false;
        bool anyWantsHover = false;
        for (const Entry& item : m_effects) {
            if (!item.effect || !item.attached || !item.effect->isEnabled())
                continue;
            anyEnabled = true;
            if (item.effect->wantsHoverEvents())
                anyWantsHover = true;
        }

        if (anyEnabled && !m_filterInstalled) {
            m_host->installEventFilter(m_owner);
            m_filterInstalled = true;
        } else if (!anyEnabled && m_filterInstalled) {
            m_host->removeEventFilter(m_owner);
            m_filterInstalled = false;
        }

        if (anyWantsHover && !m_host->testAttribute(Qt::WA_Hover))
            m_host->setAttribute(Qt::WA_Hover, true);
    }

    void notifySurfaceChanged() {
        if (m_host)
            m_host->update();
        emit m_owner->updated();
    }

    void emitEffectsChangedDeferred(bool notifySurface) {
        if (m_destroying)
            return;
        if (m_batchDepth > 0) {
            m_batchEffectsChanged = true;
            if (notifySurface)
                m_batchSurfaceChanged = true;
            return;
        }

        syncHostHooks();
        QPointer<SurfacePipeline> self(m_owner);
        emit m_owner->effectsChanged();
        if (self && notifySurface)
            notifySurfaceChanged();
    }

    GlassSurface* resolveGlass(bool createIfMissing) const {
        if (m_destroying)
            return nullptr;
        if (!m_ownedGlass && createIfMissing && m_host) {
            m_ownedGlass = std::make_unique<GlassSurface>(m_host, m_owner);
            if (m_glassInitializer)
                m_glassInitializer(*m_ownedGlass);
        }
        return m_ownedGlass.get();
    }

    VisualEffect* insertEffect(std::unique_ptr<VisualEffect> effect, EffectOwnership ownership,
                               bool bumpTopology, ThemeEffectOrigin origin = {}) {
        if (!effect || m_destroying)
            return nullptr;

        const QString id = effect->effectId();
        if (ownership == EffectOwnership::ThemeManaged && !id.isEmpty() && m_protectedEffects.contains(id))
            return nullptr;

        QPointer<SurfacePipeline> self(m_owner);
        DispatchGuard guard(this);

        effect->setParent(nullptr);
        VisualEffect* raw = effect.get();
        QPointer<VisualEffect> added(raw);
        bool replaced = false;
        std::unique_ptr<VisualEffect> previous;
        bool previousAttached = false;
        if (!id.isEmpty()) {
            for (Entry& existing : m_effects) {
                if (existing.effect && existing.effect->effectId() == id) {
                    if (ownership == EffectOwnership::ThemeManaged
                        && existing.ownership == EffectOwnership::ExplicitOwned) {
                        return nullptr;
                    }
                    previous = std::move(existing.effect);
                    previousAttached = existing.attached;
                    existing.effect = std::move(effect);
                    existing.ownership = ownership;
                    existing.origin = origin;
                    existing.attached = false;
                    replaced = true;
                    break;
                }
            }
        }

        if (!replaced)
            m_effects.push_back(Entry{std::move(effect), ownership, origin, false});
        if (bumpTopology)
            ++m_effectTopologyVersion;

        if (previous) {
            retireEffect(std::move(previous), previousAttached);
            if (!self)
                return nullptr;
        }

        // Stop if a reentrant detachHost callback removed, replaced, or destroyed the newly inserted effect.
        Entry* currentEntry = findEntryByPointer(added.data());
        if (!added || !currentEntry)
            return nullptr;

        const bool shouldRepaint = replaced || raw->isEnabled();

        QObject::connect(raw, &VisualEffect::changed, m_owner, [this] {
            if (m_destroying)
                return;
            if (m_batchDepth > 0) {
                m_batchEffectsChanged = true;
                return;
            }
            DispatchGuard nestedGuard(this);
            syncHostHooks();
            emit m_owner->effectsChanged();
        });
        QObject::connect(raw, &VisualEffect::updated, m_owner, [this] {
            if (m_destroying)
                return;
            if (m_batchDepth > 0) {
                m_batchSurfaceChanged = true;
                return;
            }
            emit m_owner->updated();
        });

        if (m_host) {
            currentEntry->attached = true;
            raw->attachHost(m_host);
            if (!self || !added || !isRegistered(added.data()))
                return nullptr;
        }

        emitEffectsChangedDeferred(shouldRepaint);
        if (!self)
            return nullptr;

        if (!added || !isRegistered(added.data()))
            return nullptr;
        return added.data();
    }

    SurfacePipeline* m_owner = nullptr;
    QPointer<QWidget> m_host;
    mutable std::unique_ptr<GlassSurface> m_ownedGlass;
    GlassInitializer m_glassInitializer;
    std::vector<Entry> m_effects;
    QSet<QString> m_suppressedThemeEffects;
    QSet<QString> m_protectedEffects;
    quint64 m_effectTopologyVersion = 1;
    mutable std::vector<std::unique_ptr<VisualEffect>> m_retiredEffects;
    mutable int m_dispatchDepth = 0;
    int m_batchDepth = 0;
    bool m_batchEffectsChanged = false;
    bool m_batchSurfaceChanged = false;
    bool m_filterInstalled = false;
    bool m_destroying = false;
};

SurfacePipeline::BatchGuard::BatchGuard(SurfacePipeline* pipeline)
    : m_pipeline(pipeline)
{
    if (m_pipeline) {
        ++m_pipeline->d->m_batchDepth;
        ++m_pipeline->d->m_dispatchDepth;
    }
}

SurfacePipeline::BatchGuard::~BatchGuard() {
    if (!m_pipeline)
        return;

    Private* state = m_pipeline->d.data();
    const bool exitingOutermost = (--state->m_batchDepth == 0);
    if (exitingOutermost) {
        const bool emitEffects = state->m_batchEffectsChanged;
        const bool emitSurface = state->m_batchSurfaceChanged;
        state->m_batchEffectsChanged = false;
        state->m_batchSurfaceChanged = false;

        if (emitEffects)
            state->syncHostHooks();

        if (emitEffects)
            emit m_pipeline->effectsChanged();
        if (m_pipeline && emitSurface)
            m_pipeline->d->notifySurfaceChanged();
    }

    if (m_pipeline && --m_pipeline->d->m_dispatchDepth == 0 && !m_pipeline->d->m_retiredEffects.empty()) {
        std::vector<std::unique_ptr<VisualEffect>> retired;
        retired.swap(m_pipeline->d->m_retiredEffects);
    }
}

SurfacePipeline::SurfacePipeline(QWidget* host, QObject* parent)
    : QObject(parent ? parent : host)
    , d(new Private(this, host))
{
}

SurfacePipeline::~SurfacePipeline() {
    if (!d)
        return;

    d->m_destroying = true;

    if (d->m_host && d->m_filterInstalled) {
        d->m_host->removeEventFilter(this);
        d->m_filterInstalled = false;
    }

    // Move active entries out before invoking virtual detachHost() callbacks so reentrant
    // removeEffect(), clearEffects(), or addEffect() cannot invalidate iteration or double-detach.
    std::vector<Private::Entry> active;
    active.swap(d->m_effects);

    for (auto& item : active) {
        if (item.effect)
            item.effect->disconnect(this);
    }

    for (auto& item : active) {
        if (item.effect && item.attached && d->m_host)
            item.effect->detachHost(d->m_host);
    }
    active.clear();
    d->m_retiredEffects.clear();
}

QWidget* SurfacePipeline::hostWidget() const {
    return d->m_host.data();
}

GlassSurface* SurfacePipeline::glass(bool createIfMissing) const {
    return d->resolveGlass(createIfMissing);
}

void SurfacePipeline::setGlassInitializer(GlassInitializer initializer) {
    d->m_glassInitializer = std::move(initializer);
    if (d->m_ownedGlass && d->m_glassInitializer)
        d->m_glassInitializer(*d->m_ownedGlass);
}

bool SurfacePipeline::hasGlass() const {
    return d->m_ownedGlass != nullptr;
}

bool SurfacePipeline::isGlassEnabled() const {
    GlassSurface* activeGlass = d->resolveGlass(false);
    return activeGlass && activeGlass->isEnabled();
}

VisualEffect* SurfacePipeline::addEffect(std::unique_ptr<VisualEffect> effect) {
    return d->insertEffect(std::move(effect), EffectOwnership::ExplicitOwned, true);
}

VisualEffect* SurfacePipeline::addThemeManagedEffect(std::unique_ptr<VisualEffect> effect,
                                                     ThemeEffectOrigin origin) {
    return d->insertEffect(std::move(effect), EffectOwnership::ThemeManaged, false, origin);
}

bool SurfacePipeline::removeEffect(const QString& id) {
    if (id.isEmpty())
        return false;

    for (auto it = d->m_effects.begin(); it != d->m_effects.end(); ++it) {
        if (it->effect && it->effect->effectId() == id) {
            QPointer<SurfacePipeline> self(this);
            Private::DispatchGuard guard(d.data());
            std::unique_ptr<VisualEffect> removed = std::move(it->effect);
            const bool wasAttached = it->attached;
            d->m_effects.erase(it);
            ++d->m_effectTopologyVersion;
            d->retireEffect(std::move(removed), wasAttached);
            if (self)
                d->emitEffectsChangedDeferred(true);
            return true;
        }
    }
    return false;
}

bool SurfacePipeline::removeThemeManagedEffect(const QString& id) {
    if (id.isEmpty() || d->m_protectedEffects.contains(id))
        return false;

    for (auto it = d->m_effects.begin(); it != d->m_effects.end(); ++it) {
        if (it->effect && it->effect->effectId() == id) {
            if (it->ownership != EffectOwnership::ThemeManaged)
                return false;

            QPointer<SurfacePipeline> self(this);
            Private::DispatchGuard guard(d.data());
            std::unique_ptr<VisualEffect> removed = std::move(it->effect);
            const bool wasAttached = it->attached;
            d->m_effects.erase(it);
            d->retireEffect(std::move(removed), wasAttached);
            if (self)
                d->emitEffectsChangedDeferred(true);
            return true;
        }
    }
    return false;
}

bool SurfacePipeline::clearThemeManagedEffects() {
    bool hasThemeManaged = false;
    for (const Private::Entry& item : d->m_effects) {
        if (item.effect && item.ownership == EffectOwnership::ThemeManaged
            && !d->m_protectedEffects.contains(item.effect->effectId())) {
            hasThemeManaged = true;
            break;
        }
    }
    if (!hasThemeManaged)
        return false;

    QPointer<SurfacePipeline> self(this);
    Private::DispatchGuard guard(d.data());
    std::vector<Private::Entry> removed;
    std::vector<Private::Entry> kept;
    kept.reserve(d->m_effects.size());

    for (Private::Entry& item : d->m_effects) {
        if (item.effect && item.ownership == EffectOwnership::ThemeManaged
            && !d->m_protectedEffects.contains(item.effect->effectId())) {
            removed.push_back(std::move(item));
        } else {
            kept.push_back(std::move(item));
        }
    }

    d->m_effects.swap(kept);
    ++d->m_effectTopologyVersion;
    for (auto& item : removed) {
        if (!self)
            return true;
        d->retireEffect(std::move(item.effect), item.attached);
    }

    if (self)
        d->emitEffectsChangedDeferred(true);
    return true;
}

void SurfacePipeline::clearEffects() {
    if (d->m_effects.empty())
        return;

    QPointer<SurfacePipeline> self(this);
    Private::DispatchGuard guard(d.data());
    std::vector<Private::Entry> removed;
    removed.swap(d->m_effects);
    ++d->m_effectTopologyVersion;
    for (auto& item : removed) {
        if (!self)
            return;
        d->retireEffect(std::move(item.effect), item.attached);
    }

    if (self)
        d->emitEffectsChangedDeferred(true);
}

VisualEffect* SurfacePipeline::effect(const QString& id) const {
    const Private::Entry* entry = d->findEntry(id);
    return entry ? entry->effect.get() : nullptr;
}

QVector<VisualEffect*> SurfacePipeline::effects() const {
    QVector<VisualEffect*> list;
    list.reserve(static_cast<int>(d->m_effects.size()));
    for (const Private::Entry& item : d->m_effects) {
        if (item.effect)
            list.push_back(item.effect.get());
    }
    return list;
}

bool SurfacePipeline::hasActiveEffects() const {
    for (const Private::Entry& item : d->m_effects) {
        if (item.effect && item.effect->isEnabled() && item.effect->isActive())
            return true;
    }
    return false;
}

bool SurfacePipeline::hasEffectInPass(VisualEffect::RenderPass pass) const {
    if (pass == VisualEffect::RenderPass::None)
        return false;

    for (const Private::Entry& item : d->m_effects) {
        if (item.effect && item.effect->isEnabled() && item.effect->isActive()
            && item.effect->renderPasses().testFlag(pass)) {
            return true;
        }
    }
    return false;
}

SurfacePipeline::EffectOwnership SurfacePipeline::effectOwnership(const QString& id) const {
    const Private::Entry* entry = d->findEntry(id);
    return entry ? entry->ownership : EffectOwnership::ExplicitOwned;
}

SurfacePipeline::ThemeEffectOrigin SurfacePipeline::themeEffectOrigin(const QString& id) const {
    const Private::Entry* entry = d->findEntry(id);
    if (!entry || entry->ownership != EffectOwnership::ThemeManaged)
        return {};
    return entry->origin;
}

bool SurfacePipeline::isThemeManagedEffect(const QString& id) const {
    const Private::Entry* entry = d->findEntry(id);
    return entry && entry->ownership == EffectOwnership::ThemeManaged;
}

bool SurfacePipeline::takeEffectOwnership(const QString& id) {
    Private::Entry* entry = d->findEntry(id);
    if (!entry)
        return false;
    if (entry->ownership != EffectOwnership::ExplicitOwned) {
        entry->ownership = EffectOwnership::ExplicitOwned;
        entry->origin = {};
        ++d->m_effectTopologyVersion;
    }
    return true;
}

void SurfacePipeline::suppressThemeEffect(const QString& id) {
    if (id.isEmpty() || d->m_protectedEffects.contains(id))
        return;
    BatchGuard batch(this);
    const bool newlyAdded = !d->m_suppressedThemeEffects.contains(id);
    d->m_suppressedThemeEffects.insert(id);
    const bool removed = removeThemeManagedEffect(id);
    if (newlyAdded || removed)
        ++d->m_effectTopologyVersion;
}

void SurfacePipeline::unsuppressThemeEffect(const QString& id) {
    if (d->m_suppressedThemeEffects.remove(id))
        ++d->m_effectTopologyVersion;
}

void SurfacePipeline::clearSuppressedThemeEffects() {
    if (d->m_suppressedThemeEffects.isEmpty())
        return;
    d->m_suppressedThemeEffects.clear();
    ++d->m_effectTopologyVersion;
}

bool SurfacePipeline::isThemeEffectSuppressed(const QString& id) const {
    return d->m_suppressedThemeEffects.contains(id);
}

void SurfacePipeline::setEffectProtected(const QString& id, bool isProtected) {
    const QString trimmed = id.trimmed();
    if (trimmed.isEmpty())
        return;
    if (isProtected)
        d->m_protectedEffects.insert(trimmed);
    else
        d->m_protectedEffects.remove(trimmed);
}

bool SurfacePipeline::isEffectProtected(const QString& id) const {
    return !id.isEmpty() && d->m_protectedEffects.contains(id);
}

bool SurfacePipeline::reorderEffects(const QStringList& themeEffectOrder) {
    if (d->m_effects.size() <= 1)
        return false;

    QVector<VisualEffect*> beforeOrder;
    beforeOrder.reserve(static_cast<int>(d->m_effects.size()));
    for (const Private::Entry& entry : d->m_effects)
        beforeOrder.append(entry.effect.get());

    // Place ThemeManaged effects in exact resolved declaration order, followed by ExplicitOwned effects.
    std::vector<Private::Entry> themeManaged;
    std::vector<Private::Entry> explicitOwned;
    themeManaged.reserve(d->m_effects.size());
    explicitOwned.reserve(d->m_effects.size());

    for (Private::Entry& entry : d->m_effects) {
        if (entry.ownership == EffectOwnership::ThemeManaged)
            themeManaged.push_back(std::move(entry));
        else
            explicitOwned.push_back(std::move(entry));
    }

    std::vector<Private::Entry> reordered;
    reordered.reserve(themeManaged.size() + explicitOwned.size());

    for (const QString& id : themeEffectOrder) {
        for (auto it = themeManaged.begin(); it != themeManaged.end(); ++it) {
            if (it->effect && it->effect->effectId() == id) {
                reordered.push_back(std::move(*it));
                themeManaged.erase(it);
                break;
            }
        }
    }
    for (Private::Entry& remaining : themeManaged)
        reordered.push_back(std::move(remaining));
    for (Private::Entry& explicitEntry : explicitOwned)
        reordered.push_back(std::move(explicitEntry));

    d->m_effects = std::move(reordered);

    bool orderChanged = false;
    for (int i = 0; i < beforeOrder.size(); ++i) {
        if (beforeOrder.at(i) != d->m_effects[static_cast<std::size_t>(i)].effect.get()) {
            orderChanged = true;
            break;
        }
    }

    if (orderChanged)
        d->emitEffectsChangedDeferred(true);
    return orderChanged;
}

quint64 SurfacePipeline::effectTopologyVersion() const {
    return d->m_effectTopologyVersion;
}

void SurfacePipeline::paintPass(QPainter& painter, VisualEffect::RenderPass pass, const SurfaceGeometry& geometry) const {
    if (pass == VisualEffect::RenderPass::None || geometry.isEmpty() || d->m_effects.empty())
        return;

    Private::DispatchGuard guard(d.data());
    QVector<QPointer<VisualEffect>> active;
    active.reserve(static_cast<int>(d->m_effects.size()));
    for (const Private::Entry& item : d->m_effects) {
        if (item.effect && (!d->m_host || item.attached) && item.effect->isEnabled() && item.effect->isActive()
            && item.effect->renderPasses().testFlag(pass)) {
            active.push_back(item.effect.get());
        }
    }
    if (active.isEmpty())
        return;

    if (active.size() > 1) {
        std::stable_sort(active.begin(), active.end(), [](const QPointer<VisualEffect>& lhs, const QPointer<VisualEffect>& rhs) {
            return lhs->zOrder() < rhs->zOrder();
        });
    }

    for (const QPointer<VisualEffect>& item : active) {
        if (!item || !d->isRegistered(item.data()) || !item->isEnabled() || !item->isActive())
            continue;
        painter.save();
        item->paint(painter, pass, geometry);
        painter.restore();
    }
}

void SurfacePipeline::paintBackdrop(QPainter& painter, const SurfaceGeometry& geometry) const {
    if (geometry.isEmpty())
        return;

    if (GlassSurface* activeGlass = d->resolveGlass(false); activeGlass && activeGlass->isEnabled()) {
        if (!geometry.customPath.isEmpty())
            activeGlass->paintBackdrop(painter, geometry.customPath);
        else
            activeGlass->paintBackdrop(painter, geometry.outerRect(), geometry.cornerRadius, geometry.circle);
    }

    paintPass(painter, VisualEffect::RenderPass::Backdrop, geometry);
}

void SurfacePipeline::paintBorderEffects(QPainter& painter, const SurfaceGeometry& geometry) const {
    if (geometry.isEmpty())
        return;

    paintPass(painter, VisualEffect::RenderPass::Border, geometry);

    if (GlassSurface* activeGlass = d->resolveGlass(false); activeGlass && activeGlass->isEnabled()) {
        const qreal edgeWidth = geometry.borderWidth > 0.0 ? geometry.borderWidth : 1.0;
        if (!geometry.customPath.isEmpty())
            activeGlass->paintEdgeHighlight(painter, geometry.customPath, geometry.outerRect(), edgeWidth);
        else
            activeGlass->paintEdgeHighlight(painter, geometry.outerRect(), geometry.cornerRadius, edgeWidth, geometry.circle);
    }
}

void SurfacePipeline::paintBeforeContent(QPainter& painter, const SurfaceGeometry& geometry,
                                         const LayerCallback& paintFill,
                                         const LayerCallback& paintBorder) const {
    if (geometry.isEmpty())
        return;

    paintPass(painter, VisualEffect::RenderPass::BehindSurface, geometry);
    paintBackdrop(painter, geometry);

    if (paintFill)
        paintFill(painter);

    paintPass(painter, VisualEffect::RenderPass::FillOverlay, geometry);
    paintPass(painter, VisualEffect::RenderPass::InnerOverlay, geometry);

    if (paintBorder)
        paintBorder(painter);

    paintBorderEffects(painter, geometry);
}

void SurfacePipeline::paintAfterContent(QPainter& painter, const SurfaceGeometry& geometry) const {
    if (geometry.isEmpty())
        return;

    paintPass(painter, VisualEffect::RenderPass::Foreground, geometry);
}

bool SurfacePipeline::eventFilter(QObject* watched, QEvent* event) {
    if (watched != d->m_host || d->m_effects.empty())
        return QObject::eventFilter(watched, event);

    Private::DispatchGuard guard(d.data());
    QVector<QPointer<VisualEffect>> active;
    active.reserve(static_cast<int>(d->m_effects.size()));
    for (const Private::Entry& item : d->m_effects) {
        if (item.effect && item.attached && item.effect->isEnabled())
            active.push_back(item.effect.get());
    }

    for (const QPointer<VisualEffect>& item : active) {
        if (item && d->isRegistered(item.data()) && item->isEnabled())
            item->handleHostEvent(d->m_host, event);
    }

    return QObject::eventFilter(watched, event);
}

} // namespace animatedwidgets

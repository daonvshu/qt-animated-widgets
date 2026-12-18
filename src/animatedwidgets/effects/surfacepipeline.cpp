#include "animatedwidgets/effects/surfacepipeline.h"

#include "animatedwidgets/glass/glasssurface.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>
#include <QWidget>

#include <algorithm>
#include <vector>

namespace animatedwidgets {

struct SurfacePipeline::Private {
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

    bool isRegistered(const VisualEffect* effect) const {
        if (!effect)
            return false;
        for (const auto& item : m_effects) {
            if (item.get() == effect)
                return true;
        }
        return false;
    }

    void retireEffect(std::unique_ptr<VisualEffect> effect) {
        if (!effect)
            return;

        effect->disconnect(m_owner);
        if (m_host)
            effect->detachHost(m_host);

        if (m_dispatchDepth > 0)
            m_retiredEffects.push_back(std::move(effect));
    }

    void syncHostHooks() {
        if (!m_host)
            return;

        bool anyEnabled = false;
        bool anyWantsHover = false;
        for (const auto& item : m_effects) {
            if (!item || !item->isEnabled())
                continue;
            anyEnabled = true;
            if (item->wantsHoverEvents())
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

    GlassSurface* resolveGlass(bool createIfMissing) const {
        if (!m_ownedGlass && createIfMissing && m_host) {
            m_ownedGlass = std::make_unique<GlassSurface>(m_host, m_owner);
            if (m_glassInitializer)
                m_glassInitializer(*m_ownedGlass);
        }
        return m_ownedGlass.get();
    }

    SurfacePipeline* m_owner = nullptr;
    QPointer<QWidget> m_host;
    mutable std::unique_ptr<GlassSurface> m_ownedGlass;
    GlassInitializer m_glassInitializer;
    std::vector<std::unique_ptr<VisualEffect>> m_effects;
    mutable std::vector<std::unique_ptr<VisualEffect>> m_retiredEffects;
    mutable int m_dispatchDepth = 0;
    bool m_filterInstalled = false;
};

SurfacePipeline::SurfacePipeline(QWidget* host, QObject* parent)
    : QObject(parent ? parent : host)
    , d(new Private(this, host))
{
}

SurfacePipeline::~SurfacePipeline() {
    if (!d)
        return;

    if (d->m_host && d->m_filterInstalled) {
        d->m_host->removeEventFilter(this);
        d->m_filterInstalled = false;
    }

    for (auto& item : d->m_effects) {
        if (item) {
            item->disconnect(this);
            if (d->m_host)
                item->detachHost(d->m_host);
        }
    }
    d->m_effects.clear();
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
    if (!effect)
        return nullptr;

    Private::DispatchGuard guard(d.data());

    effect->setParent(nullptr);
    bool replaced = false;
    const QString id = effect->effectId();
    if (!id.isEmpty()) {
        for (auto it = d->m_effects.begin(); it != d->m_effects.end(); ++it) {
            if (*it && (*it)->effectId() == id) {
                std::unique_ptr<VisualEffect> previous = std::move(*it);
                d->m_effects.erase(it);
                d->retireEffect(std::move(previous));
                replaced = true;
                break;
            }
        }
    }

    VisualEffect* raw = effect.get();
    QPointer<VisualEffect> added(raw);
    const bool shouldRepaint = replaced || raw->isEnabled();
    d->m_effects.push_back(std::move(effect));

    connect(raw, &VisualEffect::changed, this, [this] {
        Private::DispatchGuard nestedGuard(d.data());
        d->syncHostHooks();
        emit effectsChanged();
    });
    connect(raw, &VisualEffect::updated, this, [this] {
        emit updated();
    });

    if (d->m_host)
        raw->attachHost(d->m_host);

    d->syncHostHooks();

    QPointer<SurfacePipeline> self(this);
    emit effectsChanged();
    if (!self)
        return nullptr;

    if (shouldRepaint)
        d->notifySurfaceChanged();

    if (!added || !d->isRegistered(added.data()))
        return nullptr;
    return added.data();
}

bool SurfacePipeline::removeEffect(const QString& id) {
    if (id.isEmpty())
        return false;

    for (auto it = d->m_effects.begin(); it != d->m_effects.end(); ++it) {
        if (*it && (*it)->effectId() == id) {
            Private::DispatchGuard guard(d.data());
            std::unique_ptr<VisualEffect> removed = std::move(*it);
            d->m_effects.erase(it);
            d->retireEffect(std::move(removed));
            d->syncHostHooks();

            QPointer<SurfacePipeline> self(this);
            emit effectsChanged();
            if (self)
                d->notifySurfaceChanged();
            return true;
        }
    }
    return false;
}

void SurfacePipeline::clearEffects() {
    if (d->m_effects.empty())
        return;

    Private::DispatchGuard guard(d.data());
    std::vector<std::unique_ptr<VisualEffect>> removed;
    removed.swap(d->m_effects);
    for (auto& item : removed)
        d->retireEffect(std::move(item));

    d->syncHostHooks();

    QPointer<SurfacePipeline> self(this);
    emit effectsChanged();
    if (self)
        d->notifySurfaceChanged();
}

VisualEffect* SurfacePipeline::effect(const QString& id) const {
    if (id.isEmpty())
        return nullptr;

    for (const auto& item : d->m_effects) {
        if (item && item->effectId() == id)
            return item.get();
    }
    return nullptr;
}

QVector<VisualEffect*> SurfacePipeline::effects() const {
    QVector<VisualEffect*> list;
    list.reserve(static_cast<int>(d->m_effects.size()));
    for (const auto& item : d->m_effects) {
        if (item)
            list.push_back(item.get());
    }
    return list;
}

bool SurfacePipeline::hasActiveEffects() const {
    for (const auto& item : d->m_effects) {
        if (item && item->isEnabled() && item->isActive())
            return true;
    }
    return false;
}

bool SurfacePipeline::hasEffectInPass(VisualEffect::RenderPass pass) const {
    if (pass == VisualEffect::RenderPass::None)
        return false;

    for (const auto& item : d->m_effects) {
        if (item && item->isEnabled() && item->isActive() && item->renderPasses().testFlag(pass))
            return true;
    }
    return false;
}

void SurfacePipeline::paintPass(QPainter& painter, VisualEffect::RenderPass pass, const SurfaceGeometry& geometry) const {
    if (pass == VisualEffect::RenderPass::None || geometry.isEmpty() || d->m_effects.empty())
        return;

    Private::DispatchGuard guard(d.data());
    QVector<QPointer<VisualEffect>> active;
    active.reserve(static_cast<int>(d->m_effects.size()));
    for (const auto& item : d->m_effects) {
        if (item && item->isEnabled() && item->isActive() && item->renderPasses().testFlag(pass))
            active.push_back(item.get());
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
    for (const auto& item : d->m_effects) {
        if (item && item->isEnabled())
            active.push_back(item.get());
    }

    for (const QPointer<VisualEffect>& item : active) {
        if (item && d->isRegistered(item.data()) && item->isEnabled())
            item->handleHostEvent(d->m_host, event);
    }

    return QObject::eventFilter(watched, event);
}

} // namespace animatedwidgets

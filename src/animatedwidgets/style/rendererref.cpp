#include "animatedwidgets/style/rendererref.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"

namespace animatedwidgets {

RendererRef RendererRef::none() {
    return {};
}

RendererRef RendererRef::byId(const QString& rendererId, const QVariantMap& properties) {
    RendererRef ref;
    const QString trimmed = rendererId.trimmed();
    if (trimmed.isEmpty())
        return ref;
    ref.m_kind = Kind::RegisteredId;
    ref.m_rendererId = StyleSnapshotUtils::detachedString(trimmed);
    ref.m_properties = StyleSnapshotUtils::detachedMap(properties);
    return ref;
}

RendererRef RendererRef::deferredById(const QString& rendererId, const QVariantMap& properties) {
    RendererRef result = byId(rendererId, properties);
    result.m_deferred = !result.isNone();
    return result;
}

bool RendererRef::isDeferred() const {
    return m_deferred;
}

RendererRef RendererRef::runtimeHandle(quintptr identity) {
    RendererRef ref;
    if (identity == 0)
        return ref;
    ref.m_kind = Kind::RuntimeHandle;
    ref.m_runtimeIdentity = identity;
    return ref;
}

RendererRef RendererRef::byTypeIndex(std::type_index typeIndex, const QVariantMap& properties) {
    RendererRef ref;
    ref.m_kind = Kind::TypeLookup;
    ref.m_typeIndex = typeIndex;
    ref.m_properties = StyleSnapshotUtils::detachedMap(properties);
    return ref;
}

RendererRef::Kind RendererRef::kind() const {
    return m_kind;
}

bool RendererRef::isEmpty() const {
    return m_kind == Kind::None;
}

bool RendererRef::isNone() const {
    return m_kind == Kind::None;
}

bool RendererRef::isRuntimeHandle() const {
    return m_kind == Kind::RuntimeHandle;
}

bool RendererRef::isTypeLookup() const {
    return m_kind == Kind::TypeLookup;
}

bool RendererRef::isSerializable() const {
    return m_kind != Kind::RuntimeHandle;
}

QString RendererRef::rendererId() const {
    return m_rendererId;
}

std::optional<std::type_index> RendererRef::typeIndex() const {
    return m_typeIndex;
}

quintptr RendererRef::runtimeIdentity() const {
    return m_runtimeIdentity;
}

const QVariantMap& RendererRef::properties() const {
    return m_properties;
}

RendererRef RendererRef::detachedCopy() const {
    RendererRef copy = *this;
    copy.m_rendererId = StyleSnapshotUtils::detachedString(m_rendererId);
    copy.m_properties = StyleSnapshotUtils::detachedMap(m_properties);
    return copy;
}

bool RendererRef::operator==(const RendererRef& other) const {
    if (m_kind != other.m_kind || m_deferred != other.m_deferred)
        return false;

    switch (m_kind) {
        case Kind::None:
            return true;
        case Kind::RegisteredId:
            return m_rendererId == other.m_rendererId
                && StyleSnapshotUtils::mapsEqual(m_properties, other.m_properties);
        case Kind::TypeLookup:
            return m_typeIndex == other.m_typeIndex
                && StyleSnapshotUtils::mapsEqual(m_properties, other.m_properties);
        case Kind::RuntimeHandle:
            return m_runtimeIdentity == other.m_runtimeIdentity;
    }
    return false;
}

bool RendererRef::operator!=(const RendererRef& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets

#pragma once

#include <QString>
#include <QVariantMap>
#include <QtGlobal>

#include <optional>
#include <typeindex>
#include <typeinfo>

namespace animatedwidgets {

// Pure-data renderer reference supporting explicit IDs, deferred C++ type lookups, and runtime handles.
class RendererRef {
public:
    enum class Kind {
        None,
        RegisteredId,
        TypeLookup,
        RuntimeHandle
    };

    RendererRef() = default;

    static RendererRef none();
    static RendererRef byId(const QString& rendererId, const QVariantMap& properties = {});
    static RendererRef deferredById(const QString& rendererId, const QVariantMap& properties = {});
    static RendererRef runtimeHandle(quintptr identity);

    template <typename T>
    static RendererRef byType(const QVariantMap& properties = {}) {
        return byTypeIndex(std::type_index(typeid(T)), properties);
    }

    Kind kind() const;
    bool isEmpty() const;
    bool isNone() const;
    bool isRuntimeHandle() const;
    bool isTypeLookup() const;
    bool isDeferred() const;
    bool isSerializable() const;

    QString rendererId() const;
    std::optional<std::type_index> typeIndex() const;
    quintptr runtimeIdentity() const;
    const QVariantMap& properties() const;

    RendererRef detachedCopy() const;

    bool operator==(const RendererRef& other) const;
    bool operator!=(const RendererRef& other) const;

private:
    static RendererRef byTypeIndex(std::type_index typeIndex, const QVariantMap& properties);

    Kind m_kind = Kind::None;
    bool m_deferred = false;
    QString m_rendererId;
    std::optional<std::type_index> m_typeIndex;
    quintptr m_runtimeIdentity = 0;
    QVariantMap m_properties;
};

} // namespace animatedwidgets

#pragma once

#include <QString>
#include <QVariantMap>
#include <QtGlobal>

namespace animatedwidgets {

// Serializable renderer specification; unregistered runtime C++ instances compare by runtimeIdentity.
struct RendererSpec {
    QString rendererId;
    QVariantMap properties;
    quintptr runtimeIdentity = 0;

    static RendererSpec defaultRenderer() {
        return {};
    }

    static RendererSpec registered(const QString& id, const QVariantMap& props = {}) {
        RendererSpec spec;
        spec.rendererId = id;
        spec.properties = props;
        return spec;
    }

    static RendererSpec runtimeHandle(quintptr identity) {
        RendererSpec spec;
        spec.runtimeIdentity = identity;
        return spec;
    }

    bool isDefault() const {
        return rendererId.isEmpty() && runtimeIdentity == 0;
    }

    bool isSerializable() const {
        return runtimeIdentity == 0;
    }

    bool operator==(const RendererSpec& other) const {
        if (runtimeIdentity != 0 || other.runtimeIdentity != 0)
            return runtimeIdentity == other.runtimeIdentity;
        return rendererId == other.rendererId && properties == other.properties;
    }

    bool operator!=(const RendererSpec& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/themecodeccontext.h"
#include "animatedwidgets/theme/customstyles.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"

#include <QScopedPointer>

namespace animatedwidgets {

class ThemeManager;

struct WidgetPropertyRange {
    double minimum;
    double maximum;
};

// Shared runtime boundary holding a ThemeManager, RendererRegistry, and EffectSchemaTable.
// Standalone instances are strictly isolated from defaultContext() and each other.
class ThemeContext {
public:
    ThemeContext();
    ~ThemeContext();

    ThemeContext(const ThemeContext&) = delete;
    ThemeContext& operator=(const ThemeContext&) = delete;

    static ThemeContext& defaultContext();
    static ThemeContext* applicationStyleSheetOwner();
    static bool setApplicationStyleSheetOwner(ThemeContext* owner);

    ThemeManager& themeManager();
    const ThemeManager& themeManager() const;

    RendererRegistry& rendererRegistry();
    const RendererRegistry& rendererRegistry() const;

    EffectRegistry& effectRegistry();
    const EffectRegistry& effectRegistry() const;

    const EffectSchemaTable& effectSchemas() const;

    const ThemeCodecContext& codecContext() const;

    template <typename T>
    bool registerWidgetStyle(const QString& id = {}, const QStringList& properties = {}, QString* error = nullptr) {
        return registerWidgetStyle(T::staticMetaObject, id, properties, error);
    }

    template <typename T>
    bool registerWidgetStyle(const QString& id, const QStringList& properties,
                             const QMap<QString, WidgetPropertyRange>& ranges, QString* error = nullptr) {
        return registerWidgetStyle(T::staticMetaObject, id, properties, error, ranges);
    }

    bool registerWidgetStyle(const QMetaObject& meta, const QString& id, const QStringList& properties,
                             QString* error = nullptr, const QMap<QString, WidgetPropertyRange>& ranges = {});
    bool unregisterWidgetStyle(const QString& id);

    template <typename T>
    bool registerPropertyCodec(ThemePropertyCodec codec) {
        return registerPropertyCodec(qMetaTypeId<T>(), std::move(codec));
    }

    template <typename T>
    bool unregisterPropertyCodec() {
        return unregisterPropertyCodec(qMetaTypeId<T>());
    }

    bool registerPropertyCodec(int type, ThemePropertyCodec codec);
    bool unregisterPropertyCodec(int type);
    bool allowsApplicationStyleSheet() const;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

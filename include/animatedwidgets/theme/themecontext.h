#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"

#include <QScopedPointer>

namespace animatedwidgets {

class ThemeManager;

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

    bool allowsApplicationStyleSheet() const;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

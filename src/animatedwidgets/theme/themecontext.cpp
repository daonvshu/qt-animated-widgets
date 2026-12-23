#include "animatedwidgets/theme/themecontext.h"

#include "animatedwidgets/theme/thememanager.h"

namespace animatedwidgets {

struct ThemeContext::Private {
    explicit Private(ThemeContext* owner, bool allowAppQss)
        : allowApplicationStyleSheet(allowAppQss)
        , manager(new ThemeManager(*owner))
    {
    }

    bool allowApplicationStyleSheet = false;
    EffectRegistry effectRegistry;
    RendererRegistry rendererRegistry;
    QScopedPointer<ThemeManager> manager;
};

ThemeContext::ThemeContext(bool allowApplicationStyleSheet)
    : d(new Private(this, allowApplicationStyleSheet))
{
}

ThemeContext::~ThemeContext() {
    if (d && d->manager)
        d->manager->detachAllOnContextDestroy();
}

ThemeContext& ThemeContext::defaultContext() {
    static ThemeContext instance(true);
    return instance;
}

ThemeManager& ThemeContext::themeManager() {
    return *d->manager;
}

const ThemeManager& ThemeContext::themeManager() const {
    return *d->manager;
}

RendererRegistry& ThemeContext::rendererRegistry() {
    return d->rendererRegistry;
}

const RendererRegistry& ThemeContext::rendererRegistry() const {
    return d->rendererRegistry;
}

EffectRegistry& ThemeContext::effectRegistry() {
    return d->effectRegistry;
}

const EffectRegistry& ThemeContext::effectRegistry() const {
    return d->effectRegistry;
}

const EffectSchemaTable& ThemeContext::effectSchemas() const {
    return d->effectRegistry.schemaTable();
}

bool ThemeContext::allowsApplicationStyleSheet() const {
    return d->allowApplicationStyleSheet;
}

} // namespace animatedwidgets

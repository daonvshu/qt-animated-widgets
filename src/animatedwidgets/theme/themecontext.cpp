#include "animatedwidgets/theme/themecontext.h"

#include "animatedwidgets/theme/thememanager.h"

#include <QCoreApplication>
#include <QThread>

namespace animatedwidgets {

namespace {

class ApplicationQssOwnership final {
public:
    static bool isGuiThread() {
        return !QCoreApplication::instance()
            || QThread::currentThread() == QCoreApplication::instance()->thread();
    }

    static ThemeContext*& ownerSlot() {
        static ThemeContext* owner = nullptr;
        return owner;
    }

    static bool& initializedSlot() {
        static bool initialized = false;
        return initialized;
    }

    static ThemeContext*& defaultInstanceSlot() {
        static ThemeContext* defaultInstance = nullptr;
        return defaultInstance;
    }
};

} // namespace

struct ThemeContext::Private {
    explicit Private(ThemeContext* owner)
        : manager(new ThemeManager(*owner))
    {
    }

    EffectRegistry effectRegistry;
    RendererRegistry rendererRegistry;
    QScopedPointer<ThemeManager> manager;
};

ThemeContext::ThemeContext()
    : d(new Private(this))
{
}

ThemeContext::~ThemeContext() {
    if (d && d->manager)
        d->manager->detachAllOnContextDestroy();

    if (ApplicationQssOwnership::ownerSlot() == this) {
        ThemeContext* fallback = ApplicationQssOwnership::defaultInstanceSlot();
        if (fallback == this || QCoreApplication::closingDown())
            ApplicationQssOwnership::ownerSlot() = nullptr;
        else
            ApplicationQssOwnership::ownerSlot() = fallback;
    }
    if (ApplicationQssOwnership::defaultInstanceSlot() == this)
        ApplicationQssOwnership::defaultInstanceSlot() = nullptr;
}

ThemeContext& ThemeContext::defaultContext() {
    static ThemeContext instance;
    ApplicationQssOwnership::defaultInstanceSlot() = &instance;
    if (!ApplicationQssOwnership::initializedSlot()) {
        ApplicationQssOwnership::initializedSlot() = true;
        ApplicationQssOwnership::ownerSlot() = &instance;
    }
    return instance;
}

ThemeContext* ThemeContext::applicationStyleSheetOwner() {
    if (!ApplicationQssOwnership::initializedSlot())
        (void)defaultContext();
    return ApplicationQssOwnership::ownerSlot();
}

bool ThemeContext::setApplicationStyleSheetOwner(ThemeContext* owner) {
    if (!ApplicationQssOwnership::isGuiThread())
        return false;

    ThemeContext* current = applicationStyleSheetOwner();
    if (current == owner)
        return true;

    // Release the previous owner before transferring so baseline B is restored cleanly (R4 / S4-01).
    if (current)
        current->themeManager().releaseApplicationStyleSheet();

    ApplicationQssOwnership::initializedSlot() = true;
    ApplicationQssOwnership::ownerSlot() = owner;
    return true;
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
    return this == applicationStyleSheetOwner();
}

} // namespace animatedwidgets

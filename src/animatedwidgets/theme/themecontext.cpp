#include "animatedwidgets/theme/themecontext.h"

#include "animatedwidgets/theme/thememanager.h"

#include <QCoreApplication>
#include <QThread>
#include <QVariant>

namespace animatedwidgets {

namespace {

class ApplicationQssOwnership final {
public:
    static constexpr const char* kAppQssOwnerProperty = "_aw_appQssOwner";
    static constexpr const char* kAppQssInitializedProperty = "_aw_appQssOwnerInit";

    static bool isGuiThread() {
        return !QCoreApplication::instance()
            || QThread::currentThread() == QCoreApplication::instance()->thread();
    }

    // Store process-wide QSS ownership on QCoreApplication so host executables and dynamically
    // loaded plugin modules that each statically link AnimatedWidgetsWidgets share one authority (S5-09).
    static bool isInitialized() {
        if (QCoreApplication* app = QCoreApplication::instance())
            return app->property(kAppQssInitializedProperty).toBool();
        return fallbackInitialized();
    }

    static ThemeContext* getOwner() {
        if (QCoreApplication* app = QCoreApplication::instance()) {
            const QVariant prop = app->property(kAppQssOwnerProperty);
            if (prop.isValid())
                return reinterpret_cast<ThemeContext*>(prop.value<quintptr>());
            return nullptr;
        }
        return fallbackOwner();
    }

    static void setOwner(ThemeContext* owner) {
        if (QCoreApplication* app = QCoreApplication::instance()) {
            app->setProperty(kAppQssInitializedProperty, true);
            app->setProperty(kAppQssOwnerProperty,
                             QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(owner)));
        }
        fallbackInitialized() = true;
        fallbackOwner() = owner;
    }

    static ThemeContext*& defaultInstanceSlot() {
        static ThemeContext* defaultInstance = nullptr;
        return defaultInstance;
    }

private:
    static ThemeContext*& fallbackOwner() {
        static ThemeContext* owner = nullptr;
        return owner;
    }

    static bool& fallbackInitialized() {
        static bool initialized = false;
        return initialized;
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

    if (ApplicationQssOwnership::getOwner() == this) {
        ThemeContext* fallback = ApplicationQssOwnership::defaultInstanceSlot();
        if (fallback == this || QCoreApplication::closingDown())
            ApplicationQssOwnership::setOwner(nullptr);
        else
            ApplicationQssOwnership::setOwner(fallback);
    }
    if (ApplicationQssOwnership::defaultInstanceSlot() == this)
        ApplicationQssOwnership::defaultInstanceSlot() = nullptr;
}

ThemeContext& ThemeContext::defaultContext() {
    static ThemeContext instance;
    ApplicationQssOwnership::defaultInstanceSlot() = &instance;
    if (!ApplicationQssOwnership::isInitialized())
        ApplicationQssOwnership::setOwner(&instance);
    return instance;
}

ThemeContext* ThemeContext::applicationStyleSheetOwner() {
    if (!ApplicationQssOwnership::isInitialized())
        (void)defaultContext();
    return ApplicationQssOwnership::getOwner();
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

    ApplicationQssOwnership::setOwner(owner);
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

#include "tststage5plugin.h"

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepresets.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <atomic>

namespace {

std::atomic<int> g_livePluginEffects{0};

class PluginCustomButtonRenderer : public animatedwidgets::ButtonRenderer {
public:
    QMarginsF contentInsets(const animatedwidgets::ButtonLayoutOption&) const override {
        return QMarginsF(6.0, 2.0, 6.0, 2.0);
    }
};

class PluginBadgeEffect : public animatedwidgets::VisualEffect {
    Q_OBJECT
    Q_PROPERTY(double intensity READ intensity WRITE setIntensity)

public:
    explicit PluginBadgeEffect(QObject* parent = nullptr)
        : animatedwidgets::VisualEffect(parent)
    {
        ++g_livePluginEffects;
    }

    ~PluginBadgeEffect() override {
        --g_livePluginEffects;
    }

    static QString staticEffectId() {
        return QStringLiteral("testplugin.badge");
    }

    QString effectId() const override {
        return staticEffectId();
    }

    RenderPasses renderPasses() const override {
        return RenderPass::Foreground;
    }

    void paint(QPainter&, RenderPass, const animatedwidgets::SurfaceGeometry&) const override {
    }

    double intensity() const {
        return m_intensity;
    }

    void setIntensity(double value) {
        m_intensity = value;
    }

private:
    double m_intensity = 0.5;
};

} // namespace

Stage5TestThemePlugin::Stage5TestThemePlugin() = default;

Stage5TestThemePlugin::~Stage5TestThemePlugin() {
    detachThemeContext();
}

QString Stage5TestThemePlugin::pluginId() const {
    return QStringLiteral("test.stage5.theme");
}

QString Stage5TestThemePlugin::pluginName() const {
    return QStringLiteral("Stage 5 Theme Test Plugin");
}

QList<animatedwidgets::styleeditor::StyleEditorWidgetType> Stage5TestThemePlugin::widgetTypes() const {
    animatedwidgets::styleeditor::StyleEditorWidgetType item;
    item.id = QStringLiteral("testplugin.filledbutton");
    item.name = QStringLiteral("Plugin Filled Button");
    item.typeName = QStringLiteral("animatedwidgets::FilledButton");
    item.category = QStringLiteral("TestPlugin");
    item.suggestedSize = QSize(140, 40);
    item.create = [self = const_cast<Stage5TestThemePlugin*>(this)](QWidget* parent) -> QWidget* {
        auto* btn = new animatedwidgets::FilledButton(parent);
        btn->setText(QStringLiteral("FromPlugin"));
        self->m_liveWidgets.append(btn);
        return btn;
    };
    item.properties = [](QWidget*) {
        return QList<animatedwidgets::styleeditor::StyleProperty>{};
    };
    return {item};
}

void Stage5TestThemePlugin::attachThemeContext(animatedwidgets::ThemeContext* context) {
    if (m_context == context)
        return;
    detachThemeContext();
    m_context = context;
    if (!m_context)
        return;

    m_context->rendererRegistry().registerButtonRenderer(
        QStringLiteral("testplugin.button"),
        [this](const QVariantMap&) {
            auto renderer = QSharedPointer<const animatedwidgets::ButtonRenderer>(new PluginCustomButtonRenderer);
            for (int i = m_liveRenderers.size() - 1; i >= 0; --i) {
                if (m_liveRenderers.at(i).isNull())
                    m_liveRenderers.removeAt(i);
            }
            m_liveRenderers.append(renderer);
            return renderer;
        });

    m_context->effectRegistry().registerEffect<PluginBadgeEffect>(
        {{QStringLiteral("intensity"), animatedwidgets::EffectPropertyConstraint::range(0.0, 1.0)}});
}

void Stage5TestThemePlugin::detachThemeContext() {
    if (!m_context)
        return;
    m_context->rendererRegistry().unregisterButtonRenderer(QStringLiteral("testplugin.button"));
    m_context->effectRegistry().unregisterEffect(PluginBadgeEffect::staticEffectId());
    m_context = nullptr;
    ++m_detachCount;
    emit themeContextDetached();
}

bool Stage5TestThemePlugin::canUnload() const {
    for (const auto& weakRenderer : m_liveRenderers) {
        if (!weakRenderer.isNull())
            return false;
    }
    if (g_livePluginEffects.load() > 0)
        return false;
    for (const QPointer<QWidget>& widget : m_liveWidgets) {
        if (!widget.isNull())
            return false;
    }
    return true;
}

int Stage5TestThemePlugin::detachCount() const {
    return m_detachCount;
}

quintptr Stage5TestThemePlugin::pluginObservedQssOwner() const {
    return reinterpret_cast<quintptr>(animatedwidgets::ThemeContext::applicationStyleSheetOwner());
}

void Stage5TestThemePlugin::tryOverwriteQAppQssFromPluginDefaultContext() {
    auto& defCtx = animatedwidgets::ThemeContext::defaultContext();
    defCtx.themeManager().setNativeStyleSheetPolicy(animatedwidgets::NativeStyleSheetPolicy::Replace);
    animatedwidgets::Theme hijackTheme =
        animatedwidgets::Theme::create(QStringLiteral("plugin-hijack"), animatedwidgets::ThemePresets::dark());
    hijackTheme.setNativeStyleSheet(QStringLiteral("QPushButton { color: #ff0000; }"));
    if (hijackTheme.isValid())
        defCtx.themeManager().setTheme(hijackTheme);
}

#include "tststage5plugin.moc"

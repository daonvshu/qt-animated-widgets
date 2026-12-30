#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/theme/nativestylesheetpolicy.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QColor>
#include <QEasingCurve>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QVariant>
#include <QVector>

#include <optional>
#include <type_traits>

class QWidget;

namespace animatedwidgets {

class NativeStyleSheetController;
class ThemeContext;
class ThemeScope;

// Non-owning state proxy returned by ThemeScope::hover()/pressed()/... for state-scoped local overrides.
class ThemeScopeGlobalStateProxy : public StateStyleProxy<ThemeScopeGlobalStateProxy, ThemeScope> {
public:
    using Base = StateStyleProxy<ThemeScopeGlobalStateProxy, ThemeScope>;

    ThemeScopeGlobalStateProxy(ThemeScope& storage, StateSet states);

    ThemeScopeGlobalStateProxy(const ThemeScopeGlobalStateProxy&) = delete;
    ThemeScopeGlobalStateProxy(ThemeScopeGlobalStateProxy&&) = delete;
    ThemeScopeGlobalStateProxy& operator=(const ThemeScopeGlobalStateProxy&) = delete;
    ThemeScopeGlobalStateProxy& operator=(ThemeScopeGlobalStateProxy&&) = delete;

    ThemeScopeGlobalStateProxy hover() const;
    ThemeScopeGlobalStateProxy pressed() const;
    ThemeScopeGlobalStateProxy focus() const;
    ThemeScopeGlobalStateProxy checked() const;
    ThemeScopeGlobalStateProxy selected() const;
    ThemeScopeGlobalStateProxy disabled() const;
    ThemeScopeGlobalStateProxy readOnly() const;
    ThemeScopeGlobalStateProxy error() const;

    ThemeScopeGlobalStateProxy& setBackgroundColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setBackgroundColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    ThemeScopeGlobalStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    ThemeScopeGlobalStateProxy& setBackgroundColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setBackgroundColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setSurfaceColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setSurfaceColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setSurfaceColor(const SurfaceFill& fill) &;
    ThemeScopeGlobalStateProxy setSurfaceColor(const SurfaceFill& fill) &&;
    ThemeScopeGlobalStateProxy& setSurfaceColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setSurfaceColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setAccentColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setAccentColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setAccentColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setAccentColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setTextColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setTextColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setTextColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setTextColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setBorderColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setBorderColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setBorderColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setBorderColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setSuccessColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setSuccessColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setSuccessColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setSuccessColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setWarningColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setWarningColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setWarningColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setWarningColor(InheritTag) &&;

    ThemeScopeGlobalStateProxy& setErrorColor(const QColor& color) &;
    ThemeScopeGlobalStateProxy setErrorColor(const QColor& color) &&;
    ThemeScopeGlobalStateProxy& setErrorColor(InheritTag) &;
    ThemeScopeGlobalStateProxy setErrorColor(InheritTag) &&;
};

// Subtree-scoped sparse style overlay or replacement theme owned by its QWidget container.
class ThemeScope : public QObject {
    Q_OBJECT

public:
    using Mode = ScopeMode;

    ~ThemeScope() override;

    static ThemeScope* create(QWidget* root, ThemeContext* explicitContext = nullptr);
    static ThemeScope* create(QWidget* root, const Theme& theme, ThemeContext* explicitContext = nullptr);
    static ThemeScope* find(const QWidget* root);
    static void remove(QWidget* root);

    QWidget* rootWidget() const;
    ThemeContext* context() const;
    ThemeContext* explicitContext() const;
    bool hasExplicitContext() const;
    void setExplicitContext(ThemeContext* context);

    Mode mode() const;
    std::optional<Theme> theme() const;
    ThemeSnapshotPtr themeSnapshot() const;

    // Direct sparse top-level property overrides (batched until the next event loop or explicit apply()).
    ThemeScope& setBackgroundColor(const QColor& color);
    ThemeScope& setBackgroundColor(const SurfaceFill& fill);
    ThemeScope& setBackgroundColor(InheritTag);

    ThemeScope& setSurfaceColor(const QColor& color);
    ThemeScope& setSurfaceColor(const SurfaceFill& fill);
    ThemeScope& setSurfaceColor(InheritTag);

    ThemeScope& setAccentColor(const QColor& color);
    ThemeScope& setAccentColor(InheritTag);

    ThemeScope& setTextColor(const QColor& color);
    ThemeScope& setTextColor(InheritTag);

    ThemeScope& setBorderColor(const QColor& color);
    ThemeScope& setBorderColor(InheritTag);

    ThemeScope& setSuccessColor(const QColor& color);
    ThemeScope& setSuccessColor(InheritTag);

    ThemeScope& setWarningColor(const QColor& color);
    ThemeScope& setWarningColor(InheritTag);

    ThemeScope& setErrorColor(const QColor& color);
    ThemeScope& setErrorColor(InheritTag);

    ThemeScope& setCornerRadius(int radius);
    ThemeScope& setCornerRadius(InheritTag);

    ThemeScope& setBorderWidth(qreal width);
    ThemeScope& setBorderWidth(InheritTag);

    ThemeScope& setAnimationDuration(int milliseconds);
    ThemeScope& setAnimationDuration(InheritTag);

    ThemeScope& setEasingCurve(QEasingCurve::Type curve);
    ThemeScope& setEasingCurve(InheritTag);

    ThemeScope& setHoverIntensity(qreal intensity);
    ThemeScope& setHoverIntensity(InheritTag);

    ThemeScope& setPressedIntensity(qreal intensity);
    ThemeScope& setPressedIntensity(InheritTag);

    ThemeScope& setCheckedIntensity(qreal intensity);
    ThemeScope& setCheckedIntensity(InheritTag);

    ThemeScope& setDisabledOpacity(qreal opacity);
    ThemeScope& setDisabledOpacity(InheritTag);

    ThemeScope& setNativeStyleSheet(const QString& styleSheet);
    ThemeScope& setNativeStyleSheet(InheritTag);

    ThemeScopeGlobalStateProxy hover();
    ThemeScopeGlobalStateProxy pressed();
    ThemeScopeGlobalStateProxy focus();
    ThemeScopeGlobalStateProxy checked();
    ThemeScopeGlobalStateProxy selected();
    ThemeScopeGlobalStateProxy disabled();
    ThemeScopeGlobalStateProxy readOnly();
    ThemeScopeGlobalStateProxy error();

    ThemeScope& setGlobalProperty(const QString& name, const QVariant& value);
    ThemeScope& clearGlobalProperty(const QString& name);
    ThemeScope& setGlobalStateProperty(StateSet states, const QString& name, const QVariant& value);
    ThemeScope& clearGlobalStateProperty(StateSet states, const QString& name);

    template <typename StyleT, typename std::enable_if<std::is_base_of<WidgetStyleTag, StyleT>::value, int>::type = 0>
    ThemeScope& add(const StyleT& style) {
        return addWidgetStyle(style.styleData());
    }

    template <typename EffectT, typename std::enable_if<std::is_base_of<EffectStyleTag, EffectT>::value, int>::type = 0>
    ThemeScope& add(const EffectT& effect) {
        return addEffect(effect.styleData());
    }

    template <typename EffectT, typename std::enable_if<std::is_base_of<EffectStyleTag, EffectT>::value, int>::type = 0>
    ThemeScope& disable() {
        return disableEffect(EffectT::staticEffectId());
    }

    template <typename StyleT, typename std::enable_if<std::is_base_of<WidgetStyleTag, StyleT>::value, int>::type = 0>
    ThemeScope& remove(const QString& role = {}) {
        return removeWidgetStyle(StyleTargetKey::make(StyleT::staticWidgetType(), role));
    }

    template <typename EffectT, typename std::enable_if<std::is_base_of<EffectStyleTag, EffectT>::value, int>::type = 0>
    ThemeScope& remove() {
        return removeEffect(EffectT::staticEffectId());
    }

    template <typename StyleT, typename std::enable_if<std::is_base_of<WidgetStyleTag, StyleT>::value, int>::type = 0>
    bool contains(const QString& role = {}) const {
        return containsWidgetStyle(StyleTargetKey::make(StyleT::staticWidgetType(), role));
    }

    template <typename EffectT, typename std::enable_if<std::is_base_of<EffectStyleTag, EffectT>::value, int>::type = 0>
    bool contains() const {
        return containsEffect(EffectT::staticEffectId());
    }

    ThemeScope& addWidgetStyle(const WidgetStyleData& style);
    ThemeScope& removeWidgetStyle(const StyleTargetKey& target);
    bool containsWidgetStyle(const StyleTargetKey& target) const;

    ThemeScope& addEffect(const EffectStyleData& effect);
    ThemeScope& disableEffect(const QString& effectId);
    ThemeScope& removeEffect(const QString& effectId);
    bool containsEffect(const QString& effectId) const;

    ThemeScope& clear();

    ThemeCommitReport apply();
    bool hasPendingChanges() const;

    NativeStyleSheetPolicy nativeStyleSheetPolicy() const;
    void setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy);
    void syncNativeStyleSheet();
    static void syncNativeStyleSheetsForContext(ThemeContext* context);
    static void syncSubtreeNativeStyleSheets(QWidget* root);

    quint64 revision() const;
    quintptr scopeIdentity() const;
    ThemeSnapshotPtr patchSnapshot() const;
    bool hasLocalOverrides() const;
    ScopeLayerV2 toLayerV2() const;

    ThemeSnapshotPtr effectiveThemeSnapshot() const;
    std::optional<Theme> effectiveTheme() const;

    void handleContextDestroyed(ThemeContext* dyingContext);

signals:
    void changed();
    void nativeStyleSheetConflict(const QString& reason);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    friend class ThemeManager;

    enum class DetachOrigin {
        Remove,
        Destructor
    };

    explicit ThemeScope(QWidget* root, Mode mode, const Theme& theme);
    static ThemeScope* createAndInitialize(QWidget* root, Mode mode, const Theme& theme,
                                           ThemeContext* explicitContext);
    void initializeAfterConstruct(ThemeContext* explicitContext);

    static bool isGuiThread();
    bool isDetached() const;
    void detachFromRoot(DetachOrigin origin, bool notifySubtree);
    void applyReplaceTheme(const Theme& theme);
    void markPatchMutated(bool affectsNativeStyleSheet = false);
    void cancelPendingFlush();
    void scheduleBatchedFlush();
    void syncSelfAndDescendantStyleSheets();
    void emitChanged();
    quint64 committedRevision() const;
    bool committedHiddenSynced() const;
    void markCommitted(quint64 committedRev, bool hiddenSynced);
    bool hasPendingWorkFor(ThemeContext* ctx, bool explicitApply) const;

    bool hasReplaceAncestorInSameContext() const;
    QVector<QPointer<ThemeScope>> collectDescendantInheritScopes(ThemeContext* matchContext) const;
    static void mergeScopeList(QVector<QPointer<ThemeScope>>& target,
                               const QVector<QPointer<ThemeScope>>& addition);
    void syncDescendantInheritStyleSheets();
    static void syncScopeListStyleSheets(const QVector<QPointer<ThemeScope>>& scopes);
    void bindExplicitContext(ThemeContext* context);
    void bumpRevisionTree();
    void bumpDescendantInheritRevisions();
    static QHash<const QWidget*, ThemeScope*>& scopeRegistry();

    QPointer<QWidget> m_root;
    const QWidget* m_registeredKey = nullptr;
    bool m_rootDestroyed = false;
    bool m_removing = false;
    bool m_detached = false;
    QPointer<ThemeManager> m_explicitManager;
    Mode m_mode = Mode::Inherit;
    ThemeSnapshotPtr m_theme;
    Theme m_patch;
    mutable ThemeSnapshotPtr m_patchSnapshot;
    NativeStyleSheetPolicy m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    QScopedPointer<NativeStyleSheetController> m_nativeStyleSheetController;
    quint64 m_revision = 1;
    quint64 m_committedRevision = 0;
    bool m_committedHiddenSynced = false;
    quint64 m_flushToken = 0;
    bool m_flushScheduled = false;
    bool m_hasPendingChanges = false;
};

} // namespace animatedwidgets

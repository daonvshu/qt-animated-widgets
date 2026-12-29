#include "animatedwidgets/style/themedata.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"

#include <QSharedData>

#include <utility>

namespace animatedwidgets {

class ThemeData::Private : public QSharedData {
public:
    Private() = default;

    Private(const Private& other)
        : QSharedData(other)
        , name(other.name)
        , colorScheme(other.colorScheme)
        , nativeStyleSheet(other.nativeStyleSheet)
        , globalProperties(StyleSnapshotUtils::detachedMap(other.globalProperties))
    {
        for (auto it = other.globalStateProperties.constBegin(); it != other.globalStateProperties.constEnd(); ++it)
            globalStateProperties.insert(it.key(), it.value().detachedCopy());

        for (auto it = other.widgetStyles.constBegin(); it != other.widgetStyles.constEnd(); ++it)
            widgetStyles.insert(it.key(), it.value().detachedCopy());

        themeEffects.reserve(other.themeEffects.size());
        for (const EffectStyleData& effect : other.themeEffects)
            themeEffects.append(effect.detachedCopy());
    }

    QString name;
    ColorScheme colorScheme = ColorScheme::Unspecified;
    std::optional<QString> nativeStyleSheet;
    QVariantMap globalProperties;
    QMap<StateSet, StatePropertyBag> globalStateProperties;
    QMap<StyleTargetKey, WidgetStyleData> widgetStyles;
    QVector<EffectStyleData> themeEffects;
};

bool ThemeSnapshot::isValid() const {
    return !m_name.isEmpty();
}

QString ThemeSnapshot::name() const {
    return m_name;
}

ColorScheme ThemeSnapshot::colorScheme() const {
    return m_colorScheme;
}

bool ThemeSnapshot::hasNativeStyleSheet() const {
    return m_nativeStyleSheet.has_value();
}

QString ThemeSnapshot::nativeStyleSheet() const {
    return m_nativeStyleSheet.value_or(QString());
}

const QVariantMap& ThemeSnapshot::globalProperties() const {
    return m_globalProperties;
}

bool ThemeSnapshot::hasGlobalProperty(const QString& name) const {
    return m_globalProperties.contains(name.trimmed());
}

QVariant ThemeSnapshot::globalProperty(const QString& name) const {
    return m_globalProperties.value(name.trimmed());
}

const QMap<StateSet, StatePropertyBag>& ThemeSnapshot::globalStateProperties() const {
    return m_globalStateProperties;
}

bool ThemeSnapshot::hasGlobalStateProperty(StateSet states, const QString& name) const {
    if (states.isEmpty())
        return hasGlobalProperty(name);

    const auto it = m_globalStateProperties.constFind(states);
    if (it == m_globalStateProperties.constEnd())
        return false;
    return it.value().hasProperty(name);
}

QVariant ThemeSnapshot::globalStateProperty(StateSet states, const QString& name) const {
    if (states.isEmpty())
        return globalProperty(name);

    const auto it = m_globalStateProperties.constFind(states);
    if (it == m_globalStateProperties.constEnd())
        return {};
    return it.value().property(name);
}

const QMap<StyleTargetKey, WidgetStyleData>& ThemeSnapshot::widgetStyles() const {
    return m_widgetStyles;
}

const WidgetStyleData* ThemeSnapshot::findWidgetStyle(const StyleTargetKey& target) const {
    const StyleTargetKey normalized = StyleTargetKey::make(target.widgetType, target.role);
    const auto it = m_widgetStyles.constFind(normalized);
    if (it == m_widgetStyles.constEnd())
        return nullptr;
    return &it.value();
}

bool ThemeSnapshot::containsWidgetStyle(const StyleTargetKey& target) const {
    return findWidgetStyle(target) != nullptr;
}

const QVector<EffectStyleData>& ThemeSnapshot::themeEffects() const {
    return m_themeEffects;
}

const EffectStyleData* ThemeSnapshot::findThemeEffect(const QString& effectId) const {
    return EffectStyleData::findInList(m_themeEffects, effectId);
}

bool ThemeSnapshot::containsThemeEffect(const QString& effectId) const {
    return findThemeEffect(effectId) != nullptr;
}

bool ThemeSnapshot::operator==(const ThemeSnapshot& other) const {
    return m_name == other.m_name
        && m_colorScheme == other.m_colorScheme
        && m_nativeStyleSheet == other.m_nativeStyleSheet
        && StyleSnapshotUtils::mapsEqual(m_globalProperties, other.m_globalProperties)
        && m_globalStateProperties == other.m_globalStateProperties
        && m_widgetStyles == other.m_widgetStyles
        && m_themeEffects == other.m_themeEffects;
}

bool ThemeSnapshot::operator!=(const ThemeSnapshot& other) const {
    return !(*this == other);
}

ThemeGlobalStateProxy::ThemeGlobalStateProxy(ThemeData& storage, StateSet states)
    : Base(storage, states)
{
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::hover() const {
    return withState(StyleState::Hover);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::pressed() const {
    return withState(StyleState::Pressed);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::focus() const {
    return withState(StyleState::Focus);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::checked() const {
    return withState(StyleState::Checked);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::selected() const {
    return withState(StyleState::Selected);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::readOnly() const {
    return withState(StyleState::ReadOnly);
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::error() const {
    return withState(StyleState::Error);
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setSurfaceColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::surfaceColor(), WidgetStyleData::encodeFillColor(color));
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setSurfaceColor(const QColor& color) && {
    setSurfaceColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setSurfaceColor(const SurfaceFill& fill) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::surfaceColor(), QVariant::fromValue(fill));
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setSurfaceColor(const SurfaceFill& fill) && {
    setSurfaceColor(fill);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setSurfaceColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::surfaceColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setSurfaceColor(InheritTag) && {
    setSurfaceColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setAccentColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::accentColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setAccentColor(const QColor& color) && {
    setAccentColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setAccentColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::accentColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setAccentColor(InheritTag) && {
    setAccentColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setTextColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setTextColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setBorderColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setBorderColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setSuccessColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::successColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setSuccessColor(const QColor& color) && {
    setSuccessColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setSuccessColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::successColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setSuccessColor(InheritTag) && {
    setSuccessColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setWarningColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::warningColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setWarningColor(const QColor& color) && {
    setWarningColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setWarningColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::warningColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setWarningColor(InheritTag) && {
    setWarningColor(Inherit);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setErrorColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::errorColor(), color);
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setErrorColor(const QColor& color) && {
    setErrorColor(color);
    return rebind();
}

ThemeGlobalStateProxy& ThemeGlobalStateProxy::setErrorColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::errorColor());
    return self();
}

ThemeGlobalStateProxy ThemeGlobalStateProxy::setErrorColor(InheritTag) && {
    setErrorColor(Inherit);
    return rebind();
}

ThemeData::ThemeData()
    : d(new Private)
{
}

ThemeData::ThemeData(const ThemeData& other) = default;

ThemeData::ThemeData(ThemeData&& other) noexcept = default;

ThemeData::~ThemeData() = default;

ThemeData& ThemeData::operator=(const ThemeData& other) = default;

ThemeData& ThemeData::operator=(ThemeData&& other) noexcept = default;

ThemeData ThemeData::create(const QString& name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return {};

    ThemeData theme;
    theme.d->name = StyleSnapshotUtils::detachedString(trimmed);
    return theme;
}

ThemeData ThemeData::create(const QString& name, const ThemeData& base) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || !base.isValid())
        return {};

    ThemeData derived(base);
    derived.d->name = StyleSnapshotUtils::detachedString(trimmed);
    return derived;
}

ThemeData ThemeData::fromSnapshot(const ThemeSnapshotPtr& snapshot) {
    if (!snapshot || !snapshot->isValid())
        return {};

    ThemeData theme;
    theme.d->name = snapshot->m_name;
    theme.d->colorScheme = snapshot->m_colorScheme;
    theme.d->nativeStyleSheet = snapshot->m_nativeStyleSheet;
    theme.d->globalProperties = StyleSnapshotUtils::detachedMap(snapshot->m_globalProperties);

    for (auto it = snapshot->m_globalStateProperties.constBegin();
         it != snapshot->m_globalStateProperties.constEnd(); ++it) {
        theme.d->globalStateProperties.insert(it.key(), it.value().detachedCopy());
    }

    for (auto it = snapshot->m_widgetStyles.constBegin(); it != snapshot->m_widgetStyles.constEnd(); ++it)
        theme.d->widgetStyles.insert(it.key(), it.value().detachedCopy());

    theme.d->themeEffects.reserve(snapshot->m_themeEffects.size());
    for (const EffectStyleData& effect : snapshot->m_themeEffects)
        theme.d->themeEffects.append(effect.detachedCopy());

    return theme;
}

bool ThemeData::isValid() const {
    return d && !d->name.isEmpty();
}

QString ThemeData::name() const {
    return d ? d->name : QString();
}

ColorScheme ThemeData::colorScheme() const {
    return d ? d->colorScheme : ColorScheme::Unspecified;
}

ThemeData& ThemeData::setColorScheme(ColorScheme scheme) & {
    if (!isValid())
        return *this;

    d->colorScheme = scheme;
    return *this;
}

ThemeData&& ThemeData::setColorScheme(ColorScheme scheme) && {
    setColorScheme(scheme);
    return std::move(*this);
}

ThemeData& ThemeData::setColorScheme(InheritTag) & {
    return setColorScheme(ColorScheme::Unspecified);
}

ThemeData&& ThemeData::setColorScheme(InheritTag) && {
    setColorScheme(Inherit);
    return std::move(*this);
}

ThemeGlobalStateProxy ThemeData::hover() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Hover));
}

ThemeGlobalStateProxy ThemeData::pressed() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Pressed));
}

ThemeGlobalStateProxy ThemeData::focus() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Focus));
}

ThemeGlobalStateProxy ThemeData::checked() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Checked));
}

ThemeGlobalStateProxy ThemeData::selected() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Selected));
}

ThemeGlobalStateProxy ThemeData::disabled() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Disabled));
}

ThemeGlobalStateProxy ThemeData::readOnly() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::ReadOnly));
}

ThemeGlobalStateProxy ThemeData::error() & {
    return ThemeGlobalStateProxy(*this, StateSet(StyleState::Error));
}

ThemeData& ThemeData::setBackgroundColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return *this;
}

ThemeData&& ThemeData::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setBackgroundColor(const SurfaceFill& fill) & {
    setGlobalProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return *this;
}

ThemeData&& ThemeData::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return std::move(*this);
}

ThemeData& ThemeData::setBackgroundColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::backgroundColor());
    return *this;
}

ThemeData&& ThemeData::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setSurfaceColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::surfaceColor(), WidgetStyleData::encodeFillColor(color));
    return *this;
}

ThemeData&& ThemeData::setSurfaceColor(const QColor& color) && {
    setSurfaceColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setSurfaceColor(const SurfaceFill& fill) & {
    setGlobalProperty(StylePropertyNames::surfaceColor(), QVariant::fromValue(fill));
    return *this;
}

ThemeData&& ThemeData::setSurfaceColor(const SurfaceFill& fill) && {
    setSurfaceColor(fill);
    return std::move(*this);
}

ThemeData& ThemeData::setSurfaceColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::surfaceColor());
    return *this;
}

ThemeData&& ThemeData::setSurfaceColor(InheritTag) && {
    setSurfaceColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setAccentColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::accentColor(), color);
    return *this;
}

ThemeData&& ThemeData::setAccentColor(const QColor& color) && {
    setAccentColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setAccentColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::accentColor());
    return *this;
}

ThemeData&& ThemeData::setAccentColor(InheritTag) && {
    setAccentColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setTextColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::textColor(), color);
    return *this;
}

ThemeData&& ThemeData::setTextColor(const QColor& color) && {
    setTextColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setTextColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::textColor());
    return *this;
}

ThemeData&& ThemeData::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setBorderColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::borderColor(), color);
    return *this;
}

ThemeData&& ThemeData::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setBorderColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::borderColor());
    return *this;
}

ThemeData&& ThemeData::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setSuccessColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::successColor(), color);
    return *this;
}

ThemeData&& ThemeData::setSuccessColor(const QColor& color) && {
    setSuccessColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setSuccessColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::successColor());
    return *this;
}

ThemeData&& ThemeData::setSuccessColor(InheritTag) && {
    setSuccessColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setWarningColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::warningColor(), color);
    return *this;
}

ThemeData&& ThemeData::setWarningColor(const QColor& color) && {
    setWarningColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setWarningColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::warningColor());
    return *this;
}

ThemeData&& ThemeData::setWarningColor(InheritTag) && {
    setWarningColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setErrorColor(const QColor& color) & {
    setGlobalProperty(StylePropertyNames::errorColor(), color);
    return *this;
}

ThemeData&& ThemeData::setErrorColor(const QColor& color) && {
    setErrorColor(color);
    return std::move(*this);
}

ThemeData& ThemeData::setErrorColor(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::errorColor());
    return *this;
}

ThemeData&& ThemeData::setErrorColor(InheritTag) && {
    setErrorColor(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setCornerRadius(int radius) & {
    setGlobalProperty(StylePropertyNames::cornerRadius(), radius);
    return *this;
}

ThemeData&& ThemeData::setCornerRadius(int radius) && {
    setCornerRadius(radius);
    return std::move(*this);
}

ThemeData& ThemeData::setCornerRadius(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::cornerRadius());
    return *this;
}

ThemeData&& ThemeData::setCornerRadius(InheritTag) && {
    setCornerRadius(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setBorderWidth(qreal width) & {
    setGlobalProperty(StylePropertyNames::borderWidth(), width);
    return *this;
}

ThemeData&& ThemeData::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return std::move(*this);
}

ThemeData& ThemeData::setBorderWidth(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::borderWidth());
    return *this;
}

ThemeData&& ThemeData::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setAnimationDuration(int milliseconds) & {
    setGlobalProperty(StylePropertyNames::animationDuration(), milliseconds);
    return *this;
}

ThemeData&& ThemeData::setAnimationDuration(int milliseconds) && {
    setAnimationDuration(milliseconds);
    return std::move(*this);
}

ThemeData& ThemeData::setAnimationDuration(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::animationDuration());
    return *this;
}

ThemeData&& ThemeData::setAnimationDuration(InheritTag) && {
    setAnimationDuration(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setEasingCurve(QEasingCurve::Type curve) & {
    setGlobalProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));
    return *this;
}

ThemeData&& ThemeData::setEasingCurve(QEasingCurve::Type curve) && {
    setEasingCurve(curve);
    return std::move(*this);
}

ThemeData& ThemeData::setEasingCurve(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::easingCurve());
    return *this;
}

ThemeData&& ThemeData::setEasingCurve(InheritTag) && {
    setEasingCurve(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setHoverIntensity(qreal intensity) & {
    setGlobalProperty(StylePropertyNames::hoverIntensity(), intensity);
    return *this;
}

ThemeData&& ThemeData::setHoverIntensity(qreal intensity) && {
    setHoverIntensity(intensity);
    return std::move(*this);
}

ThemeData& ThemeData::setHoverIntensity(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::hoverIntensity());
    return *this;
}

ThemeData&& ThemeData::setHoverIntensity(InheritTag) && {
    setHoverIntensity(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setPressedIntensity(qreal intensity) & {
    setGlobalProperty(StylePropertyNames::pressedIntensity(), intensity);
    return *this;
}

ThemeData&& ThemeData::setPressedIntensity(qreal intensity) && {
    setPressedIntensity(intensity);
    return std::move(*this);
}

ThemeData& ThemeData::setPressedIntensity(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::pressedIntensity());
    return *this;
}

ThemeData&& ThemeData::setPressedIntensity(InheritTag) && {
    setPressedIntensity(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setCheckedIntensity(qreal intensity) & {
    setGlobalProperty(StylePropertyNames::checkedIntensity(), intensity);
    return *this;
}

ThemeData&& ThemeData::setCheckedIntensity(qreal intensity) && {
    setCheckedIntensity(intensity);
    return std::move(*this);
}

ThemeData& ThemeData::setCheckedIntensity(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::checkedIntensity());
    return *this;
}

ThemeData&& ThemeData::setCheckedIntensity(InheritTag) && {
    setCheckedIntensity(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setDisabledOpacity(qreal opacity) & {
    setGlobalProperty(StylePropertyNames::disabledOpacity(), opacity);
    return *this;
}

ThemeData&& ThemeData::setDisabledOpacity(qreal opacity) && {
    setDisabledOpacity(opacity);
    return std::move(*this);
}

ThemeData& ThemeData::setDisabledOpacity(InheritTag) & {
    clearGlobalProperty(StylePropertyNames::disabledOpacity());
    return *this;
}

ThemeData&& ThemeData::setDisabledOpacity(InheritTag) && {
    setDisabledOpacity(Inherit);
    return std::move(*this);
}

ThemeData& ThemeData::setNativeStyleSheet(const QString& styleSheet) & {
    if (!isValid())
        return *this;

    d->nativeStyleSheet = StyleSnapshotUtils::detachedString(styleSheet);
    return *this;
}

ThemeData&& ThemeData::setNativeStyleSheet(const QString& styleSheet) && {
    setNativeStyleSheet(styleSheet);
    return std::move(*this);
}

ThemeData& ThemeData::setNativeStyleSheet(InheritTag) & {
    if (!isValid())
        return *this;

    d->nativeStyleSheet.reset();
    return *this;
}

ThemeData&& ThemeData::setNativeStyleSheet(InheritTag) && {
    setNativeStyleSheet(Inherit);
    return std::move(*this);
}

void ThemeData::setGlobalProperty(const QString& name, const QVariant& value) {
    if (!isValid())
        return;

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    d->globalProperties.insert(StyleSnapshotUtils::detachedString(trimmed),
                               StyleSnapshotUtils::detachedValue(value));
}

void ThemeData::clearGlobalProperty(const QString& name) {
    if (!isValid())
        return;

    d->globalProperties.remove(name.trimmed());
}

void ThemeData::setGlobalStateProperty(StateSet states, const QString& name, const QVariant& value) {
    if (!isValid())
        return;

    if (states.isEmpty()) {
        setGlobalProperty(name, value);
        return;
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    StatePropertyBag& bag = d->globalStateProperties[states];
    bag.states = states;
    bag.setProperty(trimmed, value);
}

void ThemeData::clearGlobalStateProperty(StateSet states, const QString& name) {
    if (!isValid())
        return;

    if (states.isEmpty()) {
        clearGlobalProperty(name);
        return;
    }

    auto it = d->globalStateProperties.find(states);
    if (it == d->globalStateProperties.end())
        return;

    it.value().clearProperty(name);
    if (it.value().isEmpty())
        d->globalStateProperties.erase(it);
}

ThemeData& ThemeData::addWidgetStyle(const WidgetStyleData& style) & {
    if (!isValid())
        return *this;

    const StyleTargetKey key = StyleTargetKey::make(style.target().widgetType, style.target().role);
    if (!key.isValid())
        return *this;

    WidgetStyleData copy = style.detachedCopy();
    copy.setTarget(key);
    d->widgetStyles.insert(key, std::move(copy));
    return *this;
}

ThemeData&& ThemeData::addWidgetStyle(const WidgetStyleData& style) && {
    addWidgetStyle(style);
    return std::move(*this);
}

bool ThemeData::containsWidgetStyle(const StyleTargetKey& target) const {
    if (!isValid())
        return false;

    const StyleTargetKey key = StyleTargetKey::make(target.widgetType, target.role);
    return key.isValid() && d->widgetStyles.contains(key);
}

bool ThemeData::removeWidgetStyle(const StyleTargetKey& target) {
    if (!isValid())
        return false;

    const StyleTargetKey key = StyleTargetKey::make(target.widgetType, target.role);
    if (!key.isValid())
        return false;

    return d->widgetStyles.remove(key) > 0;
}

ThemeData& ThemeData::addEffect(const EffectStyleData& effect) & {
    if (!isValid())
        return *this;

    EffectStyleData::upsertInOrder(d->themeEffects, effect);
    return *this;
}

ThemeData&& ThemeData::addEffect(const EffectStyleData& effect) && {
    addEffect(effect);
    return std::move(*this);
}

ThemeData& ThemeData::disableEffect(const QString& effectId) & {
    if (!isValid())
        return *this;

    EffectStyleData::upsertInOrder(d->themeEffects, EffectStyleData::disabled(effectId));
    return *this;
}

ThemeData&& ThemeData::disableEffect(const QString& effectId) && {
    disableEffect(effectId);
    return std::move(*this);
}

bool ThemeData::containsEffect(const QString& effectId) const {
    if (!isValid())
        return false;

    return EffectStyleData::findInList(d->themeEffects, effectId) != nullptr;
}

bool ThemeData::removeEffect(const QString& effectId) {
    if (!isValid())
        return false;

    return EffectStyleData::removeFromList(d->themeEffects, effectId);
}

ThemeData& ThemeData::clear() & {
    if (!isValid())
        return *this;

    d->colorScheme = ColorScheme::Unspecified;
    d->nativeStyleSheet.reset();
    d->globalProperties.clear();
    d->globalStateProperties.clear();
    d->widgetStyles.clear();
    d->themeEffects.clear();
    return *this;
}

ThemeData&& ThemeData::clear() && {
    clear();
    return std::move(*this);
}

ThemeSnapshotPtr ThemeData::snapshot() const {
    if (!isValid())
        return {};

    QSharedPointer<ThemeSnapshot> snap(new ThemeSnapshot);
    snap->m_name = d->name;
    snap->m_colorScheme = d->colorScheme;
    snap->m_nativeStyleSheet = d->nativeStyleSheet;
    snap->m_globalProperties = StyleSnapshotUtils::detachedMap(d->globalProperties);

    for (auto it = d->globalStateProperties.constBegin(); it != d->globalStateProperties.constEnd(); ++it)
        snap->m_globalStateProperties.insert(it.key(), it.value().detachedCopy());

    for (auto it = d->widgetStyles.constBegin(); it != d->widgetStyles.constEnd(); ++it)
        snap->m_widgetStyles.insert(it.key(), it.value().detachedCopy());

    snap->m_themeEffects.reserve(d->themeEffects.size());
    for (const EffectStyleData& effect : d->themeEffects)
        snap->m_themeEffects.append(effect.detachedCopy());

    return snap;
}

bool ThemeData::operator==(const ThemeData& other) const {
    if (!isValid() && !other.isValid())
        return true;
    if (d.constData() == other.d.constData())
        return true;
    if (!d || !other.d)
        return false;

    return d->name == other.d->name
        && d->colorScheme == other.d->colorScheme
        && d->nativeStyleSheet == other.d->nativeStyleSheet
        && StyleSnapshotUtils::mapsEqual(d->globalProperties, other.d->globalProperties)
        && d->globalStateProperties == other.d->globalStateProperties
        && d->widgetStyles == other.d->widgetStyles
        && d->themeEffects == other.d->themeEffects;
}

bool ThemeData::operator!=(const ThemeData& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets

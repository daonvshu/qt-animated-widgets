#include "animatedwidgets/theme/internal/widgetpropertybinding.h"

#include "animatedwidgets/theme/customstyles.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QAbstractButton>
#include <QMetaEnum>
#include <QWidget>

namespace animatedwidgets {

bool WidgetPropertyBinding::describe(const QMetaObject& meta, const QStringList& properties,
                                     const ThemeCodecContext& catalog, WidgetStyleSchema& schema, QString* error) {
    schema.className = QString::fromUtf8(meta.className());
    schema.declaredName = WidgetStyleMetadata::name(meta);
    schema.name = schema.declaredName;
    schema.states = StateSet::fromKey(QStringLiteral("hover:pressed:focus:checked:disabled"));
    QStringList allowed = properties;
    QStringList stateful;
    for (const QMetaObject* current = &meta; current && current != &QWidget::staticMetaObject; current = current->superClass()) {
        const QString type = QString::fromUtf8(current->className());
        if (type.startsWith(QStringLiteral("animatedwidgets::"))) {
            const QString shortName = type.section(QStringLiteral("::"), -1);
            if (const auto* native = catalog.widget(shortName); native && native->className.isEmpty()) {
                schema.properties.unite(native->properties);
                schema.stateProperties.unite(native->stateProperties);
                schema.states |= native->states;
            }
        }
        if (properties.isEmpty())
            allowed.append(WidgetStyleMetadata::classInfo(*current, "AW.StyleProperties").split(QLatin1Char(','), Qt::SkipEmptyParts));
        stateful.append(WidgetStyleMetadata::classInfo(*current, "AW.StyleStateProperties").split(QLatin1Char(','), Qt::SkipEmptyParts));
    }

    static const QSet<QString> reserved = {QStringLiteral("states"), QStringLiteral("roles"),
                                           QStringLiteral("effects"), QStringLiteral("renderer")};
    for (const QString& raw : allowed) {
        const QString name = raw.trimmed();
        const QMetaProperty property = meta.property(meta.indexOfProperty(name.toLatin1().constData()));
        if (reserved.contains(name) || !property.isValid() || !property.isReadable() || !property.isWritable()) {
            if (error)
                *error = QStringLiteral("Invalid or reserved style property '%1'").arg(name);
            return false;
        }
        ThemePropertySchema descriptor;
        descriptor.typeId = property.userType();
        if (property.isEnumType()) {
            const QMetaEnum values = property.enumerator();
            descriptor.flags = values.isFlag();
            for (int i = 0; i < values.keyCount(); ++i)
                descriptor.enumValues.insert(QString::fromLatin1(values.key(i)), values.value(i));
        } else if (!catalog.propertyCodec(descriptor.typeId)) {
            if (error)
                *error = QStringLiteral("No property codec registered for '%1'").arg(name);
            return false;
        }
        schema.properties.insert(name);
        schema.extensions.insert(name, descriptor);
    }
    for (const QString& raw : stateful) {
        const QString name = raw.trimmed();
        if (!schema.extensions.contains(name)) {
            if (!properties.isEmpty())
                continue;
            if (error)
                *error = QStringLiteral("State property '%1' must also be a declared property").arg(name);
            return false;
        }
        schema.stateProperties.insert(name);
    }
    return true;
}

bool WidgetPropertyBinding::validateRule(const ThemeCodecContext& catalog, const WidgetStyleSchema& schema, const WidgetStyleData& rule,
                                         QString* field, QString* error) {
    const auto check = [&](const QVariantMap& values, StateSet states) {
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            *field = states.isEmpty() ? it.key() : QStringLiteral("states.%1.%2").arg(states.toKey(), it.key());
            if (!schema.properties.contains(it.key())
                || (!states.isEmpty() && (!schema.stateProperties.contains(it.key()) || !schema.states.containsAll(states)))) {
                *error = QStringLiteral("Property '%1' is not allowed for this selector").arg(it.key());
                return false;
            }
            const auto descriptor = schema.extensions.constFind(it.key());
            if (descriptor != schema.extensions.cend() && !catalog.normalizeProperty(*descriptor, it.value(), nullptr, error))
                return false;
        }
        return true;
    };
    if (!check(rule.baseProperties(), {}))
        return false;
    for (const auto& bag : rule.stateProperties()) {
        if (!check(bag.properties, bag.states))
            return false;
    }
    return true;
}

bool WidgetPropertyBinding::initialize(QWidget* widget, const ThemeCodecContext& catalog,
                                       const QStringList& explicitNames, const QStringList& nativeTypes,
                                       QString* error) {
    const QMetaObject* meta = widget->metaObject();
    WidgetStyleSchema schema;
    const auto* registeredSchema = catalog.widget(catalog.widgetId(QString::fromUtf8(meta->className())));
    if (explicitNames.isEmpty() && registeredSchema) {
        schema = *registeredSchema;
    } else if (!describe(*meta, explicitNames, catalog, schema, error)) {
        return false;
    }
    if (registeredSchema && !explicitNames.isEmpty()) {
        for (auto it = schema.extensions.begin(); it != schema.extensions.end(); ++it) {
            if (registeredSchema->extensions.contains(it.key()))
                it.value() = registeredSchema->extensions.value(it.key());
        }
    }
    m_customTypes.clear();
    if (!explicitId.isEmpty())
        m_customTypes.append(explicitId);
    for (auto* current = meta; current; current = current->superClass()) {
        if (current == &QWidget::staticMetaObject && current != meta)
            break;
        const QString type = QString::fromUtf8(current->className());
        if (type.startsWith(QStringLiteral("animatedwidgets::")) && nativeTypes.contains(type.section(QStringLiteral("::"), -1)))
            break;
        const QString registered = catalog.widgetId(type);
        if (!registered.isEmpty())
            m_customTypes.append(registered);
        m_customTypes.append(WidgetStyleMetadata::name(*current));
        if (current == &QWidget::staticMetaObject)
            break;
    }
    for (const auto& type : nativeTypes) {
        if (const auto* native = catalog.widget(type)) {
            schema.properties.unite(native->properties);
            schema.stateProperties.unite(native->stateProperties);
            schema.states |= native->states;
        }
    }
    types = m_customTypes + nativeTypes;
    types.removeDuplicates();
    QPointer<QWidget> guard(widget);
    QMap<QString, Property> properties;
    for (auto it = schema.extensions.cbegin(); it != schema.extensions.cend(); ++it) {
        if (m_properties.contains(it.key())) {
            properties.insert(it.key(), m_properties.value(it.key()));
            continue;
        }
        const auto prop = meta->property(meta->indexOfProperty(it.key().toLatin1().constData()));
        const QVariant initial = prop.read(widget);
        if (!guard || !initial.isValid()) {
            if (error)
                *error = QStringLiteral("Unable to read initial value of '%1'").arg(it.key());
            return false;
        }
        properties.insert(it.key(), Property{prop, initial, initial});
    }
    // Releasing a context must restore fields whose authorization has been removed.
    for (auto it = m_properties.cbegin(); it != m_properties.cend(); ++it) {
        const auto& old = it.value();
        if (properties.contains(it.key()) || old.locked || old.initial == old.last)
            continue;
        const QVariant current = old.meta.read(widget);
        if (!guard)
            return false;
        if (current == old.last && !old.meta.write(widget, old.initial)) {
            if (error)
                *error = QStringLiteral("Cannot restore '%1'").arg(it.key());
            return false;
        }
        if (!guard)
            return false;
    }
    m_properties = std::move(properties);
    m_schema = std::move(schema);
    return true;
}

bool WidgetPropertyBinding::prepare(QWidget* widget, const StyleResolveInputV2& input, ThemeCodecContext catalog,
                                     QString* field, QString* error) {
    QPointer<QWidget> guard(widget);
    const auto validate = [&](const ThemeSnapshotPtr& snapshot) {
        if (!snapshot)
            return true;
        for (const auto& type : m_customTypes) {
            const auto* base = snapshot->findWidgetStyle(StyleTargetKey::make(type));
            if (base && !validateRule(catalog, m_schema, *base, field, error))
                return false;
            if (!input.role.isEmpty()) {
                const auto* role = snapshot->findWidgetStyle(StyleTargetKey::make(type, input.role));
                if (role && !validateRule(catalog, m_schema, *role, field, error))
                    return false;
            }
        }
        return true;
    };
    int firstLayer = 0;
    bool replaced = false;
    for (int i = 0; i < input.scopes.size(); ++i) {
        if (input.scopes.at(i).mode == ScopeMode::Replace) {
            firstLayer = i;
            replaced = true;
        }
    }
    if (!replaced && !validate(input.globalTheme))
        return false;
    for (int i = firstLayer; i < input.scopes.size(); ++i) {
        const auto& scope = input.scopes.at(i);
        if (!validate(scope.replaceTheme) || !validate(scope.patch))
            return false;
    }
    if (!guard)
        return false;
    for (auto& property : m_properties) {
        if (!property.locked && !property.restoring) {
            const QVariant value = property.meta.read(widget);
            if (!guard)
                return false;
            if (value != property.last)
                property.locked = true;
        }
    }
    return true;
}

AdapterApplyResult WidgetPropertyBinding::apply(ThemeBinding* binding, const ResolvedStyleV2& target, QString* error) {
    if (m_properties.isEmpty())
        return AdapterApplyResult::Unchanged;
    auto* widget = binding->widget();
    QPointer<ThemeBinding> owner(binding);
    QPointer<ThemeManager> manager(&binding->context()->themeManager());
    const auto revision = manager->context().codecContext().revision();
    const auto current = [&] {
        return manager && binding->context() == &manager->context() && manager->context().codecContext().revision() == revision;
    };
    StateSet states;
    if (!widget->isEnabled())
        states |= StyleState::Disabled;
    if (widget->hasFocus())
        states |= StyleState::Focus;
    if (widget->underMouse())
        states |= StyleState::Hover;
    if (const auto* button = qobject_cast<const QAbstractButton*>(widget)) {
        if (button->isDown())
            states |= StyleState::Pressed;
        if (button->isChecked())
            states |= StyleState::Checked;
    }
    QPointer<QWidget> guard(widget);
    bool changed = false;
    for (auto it = m_properties.begin(); it != m_properties.end(); ++it) {
        if (!current())
            break;
        Property& property = it.value();
        if (property.locked)
            continue;
        const StateSet query = m_schema.stateProperties.contains(it.key()) ? states : StateSet();
        const QVariant value = target.property(it.key(), query);
        QVariant next = property.initial;
        if (value.isValid()) {
            const auto descriptor = m_schema.extensions.value(it.key());
            if (!manager->context().codecContext().normalizeProperty(descriptor, value, &next, error))
                return AdapterApplyResult::PrecheckFailed;
            if (!owner || !guard)
                return AdapterApplyResult::Destroyed;
            if (!current())
                break;
        }
        const QVariant before = property.meta.read(widget);
        if (!owner || !guard)
            return AdapterApplyResult::Destroyed;
        if (!current())
            break;
        if (!property.restoring && before != property.last) {
            property.locked = true;
            continue;
        }
        property.restoring = false;
        if (before == next) {
            property.last = before;
            continue;
        }
        const bool ok = property.meta.write(widget, next);
        if (!owner || !guard)
            return AdapterApplyResult::Destroyed;
        if (!ok) {
            *error = QStringLiteral("Writing property '%1' failed").arg(it.key());
            return AdapterApplyResult::ApplyFailed;
        }
        const QVariant written = property.meta.read(widget);
        if (!owner || !guard)
            return AdapterApplyResult::Destroyed;
        property.last = written;
        changed = true;
    }
    return changed ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
}

bool WidgetPropertyBinding::validateValue(const QString& name, const QVariant& value, QString* error) const {
    const auto descriptor = m_schema.extensions.constFind(name);
    if (descriptor == m_schema.extensions.cend()) {
        if (error)
            *error = QStringLiteral("Property '%1' is not declared").arg(name);
        return false;
    }
    return descriptor->normalize(value, nullptr, error);
}

bool WidgetPropertyBinding::stateful() const {
    return !m_properties.isEmpty() && !m_schema.stateProperties.isEmpty();
}

bool WidgetPropertyBinding::hasOverrides() const {
    for (const auto& property : m_properties) {
        if (property.locked)
            return true;
    }
    return false;
}

void WidgetPropertyBinding::resetOverrides() {
    for (auto& property : m_properties) {
        property.locked = false;
        property.restoring = true;
    }
}

void WidgetPropertyBinding::release(const QString& name) {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        it->locked = false;
        it->restoring = true;
    }
}

} // namespace animatedwidgets

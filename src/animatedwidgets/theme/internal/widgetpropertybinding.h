#pragma once

#include "animatedwidgets/style/themecodeccontext.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QMetaProperty>

namespace animatedwidgets {

// Per-widget extension state. Standard widget adapters retain ownership of their native fields.
class WidgetPropertyBinding final : public IThemeStyleAdapter {
public:
    static bool describe(const QMetaObject& meta, const QStringList& properties, const ThemeCodecContext& catalog,
                         WidgetStyleSchema& schema, QString* error);
    static bool validateRule(const ThemeCodecContext& catalog, const WidgetStyleSchema& schema, const WidgetStyleData& rule,
                             QString* field, QString* error);

    bool initialize(QWidget* widget, const ThemeCodecContext& catalog, const QStringList& explicitNames,
                    const QStringList& nativeTypes, QString* error);
    bool prepare(QWidget* widget, const StyleResolveInputV2& input, ThemeCodecContext catalog,
                 QString* field, QString* error);
    AdapterApplyResult apply(ThemeBinding* binding, const ResolvedStyleV2& target, QString* error);
    bool validateValue(const QString& name, const QVariant& value, QString* error) const;
    bool stateful() const;
    bool hasOverrides() const;
    void resetOverrides();
    void release(const QString& name);
    bool empty() const { return m_properties.isEmpty(); }
    QString explicitId;
    QStringList types;

    ThemeWidgetDefaults captureThemeDefaults() const override { return {}; }
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2&, const StyleDiffV2&,
                                          const StyleApplyOptions&, QString*) override {
        return AdapterApplyResult::Unchanged;
    }

private:
    struct Property {
        QMetaProperty meta;
        QVariant initial;
        QVariant last;
        bool locked = false;
        bool restoring = false;
    };
    WidgetStyleSchema m_schema;
    QMap<QString, Property> m_properties;
    QStringList m_customTypes;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/styleprimitives.h"

#include <QJsonValue>
#include <QMap>
#include <QSet>

#include <functional>
#include <map>
#include <optional>
#include <typeindex>

namespace animatedwidgets {

struct ThemePropertySchema {
    int typeId = QMetaType::UnknownType;
    QMap<QString, int> enumValues;
    bool flags = false;
    std::optional<double> minimum;
    std::optional<double> maximum;

    bool normalize(const QVariant& value, QVariant* result, QString* error = nullptr) const;
};

struct WidgetStyleSchema {
    QString name;
    QString className;
    QString declaredName;
    QSet<QString> properties;
    QSet<QString> stateProperties;
    StateSet states;
    QMap<QString, ThemePropertySchema> extensions;
};

struct ThemePropertyCodec {
    std::function<QJsonValue(const QVariant&)> encode;
    std::function<QVariant(const QJsonValue&, QString*)> decode;
};

// A context-local catalog of serializable identifiers and property contracts. No widget factories are retained.
class ThemeCodecContext {
public:
    static const ThemeCodecContext& builtIn();
    bool normalizeProperty(const ThemePropertySchema& schema, const QVariant& value,
                           QVariant* result, QString* error) const;

    const EffectSchemaTable& effectSchemas() const;
    void setEffectSchemas(const EffectSchemaTable& schemas);

    const WidgetStyleSchema* widget(const QString& name) const;
    QString widgetId(const QString& className) const;
    QStringList widgetIds() const;
    bool registerWidget(const WidgetStyleSchema& schema, QString* error = nullptr);
    bool unregisterWidget(const QString& name);

    bool registerRenderer(const QString& id, const QString& family, std::optional<std::type_index> type,
                          QString* error = nullptr);
    bool unregisterRenderer(const QString& id);
    QString rendererId(std::type_index type) const;
    std::optional<std::type_index> rendererType(const QString& id) const;
    QString rendererFamily(const QString& id) const;

    bool registerPropertyCodec(int typeId, ThemePropertyCodec codec);
    bool unregisterPropertyCodec(int typeId);
    const ThemePropertyCodec* propertyCodec(int typeId) const;
    quint64 revision() const;

private:
    void populateBuiltIns();
    void populatePropertyCodecs();

    EffectSchemaTable m_effectSchemas;
    QMap<QString, WidgetStyleSchema> m_widgets;
    QMap<QString, QString> m_widgetIds;
    QMap<QString, QString> m_aliases;
    QMap<QString, QString> m_rendererFamilies;
    std::map<std::type_index, QString> m_rendererIds;
    std::map<QString, std::type_index> m_rendererTypes;
    QMap<int, ThemePropertyCodec> m_codecs;
    quint64 m_revision = 0;
};

} // namespace animatedwidgets

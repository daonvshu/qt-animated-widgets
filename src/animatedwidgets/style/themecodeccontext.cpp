#include "animatedwidgets/style/themecodeccontext.h"

#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QJsonArray>
#include <QPointF>
#include <QSize>
#include <QtMath>

#include <limits>
#include <utility>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
Q_DECLARE_METATYPE(QMargins)
#endif

namespace animatedwidgets {

bool ThemePropertySchema::normalize(const QVariant& value, QVariant* result, QString* error) const {
    const auto reject = [error](const QString& reason) {
        if (error)
            *error = reason;
        return false;
    };
    QVariant normalized = value;
    if (typeId == QMetaType::QColor && value.userType() == qMetaTypeId<SurfaceFill>()) {
        const auto fill = value.value<SurfaceFill>();
        if (fill.type() != SurfaceFill::Type::Solid || !fill.solidColor().isValid())
            return reject(QStringLiteral("Expected a solid color"));
        QColor color = fill.solidColor();
        color.setAlphaF(color.alphaF() * fill.opacity());
        if (result)
            *result = color;
        return true;
    }
    if (!enumValues.isEmpty()) {
        if (value.userType() != typeId && value.userType() != QMetaType::Int)
            return reject(QStringLiteral("Expected an enum or flag value"));
        const int code = value.toInt();
        if (flags) {
            int mask = 0;
            for (int allowed : enumValues)
                mask |= allowed;
            if ((code & ~mask) != 0)
                return reject(QStringLiteral("Flags contain undeclared bits"));
        } else if (!enumValues.values().contains(code)) {
            return reject(QStringLiteral("Undeclared enum value"));
        }
        normalized = code;
    } else if (typeId == QMetaType::Int || typeId == QMetaType::Double || typeId == QMetaType::Float) {
        if (value.userType() != QMetaType::Int && value.userType() != QMetaType::Double
            && value.userType() != QMetaType::Float)
            return reject(QStringLiteral("Expected a numeric value"));
        const double number = value.toDouble();
        if (!qIsFinite(number) || (minimum && number < *minimum) || (maximum && number > *maximum))
            return reject(QStringLiteral("Numeric value is out of range"));
        if (typeId == QMetaType::Int) {
            if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()
                || number != int(number))
                return reject(QStringLiteral("Expected an integer"));
            normalized = int(number);
        } else if (typeId == QMetaType::Float) {
            if (qAbs(number) > std::numeric_limits<float>::max())
                return reject(QStringLiteral("Value exceeds float precision range"));
            normalized = float(number);
        } else {
            normalized = number;
        }
    } else if (value.userType() != typeId || !value.isValid()) {
        return reject(QStringLiteral("Property type mismatch"));
    } else if (typeId == QMetaType::QColor && !value.value<QColor>().isValid()) {
        return reject(QStringLiteral("Invalid color"));
    }
    if (result)
        *result = normalized;
    return true;
}

const ThemeCodecContext& ThemeCodecContext::builtIn() {
    static const ThemeCodecContext catalog = [] {
        ThemeCodecContext data;
        data.populateBuiltIns();
        return data;
    }();
    return catalog;
}

void ThemeCodecContext::populateBuiltIns() {
    m_effectSchemas = EffectSchemaTable::builtIn();
    const auto add = [this](const QString& types, const QString& fields, const QString& stateFields,
                            const QString& states) {
        WidgetStyleSchema schema;
        for (const QString& field : fields.split(QLatin1Char(' '), Qt::SkipEmptyParts))
            schema.properties.insert(field);
        for (const QString& field : stateFields.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            schema.stateProperties.insert(field);
            schema.properties.insert(field);
        }
        schema.states = StateSet::fromKey(states);
        for (const QString& type : types.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            schema.name = type;
            m_widgets.insert(type, schema);
        }
    };
    const QString surface = QStringLiteral("backgroundColor borderColor borderWidth");
    const QString colors = surface + QStringLiteral(" textColor");
    const QString geometry = QStringLiteral("cornerRadius animationDuration easingCurve disabledOpacity");
    const QString buttonStates = QStringLiteral("hover:pressed:focus:checked:disabled");
    add(QStringLiteral("Button FilledButton OutlineButton BorderedButton HoverButton FilledIconButton "
                       "OutlineIconButton BorderedIconButton HoverIconButton"),
        geometry + QStringLiteral(" hoverIntensity pressedIntensity checkedIntensity iconHint iconSpacing"),
        colors, buttonStates);
    const QString inputStates = QStringLiteral("hover:focus:readonly:error:disabled");
    const QString input = geometry + QStringLiteral(" contentPadding hoverIntensity iconHint");
    add(QStringLiteral("Input LineEdit PlainTextEdit TextEdit TextBrowser"), input, colors, inputStates);
    const QString icons = input + QStringLiteral(" leadingIconHint trailingIconHint leadingIconColor leadingIconHoverColor "
        "leadingIconPressedColor leadingIconDisabledColor leadingIconHoverBackground leadingIconPressedBackground "
        "leadingIconDisabledBackground trailingIconColor trailingIconHoverColor trailingIconPressedColor "
        "trailingIconDisabledColor trailingIconHoverBackground trailingIconPressedBackground trailingIconDisabledBackground");
    const QString search = QStringLiteral(" highlightEnabled highlightColor highlightBold");
    add(QStringLiteral("IconLineEdit PasswordLineEdit"), icons, colors, inputStates);
    add(QStringLiteral("SearchLineEdit"), icons + search, colors, inputStates);
    add(QStringLiteral("SpinBox DoubleSpinBox"), input + QStringLiteral(" stepButtonColor stepButtonHoverColor "
        "stepButtonPressedColor stepButtonDisabledColor stepButtonHoverBackground stepButtonPressedBackground "
        "stepButtonDisabledBackground"), colors, inputStates);
    const QString composite = surface + QStringLiteral(" dividerColor");
    add(QStringLiteral("CompositeInput CompositeLineEdit CompositePlainTextEdit CompositeSpinBox CompositeDoubleSpinBox"),
        input, composite, inputStates);
    const QString combo = input + QStringLiteral(" itemIconHint arrowIconHint");
    add(QStringLiteral("ComboBox HierarchicalComboBox CascaderComboBox"), combo, colors, inputStates);
    add(QStringLiteral("TreeComboBox SearchComboBox"), combo + search, colors, inputStates);
    add(QStringLiteral("CreatableComboBox"), combo + search + QStringLiteral(" createButtonContentColor "
        "createButtonHoverContentColor createButtonPressedContentColor createButtonHoverBackground "
        "createButtonPressedBackground createButtonCornerRadius"), colors, inputStates);
    add(QStringLiteral("CompositeComboBox"), combo, composite, inputStates);
    add(QStringLiteral("MultiSelectComboBox"), input + QStringLiteral(" tagBackgroundColor tagBorderColor tagTextColor "
        "tagCornerRadius tagBorderWidth tagIconHint clearButtonColor clearButtonHoverColor clearButtonPressedColor "
        "clearButtonHoverBackground clearButtonPressedBackground clearIconHint arrowColor arrowHoverColor "
        "arrowHoverBackground arrowIconHint popupIconHint"), composite, inputStates);
    const QString selection = QStringLiteral("checkedIconColor uncheckedIconColor textColor");
    add(QStringLiteral("Selection RadioButton"), geometry + QStringLiteral(" iconHint"), selection, buttonStates);
    add(QStringLiteral("CheckBox"), geometry + QStringLiteral(" iconHint"),
        selection + QStringLiteral(" partiallyCheckedIconColor"), buttonStates);
    const QString disabled = QStringLiteral("disabled");
    add(QStringLiteral("ShadowWidget"), QStringLiteral("disabledOpacity"), {}, disabled);
    add(QStringLiteral("CardBox"), QStringLiteral("contentPadding cornerRadius disabledOpacity"), surface, disabled);
    const QString menuStates = QStringLiteral("hover:selected:disabled");
    add(QStringLiteral("Popup BasePopupDlg"), QStringLiteral("cornerRadius disabledOpacity"), colors, menuStates);
    const QString menu = QStringLiteral("cornerRadius disabledOpacity listBackgroundColor itemBackgroundColor "
        "itemSelectedBold separatorColor groupTitleColor iconHint");
    add(QStringLiteral("PopupMenu ComboListPopup CascaderPopupMenu"), menu, colors, menuStates);
    add(QStringLiteral("SearchPopupMenu TreePopupMenu"), menu + search, colors, menuStates);
    add(QStringLiteral("Calendar"), QStringLiteral("cornerRadius disabledOpacity iconHint adjacentMonthTextColor "
        "weekdayBackgroundColor weekdayTextColor rangeBackgroundColor todayBorderColor todayBorderWidth dateCornerRadius "
        "navigationColor navigationHoverColor actionBackgroundColor actionTextColor separatorColor"), colors, menuStates);
    add(QStringLiteral("Slider Slider2 RangeSlider"), QStringLiteral("animationDuration disabledOpacity focusRingColor "
        "tooltipBackgroundColor tooltipTextColor"), QStringLiteral("backgroundColor trackColor handleColor borderColor "
        "textColor tickColor markDotColor markDotBorderColor"), buttonStates);
    add(QStringLiteral("ProgressBar ProgressBar2"), QStringLiteral("cornerRadius borderWidth animationDuration disabledOpacity "
        "successProgressColor warningProgressColor errorProgressColor bufferColor insideTextColor"),
        QStringLiteral("backgroundColor progressColor borderColor textColor"), disabled);
    add(QStringLiteral("ScrollBar"), QStringLiteral("cornerRadius animationDuration disabledOpacity"),
        QStringLiteral("backgroundColor"), QStringLiteral("hover:pressed:disabled"));
    add(QStringLiteral("Switch"), QStringLiteral("animationDuration disabledOpacity"),
        QStringLiteral("backgroundColor thumbColor textColor"), buttonStates);
    add(QStringLiteral("Label IconLabel"), {}, QStringLiteral("textColor"), disabled);
    add(QStringLiteral("ClickableIconLabel"), QStringLiteral("animationDuration"), QStringLiteral("textColor"),
        QStringLiteral("hover:pressed:checked:disabled"));
    add(QStringLiteral("MultilineLabel MarqueeLabel"), {}, QStringLiteral("backgroundColor textColor"), disabled);
    add(QStringLiteral("Tag TagWidget"), QStringLiteral("cornerRadius borderWidth iconHint disabledOpacity"),
        QStringLiteral("backgroundColor borderColor textColor"), disabled);
    populatePropertyCodecs();
}

void ThemeCodecContext::populatePropertyCodecs() {
    for (const int type : {QMetaType::Bool, QMetaType::Int, QMetaType::Double, QMetaType::Float, QMetaType::QString}) {
        registerPropertyCodec(type, {
            [](const QVariant& v) { return QJsonValue::fromVariant(v); },
            [type](const QJsonValue& json, QString* error) {
                ThemePropertySchema schema;
                schema.typeId = type;
                QVariant result;
                schema.normalize(json.isDouble() ? QVariant(json.toDouble()) : json.toVariant(), &result, error);
                return result;
            }});
    }
    registerPropertyCodec(QMetaType::QColor, {
        [](const QVariant& v) { return QJsonValue(v.value<QColor>().name(QColor::HexArgb)); },
        [](const QJsonValue& json, QString*) {
            const QString text = json.toString();
            const QColor color(text);
            return (text.size() == 7 || text.size() == 9) && text.startsWith(QLatin1Char('#')) && color.isValid()
                ? QVariant(color) : QVariant();
        }});
    registerPropertyCodec(qMetaTypeId<SurfaceFill>(), {
        [](const QVariant& v) { return QJsonValue(v.value<SurfaceFill>().toCssString()); },
        [](const QJsonValue& json, QString*) {
            bool ok = false;
            const auto fill = SurfaceFill::fromCssString(json.toString(), &ok);
            return ok ? QVariant::fromValue(fill) : QVariant();
        }});
    const int margins = qMetaTypeId<QMargins>();
    for (const int type : {int(QMetaType::QPoint), int(QMetaType::QPointF), int(QMetaType::QSize), margins}) {
        registerPropertyCodec(type, {
            [type, margins](const QVariant& value) -> QJsonValue {
                if (type == margins) {
                    const QMargins m = value.value<QMargins>();
                    return QJsonArray{m.left(), m.top(), m.right(), m.bottom()};
                }
                if (type == QMetaType::QSize)
                    return QJsonArray{value.toSize().width(), value.toSize().height()};
                const QPointF point = value.toPointF();
                return QJsonArray{point.x(), point.y()};
            },
            [type, margins](const QJsonValue& json, QString*) -> QVariant {
                const auto array = json.toArray();
                if (array.size() != (type == margins ? 4 : 2))
                    return {};
                for (const auto& element : array) {
                    if (!element.isDouble() || !qIsFinite(element.toDouble())
                        || (type != QMetaType::QPointF && element.toInt() != element.toDouble()))
                        return {};
                }
                if (type == margins)
                    return QVariant::fromValue(QMargins(array[0].toInt(), array[1].toInt(), array[2].toInt(), array[3].toInt()));
                if (type == QMetaType::QSize)
                    return QSize(array[0].toInt(), array[1].toInt());
                if (type == QMetaType::QPoint)
                    return QPoint(array[0].toInt(), array[1].toInt());
                return QPointF(array[0].toDouble(), array[1].toDouble());
            }});
    }
}

const EffectSchemaTable& ThemeCodecContext::effectSchemas() const {
    return m_effectSchemas;
}

void ThemeCodecContext::setEffectSchemas(const EffectSchemaTable& schemas) {
    m_effectSchemas = schemas;
    ++m_revision;
}

const WidgetStyleSchema* ThemeCodecContext::widget(const QString& name) const {
    const auto it = m_widgets.constFind(m_aliases.value(name, name));
    return it == m_widgets.cend() ? nullptr : &it.value();
}

QString ThemeCodecContext::widgetId(const QString& className) const {
    return m_widgetIds.value(className);
}

QStringList ThemeCodecContext::widgetIds() const {
    return m_widgets.keys();
}

bool ThemeCodecContext::registerWidget(const WidgetStyleSchema& schema, QString* error) {
    const auto* previous = widget(schema.name);
    const auto* declared = widget(schema.declaredName);
    if (schema.name.trimmed().isEmpty() || schema.className.isEmpty()
        || (previous && previous->className != schema.className)
        || (declared && declared->className != schema.className)
        || (m_widgetIds.contains(schema.className) && m_widgetIds.value(schema.className) != schema.name)) {
        if (error)
            *error = QStringLiteral("Conflicting widget style ID or class '%1'").arg(schema.name);
        return false;
    }
    m_widgets.insert(schema.name, schema);
    m_widgetIds.insert(schema.className, schema.name);
    if (!schema.declaredName.isEmpty() && schema.declaredName != schema.name)
        m_aliases.insert(schema.declaredName, schema.name);
    ++m_revision;
    return true;
}

bool ThemeCodecContext::unregisterWidget(const QString& name) {
    const auto it = m_widgets.find(name);
    if (it == m_widgets.end() || it->className.isEmpty())
        return false;
    m_widgetIds.remove(it->className);
    m_aliases.remove(it->declaredName);
    m_widgets.erase(it);
    ++m_revision;
    return true;
}

bool ThemeCodecContext::registerRenderer(const QString& id, const QString& family,
                                          std::optional<std::type_index> type, QString* error) {
    const auto existing = rendererType(id);
    if (id.trimmed().isEmpty() || family.isEmpty()
        || (m_rendererFamilies.contains(id) && m_rendererFamilies.value(id) != family)
        || (m_rendererFamilies.contains(id) && existing != type) || (type && !rendererId(*type).isEmpty() && rendererId(*type) != id)) {
        if (error)
            *error = QStringLiteral("Conflicting renderer ID or type '%1'").arg(id);
        return false;
    }
    m_rendererFamilies.insert(id, family);
    if (type) {
        m_rendererIds.insert_or_assign(*type, id);
        m_rendererTypes.insert_or_assign(id, *type);
    }
    ++m_revision;
    return true;
}

bool ThemeCodecContext::unregisterRenderer(const QString& id) {
    if (!m_rendererFamilies.remove(id))
        return false;
    if (const auto type = rendererType(id)) {
        m_rendererIds.erase(*type);
        m_rendererTypes.erase(id);
    }
    ++m_revision;
    return true;
}

QString ThemeCodecContext::rendererId(std::type_index type) const {
    const auto it = m_rendererIds.find(type);
    return it == m_rendererIds.end() ? QString() : it->second;
}

std::optional<std::type_index> ThemeCodecContext::rendererType(const QString& id) const {
    const auto it = m_rendererTypes.find(id);
    return it == m_rendererTypes.end() ? std::nullopt : std::optional<std::type_index>(it->second);
}

QString ThemeCodecContext::rendererFamily(const QString& id) const {
    return m_rendererFamilies.value(id);
}

bool ThemeCodecContext::registerPropertyCodec(int typeId, ThemePropertyCodec codec) {
    if (typeId == QMetaType::UnknownType || !codec.encode || !codec.decode)
        return false;
    m_codecs.insert(typeId, std::move(codec));
    ++m_revision;
    return true;
}

bool ThemeCodecContext::unregisterPropertyCodec(int typeId) {
    if (!m_codecs.remove(typeId))
        return false;
    ++m_revision;
    return true;
}

const ThemePropertyCodec* ThemeCodecContext::propertyCodec(int typeId) const {
    const auto it = m_codecs.constFind(typeId);
    return it == m_codecs.cend() ? nullptr : &it.value();
}

quint64 ThemeCodecContext::revision() const {
    return m_revision;
}

} // namespace animatedwidgets

#include "animatedwidgets/style/themecodec.h"

#include "animatedwidgets/style/styleresolverv2.h"

#include <QFile>
#include <QSaveFile>

#include <QJsonArray>
#include <QJsonParseError>
#include <QMetaEnum>

#include <cmath>
#include <limits>
#include <utility>

namespace animatedwidgets {

namespace {

struct CodecErrorSink {
    QString themeId;
    QVector<StyleValidationError> errors;

    void add(const QString& selector, const QString& field, const QString& effectId,
             const QString& message) {
        StyleValidationError err;
        err.themeId = themeId;
        err.selector = selector;
        err.field = field;
        err.effectId = effectId;
        err.path = field;
        err.message = message;
        errors.append(std::move(err));
    }

    bool hasErrors() const {
        return !errors.isEmpty();
    }
};

class CodecPrimitives final {
public:
    static QString encodeColor(const QColor& color) {
        if (!color.isValid())
            return {};
        return color.alpha() == 255 ? color.name(QColor::HexRgb) : color.name(QColor::HexArgb);
    }

    static bool decodeColor(const QJsonValue& value, QColor* out) {
        if (!value.isString())
            return false;
        const QString text = value.toString().trimmed();
        if (text.isEmpty())
            return false;
        if (text.compare(QStringLiteral("transparent"), Qt::CaseInsensitive) == 0) {
            *out = Qt::transparent;
            return true;
        }
        const QColor parsed(text);
        if (!parsed.isValid())
            return false;
        *out = parsed;
        return true;
    }

    static bool decodeInt(const QJsonValue& value, int* out) {
        if (!value.isDouble())
            return false;
        const double raw = value.toDouble();
        if (!std::isfinite(raw) || std::trunc(raw) != raw)
            return false;
        if (raw < double(std::numeric_limits<int>::min()) || raw > double(std::numeric_limits<int>::max()))
            return false;
        *out = static_cast<int>(raw);
        return true;
    }

    static bool decodeReal(const QJsonValue& value, qreal* out) {
        if (!value.isDouble())
            return false;
        const double raw = value.toDouble();
        if (!std::isfinite(raw))
            return false;
        *out = raw;
        return true;
    }

    static QJsonObject encodePoint(const QPoint& pt) {
        QJsonObject obj;
        obj.insert(QStringLiteral("x"), pt.x());
        obj.insert(QStringLiteral("y"), pt.y());
        return obj;
    }

    static bool decodePoint(const QJsonValue& value, QPoint* out) {
        if (!value.isObject())
            return false;
        const QJsonObject obj = value.toObject();
        int x = 0;
        int y = 0;
        if (!decodeInt(obj.value(QStringLiteral("x")), &x) || !decodeInt(obj.value(QStringLiteral("y")), &y))
            return false;
        *out = QPoint(x, y);
        return true;
    }

    static QJsonObject encodePointF(const QPointF& pt) {
        QJsonObject obj;
        obj.insert(QStringLiteral("x"), pt.x());
        obj.insert(QStringLiteral("y"), pt.y());
        return obj;
    }

    static bool decodePointF(const QJsonValue& value, QPointF* out) {
        if (!value.isObject())
            return false;
        const QJsonObject obj = value.toObject();
        qreal x = 0.0;
        qreal y = 0.0;
        if (!decodeReal(obj.value(QStringLiteral("x")), &x) || !decodeReal(obj.value(QStringLiteral("y")), &y))
            return false;
        *out = QPointF(x, y);
        return true;
    }

    static QString easingCurveToString(QEasingCurve::Type type) {
        const QMetaEnum meta = QMetaEnum::fromType<QEasingCurve::Type>();
        if (const char* key = meta.valueToKey(static_cast<int>(type)))
            return QString::fromLatin1(key);
        return QString::number(static_cast<int>(type));
    }

    static bool decodeEasingCurve(const QJsonValue& value, QEasingCurve::Type* out) {
        const QMetaEnum meta = QMetaEnum::fromType<QEasingCurve::Type>();
        if (value.isString()) {
            bool ok = false;
            const int parsed = meta.keyToValue(value.toString().toLatin1().constData(), &ok);
            if (!ok)
                return false;
            *out = static_cast<QEasingCurve::Type>(parsed);
            return true;
        }
        int code = 0;
        if (decodeInt(value, &code) && meta.valueToKey(code) != nullptr) {
            *out = static_cast<QEasingCurve::Type>(code);
            return true;
        }
        return false;
    }

    static QString spreadToString(QGradient::Spread spread) {
        switch (spread) {
            case QGradient::RepeatSpread: return QStringLiteral("repeat");
            case QGradient::ReflectSpread: return QStringLiteral("reflect");
            case QGradient::PadSpread: break;
        }
        return QStringLiteral("pad");
    }

    static bool decodeSpread(const QJsonValue& value, QGradient::Spread* out) {
        if (!value.isString())
            return false;
        const QString text = value.toString().trimmed().toLower();
        if (text == QLatin1String("pad")) {
            *out = QGradient::PadSpread;
            return true;
        }
        if (text == QLatin1String("repeat")) {
            *out = QGradient::RepeatSpread;
            return true;
        }
        if (text == QLatin1String("reflect")) {
            *out = QGradient::ReflectSpread;
            return true;
        }
        return false;
    }

    static QString imageFillModeToString(SurfaceFill::ImageFillMode mode) {
        switch (mode) {
            case SurfaceFill::ImageFillMode::Contain: return QStringLiteral("contain");
            case SurfaceFill::ImageFillMode::Stretch: return QStringLiteral("stretch");
            case SurfaceFill::ImageFillMode::NinePatch: return QStringLiteral("ninePatch");
            case SurfaceFill::ImageFillMode::Cover: break;
        }
        return QStringLiteral("cover");
    }

    static bool decodeImageFillMode(const QJsonValue& value, SurfaceFill::ImageFillMode* out) {
        if (!value.isString())
            return false;
        const QString text = value.toString().trimmed().toLower();
        if (text == QLatin1String("cover")) {
            *out = SurfaceFill::ImageFillMode::Cover;
            return true;
        }
        if (text == QLatin1String("contain")) {
            *out = SurfaceFill::ImageFillMode::Contain;
            return true;
        }
        if (text == QLatin1String("stretch")) {
            *out = SurfaceFill::ImageFillMode::Stretch;
            return true;
        }
        if (text == QLatin1String("ninepatch") || text == QLatin1String("nine-patch")) {
            *out = SurfaceFill::ImageFillMode::NinePatch;
            return true;
        }
        return false;
    }
};

class FillJsonCodec final {
public:
    static QJsonObject encode(const SurfaceFill& fill, CodecErrorSink& sink,
                              const QString& selector, const QString& field) {
        QJsonObject obj;
        switch (fill.type()) {
            case SurfaceFill::Type::None:
                obj.insert(QStringLiteral("type"), QStringLiteral("none"));
                return obj;
            case SurfaceFill::Type::Solid:
                obj.insert(QStringLiteral("type"), QStringLiteral("solid"));
                obj.insert(QStringLiteral("color"), CodecPrimitives::encodeColor(fill.solidColor()));
                break;
            case SurfaceFill::Type::LinearGradient:
                obj.insert(QStringLiteral("type"), QStringLiteral("linearGradient"));
                obj.insert(QStringLiteral("angle"), fill.angle());
                obj.insert(QStringLiteral("spread"), CodecPrimitives::spreadToString(fill.spread()));
                obj.insert(QStringLiteral("stops"), encodeStops(fill.stops()));
                break;
            case SurfaceFill::Type::RadialGradient:
                obj.insert(QStringLiteral("type"), QStringLiteral("radialGradient"));
                obj.insert(QStringLiteral("center"), CodecPrimitives::encodePointF(fill.center()));
                obj.insert(QStringLiteral("radius"), fill.radius());
                obj.insert(QStringLiteral("spread"), CodecPrimitives::spreadToString(fill.spread()));
                obj.insert(QStringLiteral("stops"), encodeStops(fill.stops()));
                break;
            case SurfaceFill::Type::ConicalGradient:
                obj.insert(QStringLiteral("type"), QStringLiteral("conicalGradient"));
                obj.insert(QStringLiteral("center"), CodecPrimitives::encodePointF(fill.center()));
                obj.insert(QStringLiteral("angle"), fill.angle());
                obj.insert(QStringLiteral("stops"), encodeStops(fill.stops()));
                break;
            case SurfaceFill::Type::MeshGradient:
                obj.insert(QStringLiteral("type"), QStringLiteral("meshGradient"));
                obj.insert(QStringLiteral("points"), encodeMeshPoints(fill.meshPoints()));
                break;
            case SurfaceFill::Type::AuroraGradient:
                obj.insert(QStringLiteral("type"), QStringLiteral("auroraGradient"));
                obj.insert(QStringLiteral("baseColor"), CodecPrimitives::encodeColor(fill.auroraBaseColor()));
                obj.insert(QStringLiteral("ribbons"), encodeAuroraRibbons(fill.auroraRibbons()));
                break;
            case SurfaceFill::Type::Image:
                if (fill.imageSource().isEmpty()) {
                    sink.add(selector, field, {},
                             QStringLiteral("Image SurfaceFill without imageSource cannot be serialized"));
                    return {};
                }
                obj.insert(QStringLiteral("type"), QStringLiteral("image"));
                obj.insert(QStringLiteral("source"), fill.imageSource());
                obj.insert(QStringLiteral("fillMode"), CodecPrimitives::imageFillModeToString(fill.imageFillMode()));
                if (fill.ninePatchMargins() != QMargins())
                    obj.insert(QStringLiteral("ninePatchMargins"), encodeMargins(fill.ninePatchMargins()));
                if (fill.imageOverlay().isValid())
                    obj.insert(QStringLiteral("overlay"), CodecPrimitives::encodeColor(fill.imageOverlay()));
                break;
        }

        if (!qFuzzyCompare(fill.opacity() + 1.0, 2.0))
            obj.insert(QStringLiteral("opacity"), fill.opacity());
        if (fill.grainStrength() > 0.0) {
            obj.insert(QStringLiteral("grainStrength"), fill.grainStrength());
            obj.insert(QStringLiteral("grainScale"), fill.grainScale());
        }
        return obj;
    }

    static bool decode(const QJsonValue& value, SurfaceFill* out, CodecErrorSink& sink,
                       const QString& selector, const QString& field) {
        if (value.isString()) {
            const QString text = value.toString().trimmed();
            if (text.compare(QStringLiteral("none"), Qt::CaseInsensitive) == 0) {
                *out = SurfaceFill::none();
                return true;
            }
            bool ok = false;
            const SurfaceFill parsed = SurfaceFill::fromCssString(text, &ok);
            if (!ok) {
                sink.add(selector, field, {}, QStringLiteral("Invalid SurfaceFill expression '%1'").arg(text));
                return false;
            }
            *out = parsed;
            return true;
        }

        if (!value.isObject()) {
            sink.add(selector, field, {}, QStringLiteral("SurfaceFill must be a JSON object or CSS string"));
            return false;
        }

        const QJsonObject obj = value.toObject();
        const QString type = obj.value(QStringLiteral("type")).toString();
        qreal opacity = 1.0;
        if (obj.contains(QStringLiteral("opacity"))
            && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("opacity")), &opacity)) {
            sink.add(selector, field + QStringLiteral(".opacity"), {}, QStringLiteral("Invalid opacity number"));
            return false;
        }

        SurfaceFill result;
        if (type == QLatin1String("none")) {
            result = SurfaceFill::none();
        } else if (type == QLatin1String("solid")) {
            QColor color;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("color")), &color)) {
                sink.add(selector, field + QStringLiteral(".color"), {}, QStringLiteral("Invalid solid fill color"));
                return false;
            }
            result = SurfaceFill::solid(color, opacity);
        } else if (type == QLatin1String("linearGradient")) {
            qreal angle = 180.0;
            if (obj.contains(QStringLiteral("angle"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("angle")), &angle)) {
                sink.add(selector, field + QStringLiteral(".angle"), {}, QStringLiteral("Invalid gradient angle"));
                return false;
            }
            QGradient::Spread spread = QGradient::PadSpread;
            if (obj.contains(QStringLiteral("spread"))
                && !CodecPrimitives::decodeSpread(obj.value(QStringLiteral("spread")), &spread)) {
                sink.add(selector, field + QStringLiteral(".spread"), {}, QStringLiteral("Invalid gradient spread"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::linearGradient(angle, stops, opacity, spread);
        } else if (type == QLatin1String("radialGradient")) {
            QPointF center(0.5, 0.5);
            qreal radius = 0.5;
            QGradient::Spread spread = QGradient::PadSpread;
            if (obj.contains(QStringLiteral("center"))
                && !CodecPrimitives::decodePointF(obj.value(QStringLiteral("center")), &center)) {
                sink.add(selector, field + QStringLiteral(".center"), {}, QStringLiteral("Invalid radial center"));
                return false;
            }
            if (obj.contains(QStringLiteral("radius"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("radius")), &radius)) {
                sink.add(selector, field + QStringLiteral(".radius"), {}, QStringLiteral("Invalid radial radius"));
                return false;
            }
            if (obj.contains(QStringLiteral("spread"))
                && !CodecPrimitives::decodeSpread(obj.value(QStringLiteral("spread")), &spread)) {
                sink.add(selector, field + QStringLiteral(".spread"), {}, QStringLiteral("Invalid gradient spread"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::radialGradient(stops, center, radius, opacity, spread);
        } else if (type == QLatin1String("conicalGradient")) {
            QPointF center(0.5, 0.5);
            qreal angle = 0.0;
            if (obj.contains(QStringLiteral("center"))
                && !CodecPrimitives::decodePointF(obj.value(QStringLiteral("center")), &center)) {
                sink.add(selector, field + QStringLiteral(".center"), {}, QStringLiteral("Invalid conical center"));
                return false;
            }
            if (obj.contains(QStringLiteral("angle"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("angle")), &angle)) {
                sink.add(selector, field + QStringLiteral(".angle"), {}, QStringLiteral("Invalid conical angle"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::conicalGradient(stops, center, angle, opacity);
        } else if (type == QLatin1String("meshGradient")) {
            QVector<SurfaceFill::MeshPoint> points;
            if (!decodeMeshPoints(obj.value(QStringLiteral("points")), &points)) {
                sink.add(selector, field + QStringLiteral(".points"), {}, QStringLiteral("Invalid mesh points"));
                return false;
            }
            result = SurfaceFill::meshGradient(points, opacity);
        } else if (type == QLatin1String("auroraGradient")) {
            QColor baseColor;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("baseColor")), &baseColor)) {
                sink.add(selector, field + QStringLiteral(".baseColor"), {}, QStringLiteral("Invalid aurora baseColor"));
                return false;
            }
            QVector<SurfaceFill::AuroraRibbon> ribbons;
            if (!decodeAuroraRibbons(obj.value(QStringLiteral("ribbons")), &ribbons)) {
                sink.add(selector, field + QStringLiteral(".ribbons"), {}, QStringLiteral("Invalid aurora ribbons"));
                return false;
            }
            result = SurfaceFill::auroraGradient(baseColor, ribbons, opacity);
        } else if (type == QLatin1String("image")) {
            const QString source = obj.value(QStringLiteral("source")).toString();
            if (source.isEmpty()) {
                sink.add(selector, field + QStringLiteral(".source"), {},
                         QStringLiteral("Image SurfaceFill requires a non-empty source"));
                return false;
            }
            SurfaceFill::ImageFillMode mode = SurfaceFill::ImageFillMode::Cover;
            if (obj.contains(QStringLiteral("fillMode"))
                && !CodecPrimitives::decodeImageFillMode(obj.value(QStringLiteral("fillMode")), &mode)) {
                sink.add(selector, field + QStringLiteral(".fillMode"), {}, QStringLiteral("Invalid image fillMode"));
                return false;
            }
            QMargins margins;
            if (obj.contains(QStringLiteral("ninePatchMargins"))
                && !decodeMargins(obj.value(QStringLiteral("ninePatchMargins")), &margins)) {
                sink.add(selector, field + QStringLiteral(".ninePatchMargins"), {},
                         QStringLiteral("Invalid ninePatchMargins"));
                return false;
            }
            result = SurfaceFill::fromImage(source, mode, margins, opacity);
            if (obj.contains(QStringLiteral("overlay"))) {
                QColor overlay;
                if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("overlay")), &overlay)) {
                    sink.add(selector, field + QStringLiteral(".overlay"), {},
                             QStringLiteral("Invalid image overlay color"));
                    return false;
                }
                result.setImageOverlay(overlay);
            }
        } else {
            sink.add(selector, field + QStringLiteral(".type"), {},
                     QStringLiteral("Unknown SurfaceFill type '%1'").arg(type));
            return false;
        }

        if (obj.contains(QStringLiteral("grainStrength"))) {
            qreal strength = 0.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("grainStrength")), &strength)) {
                sink.add(selector, field + QStringLiteral(".grainStrength"), {},
                         QStringLiteral("Invalid grainStrength"));
                return false;
            }
            result.setGrainStrength(strength);
        }
        if (obj.contains(QStringLiteral("grainScale"))) {
            qreal scale = 1.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("grainScale")), &scale)) {
                sink.add(selector, field + QStringLiteral(".grainScale"), {},
                         QStringLiteral("Invalid grainScale"));
                return false;
            }
            result.setGrainScale(scale);
        }

        *out = result;
        return true;
    }

private:
    static QJsonArray encodeStops(const QGradientStops& stops) {
        QJsonArray arr;
        for (const QGradientStop& stop : stops) {
            QJsonObject entry;
            entry.insert(QStringLiteral("position"), stop.first);
            entry.insert(QStringLiteral("color"), CodecPrimitives::encodeColor(stop.second));
            arr.append(entry);
        }
        return arr;
    }

    static bool decodeStops(const QJsonValue& value, QGradientStops* out) {
        if (!value.isArray())
            return false;
        const QJsonArray arr = value.toArray();
        if (arr.isEmpty())
            return false;
        QGradientStops stops;
        stops.reserve(arr.size());
        for (const QJsonValue& item : arr) {
            if (!item.isObject())
                return false;
            const QJsonObject obj = item.toObject();
            qreal pos = 0.0;
            QColor color;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("position")), &pos)
                || !CodecPrimitives::decodeColor(obj.value(QStringLiteral("color")), &color)) {
                return false;
            }
            stops.append({pos, color});
        }
        *out = stops;
        return true;
    }

    static QJsonArray encodeMeshPoints(const QVector<SurfaceFill::MeshPoint>& points) {
        QJsonArray arr;
        for (const SurfaceFill::MeshPoint& pt : points) {
            QJsonObject entry;
            entry.insert(QStringLiteral("position"), CodecPrimitives::encodePointF(pt.position));
            entry.insert(QStringLiteral("color"), CodecPrimitives::encodeColor(pt.color));
            arr.append(entry);
        }
        return arr;
    }

    static bool decodeMeshPoints(const QJsonValue& value, QVector<SurfaceFill::MeshPoint>* out) {
        if (!value.isArray())
            return false;
        const QJsonArray arr = value.toArray();
        if (arr.size() < 2)
            return false;
        QVector<SurfaceFill::MeshPoint> points;
        points.reserve(arr.size());
        for (const QJsonValue& item : arr) {
            if (!item.isObject())
                return false;
            const QJsonObject obj = item.toObject();
            SurfaceFill::MeshPoint pt;
            if (!CodecPrimitives::decodePointF(obj.value(QStringLiteral("position")), &pt.position)
                || !CodecPrimitives::decodeColor(obj.value(QStringLiteral("color")), &pt.color)) {
                return false;
            }
            points.append(pt);
        }
        *out = points;
        return true;
    }

    static QJsonArray encodeAuroraRibbons(const QVector<SurfaceFill::AuroraRibbon>& ribbons) {
        QJsonArray arr;
        for (const SurfaceFill::AuroraRibbon& ribbon : ribbons) {
            QJsonObject entry;
            entry.insert(QStringLiteral("center"), CodecPrimitives::encodePointF(ribbon.center));
            entry.insert(QStringLiteral("radiusX"), ribbon.radiusX);
            entry.insert(QStringLiteral("radiusY"), ribbon.radiusY);
            entry.insert(QStringLiteral("angle"), ribbon.angle);
            entry.insert(QStringLiteral("color"), CodecPrimitives::encodeColor(ribbon.color));
            arr.append(entry);
        }
        return arr;
    }

    static bool decodeAuroraRibbons(const QJsonValue& value, QVector<SurfaceFill::AuroraRibbon>* out) {
        if (!value.isArray())
            return false;
        const QJsonArray arr = value.toArray();
        if (arr.isEmpty())
            return false;
        QVector<SurfaceFill::AuroraRibbon> ribbons;
        ribbons.reserve(arr.size());
        for (const QJsonValue& item : arr) {
            if (!item.isObject())
                return false;
            const QJsonObject obj = item.toObject();
            SurfaceFill::AuroraRibbon ribbon;
            if (!CodecPrimitives::decodePointF(obj.value(QStringLiteral("center")), &ribbon.center)
                || !CodecPrimitives::decodeReal(obj.value(QStringLiteral("radiusX")), &ribbon.radiusX)
                || !CodecPrimitives::decodeReal(obj.value(QStringLiteral("radiusY")), &ribbon.radiusY)
                || !CodecPrimitives::decodeReal(obj.value(QStringLiteral("angle")), &ribbon.angle)
                || !CodecPrimitives::decodeColor(obj.value(QStringLiteral("color")), &ribbon.color)) {
                return false;
            }
            ribbons.append(ribbon);
        }
        *out = ribbons;
        return true;
    }

    static QJsonObject encodeMargins(const QMargins& margins) {
        QJsonObject obj;
        obj.insert(QStringLiteral("left"), margins.left());
        obj.insert(QStringLiteral("top"), margins.top());
        obj.insert(QStringLiteral("right"), margins.right());
        obj.insert(QStringLiteral("bottom"), margins.bottom());
        return obj;
    }

    static bool decodeMargins(const QJsonValue& value, QMargins* out) {
        if (!value.isObject())
            return false;
        const QJsonObject obj = value.toObject();
        int l = 0;
        int t = 0;
        int r = 0;
        int b = 0;
        if (!CodecPrimitives::decodeInt(obj.value(QStringLiteral("left")), &l)
            || !CodecPrimitives::decodeInt(obj.value(QStringLiteral("top")), &t)
            || !CodecPrimitives::decodeInt(obj.value(QStringLiteral("right")), &r)
            || !CodecPrimitives::decodeInt(obj.value(QStringLiteral("bottom")), &b)) {
            return false;
        }
        *out = QMargins(l, t, r, b);
        return true;
    }
};

class VariantJsonCodec final {
public:
    static QJsonValue encode(const QVariant& value, CodecErrorSink& sink,
                             const QString& selector, const QString& field,
                             const QString& effectId = {}) {
        const int type = value.userType();
        if (!value.isValid() || value.isNull())
            return QJsonValue::Null;

        if (type == QMetaType::Bool)
            return value.toBool();
        if (type == QMetaType::Int)
            return value.toInt();
        if (type == QMetaType::Short) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("short"));
            tagged.insert(QStringLiteral("value"), static_cast<int>(value.value<short>()));
            return tagged;
        }
        if (type == QMetaType::UShort) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("ushort"));
            tagged.insert(QStringLiteral("value"), static_cast<int>(value.value<ushort>()));
            return tagged;
        }
        if (type == QMetaType::UInt) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("uint"));
            tagged.insert(QStringLiteral("value"), QString::number(value.toUInt()));
            return tagged;
        }
        if (type == QMetaType::LongLong) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("int64"));
            tagged.insert(QStringLiteral("value"), QString::number(value.toLongLong()));
            return tagged;
        }
        if (type == QMetaType::ULongLong) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("uint64"));
            tagged.insert(QStringLiteral("value"), QString::number(value.toULongLong()));
            return tagged;
        }
        if (type == QMetaType::Float) {
            const float f = value.toFloat();
            if (!std::isfinite(f)) {
                sink.add(selector, field, effectId, QStringLiteral("Non-finite floating point value"));
                return QJsonValue::Null;
            }
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("float"));
            tagged.insert(QStringLiteral("value"), static_cast<double>(f));
            return tagged;
        }
        if (type == QMetaType::Double) {
            const double d = value.toDouble();
            if (!std::isfinite(d)) {
                sink.add(selector, field, effectId, QStringLiteral("Non-finite floating point value"));
                return QJsonValue::Null;
            }
            if (std::trunc(d) == d && d >= double(std::numeric_limits<int>::min())
                && d <= double(std::numeric_limits<int>::max())) {
                QJsonObject tagged;
                tagged.insert(QStringLiteral("$type"), QStringLiteral("double"));
                tagged.insert(QStringLiteral("value"), d);
                return tagged;
            }
            return d;
        }
        if (type == QMetaType::QString)
            return value.toString();
        if (type == QMetaType::QColor) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("color"));
            tagged.insert(QStringLiteral("value"), CodecPrimitives::encodeColor(value.value<QColor>()));
            return tagged;
        }
        if (type == QMetaType::QPoint) {
            QJsonObject tagged = CodecPrimitives::encodePoint(value.toPoint());
            tagged.insert(QStringLiteral("$type"), QStringLiteral("point"));
            return tagged;
        }
        if (type == QMetaType::QPointF) {
            QJsonObject tagged = CodecPrimitives::encodePointF(value.toPointF());
            tagged.insert(QStringLiteral("$type"), QStringLiteral("pointF"));
            return tagged;
        }
        if (type == qMetaTypeId<SurfaceFill>()) {
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("surfaceFill"));
            tagged.insert(QStringLiteral("value"), FillJsonCodec::encode(value.value<SurfaceFill>(), sink, selector, field));
            return tagged;
        }
        if (type == QMetaType::QVariantMap) {
            const QVariantMap map = value.toMap();
            QJsonObject obj;
            for (auto it = map.cbegin(); it != map.cend(); ++it)
                obj.insert(it.key(), encode(it.value(), sink, selector, field + QLatin1Char('.') + it.key(), effectId));
            // Wrap plain maps that collide with codec sentinel keys so round-trip is always lossless (S5-04).
            const bool collides = obj.contains(QStringLiteral("$type"));
            if (collides) {
                QJsonObject tagged;
                tagged.insert(QStringLiteral("$type"), QStringLiteral("map"));
                tagged.insert(QStringLiteral("value"), obj);
                return tagged;
            }
            return obj;
        }
        if (type == QMetaType::QVariantHash) {
            const QVariantHash hash = value.toHash();
            QJsonObject obj;
            for (auto it = hash.cbegin(); it != hash.cend(); ++it)
                obj.insert(it.key(), encode(it.value(), sink, selector, field + QLatin1Char('.') + it.key(), effectId));
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("hash"));
            tagged.insert(QStringLiteral("value"), obj);
            return tagged;
        }
        if (type == QMetaType::QVariantList) {
            const QVariantList list = value.toList();
            QJsonArray arr;
            for (int i = 0; i < list.size(); ++i)
                arr.append(encode(list.at(i), sink, selector, QStringLiteral("%1[%2]").arg(field).arg(i), effectId));
            return arr;
        }
        if (type == QMetaType::QStringList) {
            const QStringList list = value.toStringList();
            QJsonArray arr;
            for (const QString& item : list)
                arr.append(item);
            QJsonObject tagged;
            tagged.insert(QStringLiteral("$type"), QStringLiteral("stringList"));
            tagged.insert(QStringLiteral("value"), arr);
            return tagged;
        }

        sink.add(selector, field, effectId,
                 QStringLiteral("Unsupported QVariant type '%1' for JSON serialization")
                     .arg(QString::fromLatin1(value.typeName() ? value.typeName() : "unknown")));
        return QJsonValue::Null;
    }

    static bool decode(const QJsonValue& value, QVariant* out, CodecErrorSink& sink,
                       const QString& selector, const QString& field,
                       const QString& effectId = {}) {
        switch (value.type()) {
            case QJsonValue::Null:
            case QJsonValue::Undefined:
                *out = QVariant();
                return true;
            case QJsonValue::Bool:
                *out = value.toBool();
                return true;
            case QJsonValue::Double: {
                const double raw = value.toDouble();
                if (!std::isfinite(raw)) {
                    sink.add(selector, field, effectId, QStringLiteral("Non-finite number in JSON"));
                    return false;
                }
                if (std::trunc(raw) == raw && raw >= double(std::numeric_limits<int>::min())
                    && raw <= double(std::numeric_limits<int>::max())) {
                    *out = static_cast<int>(raw);
                } else {
                    *out = raw;
                }
                return true;
            }
            case QJsonValue::String:
                *out = value.toString();
                return true;
            case QJsonValue::Array: {
                const QJsonArray arr = value.toArray();
                QVariantList list;
                list.reserve(arr.size());
                for (int i = 0; i < arr.size(); ++i) {
                    QVariant item;
                    if (!decode(arr.at(i), &item, sink, selector, QStringLiteral("%1[%2]").arg(field).arg(i),
                                effectId)) {
                        return false;
                    }
                    list.append(item);
                }
                *out = list;
                return true;
            }
            case QJsonValue::Object: {
                const QJsonObject obj = value.toObject();
                if (obj.contains(QStringLiteral("$type"))) {
                    return decodeTaggedObject(obj, out, sink, selector, field, effectId);
                }
                QVariantMap map;
                for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
                    QVariant child;
                    if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(),
                                effectId)) {
                        return false;
                    }
                    map.insert(it.key(), child);
                }
                *out = map;
                return true;
            }
        }
        return false;
    }

private:
    static bool decodeTaggedObject(const QJsonObject& obj, QVariant* out, CodecErrorSink& sink,
                                   const QString& selector, const QString& field,
                                   const QString& effectId) {
        const QString tag = obj.value(QStringLiteral("$type")).toString();
        if (tag == QLatin1String("short")) {
            int v = 0;
            if (!CodecPrimitives::decodeInt(obj.value(QStringLiteral("value")), &v)
                || v < std::numeric_limits<short>::min() || v > std::numeric_limits<short>::max()) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged short value"));
                return false;
            }
            *out = QVariant::fromValue(static_cast<short>(v));
            return true;
        }
        if (tag == QLatin1String("ushort")) {
            int v = 0;
            if (!CodecPrimitives::decodeInt(obj.value(QStringLiteral("value")), &v)
                || v < 0 || v > std::numeric_limits<ushort>::max()) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged ushort value"));
                return false;
            }
            *out = QVariant::fromValue(static_cast<ushort>(v));
            return true;
        }
        if (tag == QLatin1String("uint")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            bool ok = false;
            uint parsed = 0;
            if (raw.isString())
                parsed = raw.toString().toUInt(&ok, 10);
            if (!ok) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged uint value"));
                return false;
            }
            *out = QVariant::fromValue(parsed);
            return true;
        }
        if (tag == QLatin1String("int64")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            bool ok = false;
            qint64 parsed = 0;
            if (raw.isString())
                parsed = raw.toString().toLongLong(&ok, 10);
            if (!ok) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged int64 value"));
                return false;
            }
            *out = QVariant::fromValue(parsed);
            return true;
        }
        if (tag == QLatin1String("uint64")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            bool ok = false;
            quint64 parsed = 0;
            if (raw.isString())
                parsed = raw.toString().toULongLong(&ok, 10);
            if (!ok) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged uint64 value"));
                return false;
            }
            *out = QVariant::fromValue(parsed);
            return true;
        }
        if (tag == QLatin1String("float")) {
            qreal v = 0.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("value")), &v)
                || v < double(std::numeric_limits<float>::lowest())
                || v > double(std::numeric_limits<float>::max())) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged float value"));
                return false;
            }
            const float narrowed = static_cast<float>(v);
            if (!std::isfinite(narrowed)) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid or out-of-range tagged float value"));
                return false;
            }
            *out = QVariant::fromValue(narrowed);
            return true;
        }
        if (tag == QLatin1String("double")) {
            qreal v = 0.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("value")), &v)) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged double value"));
                return false;
            }
            *out = v;
            return true;
        }
        if (tag == QLatin1String("map")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isObject()) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged map value"));
                return false;
            }
            const QJsonObject inner = raw.toObject();
            QVariantMap map;
            for (auto it = inner.constBegin(); it != inner.constEnd(); ++it) {
                QVariant child;
                if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(), effectId))
                    return false;
                map.insert(it.key(), child);
            }
            *out = map;
            return true;
        }
        if (tag == QLatin1String("hash")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isObject()) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged hash value"));
                return false;
            }
            const QJsonObject inner = raw.toObject();
            QVariantHash hash;
            for (auto it = inner.constBegin(); it != inner.constEnd(); ++it) {
                QVariant child;
                if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(), effectId))
                    return false;
                hash.insert(it.key(), child);
            }
            *out = hash;
            return true;
        }
        if (tag == QLatin1String("color")) {
            QColor color;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("value")), &color)) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged color value"));
                return false;
            }
            *out = color;
            return true;
        }
        if (tag == QLatin1String("point")) {
            QPoint pt;
            if (!CodecPrimitives::decodePoint(obj, &pt)) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged point value"));
                return false;
            }
            *out = pt;
            return true;
        }
        if (tag == QLatin1String("pointF")) {
            QPointF pt;
            if (!CodecPrimitives::decodePointF(obj, &pt)) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged pointF value"));
                return false;
            }
            *out = pt;
            return true;
        }
        if (tag == QLatin1String("surfaceFill")) {
            SurfaceFill fill;
            if (!FillJsonCodec::decode(obj.value(QStringLiteral("value")), &fill, sink, selector, field))
                return false;
            *out = QVariant::fromValue(fill);
            return true;
        }
        if (tag == QLatin1String("stringList")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isArray()) {
                sink.add(selector, field, effectId, QStringLiteral("Invalid tagged stringList value"));
                return false;
            }
            QStringList result;
            for (const QJsonValue& item : raw.toArray()) {
                if (!item.isString()) {
                    sink.add(selector, field, effectId, QStringLiteral("stringList entries must be strings"));
                    return false;
                }
                result.append(item.toString());
            }
            *out = result;
            return true;
        }

        sink.add(selector, field, effectId, QStringLiteral("Unknown tagged value type '%1'").arg(tag));
        return false;
    }
};

class ThemeJson final {
public:
    ThemeJson(const ThemeCodecContext& context, ThemeLoadMode mode, ThemeLoadError* error)
        : catalog(context)
        , strict(mode == ThemeLoadMode::Strict)
        , diagnostic(error)
    {
        if (diagnostic)
            *diagnostic = {};
    }

    bool fail(const QString& path, const QString& reason, const QJsonValue& value = QJsonValue::Undefined) {
        if (!failed && diagnostic)
            *diagnostic = {QString(), path, reason, value};
        failed = true;
        return false;
    }

    bool check(const Theme& theme, const QJsonObject& object) {
        const auto snapshot = theme.snapshot();
        if (!snapshot)
            return fail(QStringLiteral("name"), QStringLiteral("Expected a non-empty theme name"), object.value(QStringLiteral("name")));
        const auto errors = StyleResolverV2::validateSnapshot(*snapshot, {}, &catalog.effectSchemas());
        if (errors.isEmpty())
            return true;
        const auto& e = errors.first();
        QString path = e.field;
        if (!e.selector.isEmpty()) {
            for (const auto& rule : snapshot->widgetStyles()) {
                const auto& key = rule.target();
                if (key.toKey() != e.selector)
                    continue;
                path = QStringLiteral("widgets.") + key.widgetType
                    + (key.role.isEmpty() ? QString() : QStringLiteral(".roles.") + key.role)
                    + QLatin1Char('.') + path;
                break;
            }
        }
        QJsonValue raw(object);
        for (const auto& part : path.split(QLatin1Char('.')))
            raw = raw.toObject().value(part);
        return fail(path, e.message, raw);
    }

    QVariant decodeExtension(const ThemePropertySchema& schema, const QJsonValue& value, const QString& path) {
        QVariant decoded;
        QString error;
        if (!schema.enumValues.isEmpty()) {
            if (schema.flags && value.isArray()) {
                int mask = 0;
                for (const auto& field : value.toArray()) {
                    if (!field.isString() || !schema.enumValues.contains(field.toString())) {
                        fail(path, QStringLiteral("Unknown flag name"), field);
                        return {};
                    }
                    mask |= schema.enumValues.value(field.toString());
                }
                decoded = mask;
            } else if (!schema.flags && value.isString() && schema.enumValues.contains(value.toString())) {
                decoded = schema.enumValues.value(value.toString());
            }
        } else if (schema.typeId == qMetaTypeId<SurfaceFill>()) {
            return decodeFill(value, path);
        } else if (const auto* codec = catalog.propertyCodec(schema.typeId)) {
            decoded = codec->decode(value, &error);
        }
        QVariant normalized;
        if (!decoded.isValid() || !schema.normalize(decoded, &normalized, &error)) {
            fail(path, error.isEmpty() ? QStringLiteral("Invalid property value") : error, value);
            return {};
        }
        return normalized;
    }

    QVariant decodeFill(const QJsonValue& raw, const QString& path) {
        CodecErrorSink sink;
        SurfaceFill fill;
        if (FillJsonCodec::decode(raw, &fill, sink, {}, path) && !sink.hasErrors())
            return QVariant::fromValue(fill);
        fail(path, sink.errors.isEmpty() ? QStringLiteral("Invalid surface fill") : sink.errors.first().message, raw);
        return {};
    }

    QVariant decodeField(const QString& name, const QJsonValue& value, const QString& path,
                         const WidgetStyleSchema* schema) {
        if (schema && schema->extensions.contains(name))
            return decodeExtension(schema->extensions.value(name), value, path);
        switch (StyleResolverV2::propertyKind(name)) {
            case BuiltInPropertyKind::FillOrColor:
                return decodeFill(value, path);
            case BuiltInPropertyKind::ColorOnly: {
                QColor color;
                if (CodecPrimitives::decodeColor(value, &color))
                    return color;
                break;
            }
            case BuiltInPropertyKind::NonNegativeInt: {
                int integer;
                if (CodecPrimitives::decodeInt(value, &integer) && integer >= 0)
                    return integer;
                break;
            }
            case BuiltInPropertyKind::NonNegativeReal:
            case BuiltInPropertyKind::SignedIntensity:
            case BuiltInPropertyKind::UnitOpacity:
                if (value.isDouble() && std::isfinite(value.toDouble()))
                    return value.toDouble();
                break;
            case BuiltInPropertyKind::EasingCurve: {
                QEasingCurve::Type curve;
                if (CodecPrimitives::decodeEasingCurve(value, &curve))
                    return static_cast<int>(curve);
                break;
            }
            case BuiltInPropertyKind::BoolOnly:
                if (value.isBool())
                    return value.toBool();
                break;
            case BuiltInPropertyKind::None:
                if (!strict)
                    return QVariant::fromValue(value);
                break;
        }
        fail(path, QStringLiteral("Invalid value for '%1'").arg(name), value);
        return {};
    }

    QJsonValue encodeValue(const QVariant& value, const QString& path, const ThemePropertySchema* schema = nullptr) {
        const int type = value.userType();
        if (type == QMetaType::QJsonValue) {
            if (schema)
                decodeExtension(*schema, value.value<QJsonValue>(), path);
            return value.value<QJsonValue>();
        }
        if (schema) {
            QVariant normalized;
            QString error;
            if (!schema->normalize(value, &normalized, &error)) {
                fail(path, error);
                return {};
            }
            if (!schema->enumValues.isEmpty()) {
                if (!schema->flags)
                    return schema->enumValues.key(normalized.toInt());
                int bits = normalized.toInt();
                QJsonArray names;
                for (auto it = schema->enumValues.cbegin(); it != schema->enumValues.cend(); ++it) {
                    if (it.value() && (bits & it.value()) == it.value()) {
                        names.append(it.key());
                        bits &= ~it.value();
                    }
                }
                if (bits)
                    fail(path, QStringLiteral("Unknown flag bits"));
                return names;
            }
            if (schema->typeId != qMetaTypeId<SurfaceFill>()) {
                if (const auto* codec = catalog.propertyCodec(schema->typeId)) {
                    const auto result = codec->encode(normalized);
                    if (!result.isUndefined())
                        return result;
                }
                fail(path, QStringLiteral("Missing or invalid property codec"));
                return {};
            }
        }
        CodecErrorSink sink;
        QJsonValue result;
        if (type == qMetaTypeId<SurfaceFill>()) {
            const auto fill = value.value<SurfaceFill>();
            if (fill.type() == SurfaceFill::Type::Solid && fill.opacity() == 1.0 && fill.grainStrength() == 0.0)
                return CodecPrimitives::encodeColor(fill.solidColor());
            result = FillJsonCodec::encode(fill, sink, {}, path);
        } else if (type == QMetaType::QColor) {
            result = CodecPrimitives::encodeColor(value.value<QColor>());
        } else if (const auto* codec = catalog.propertyCodec(type)) {
            result = codec->encode(value);
        } else {
            result = VariantJsonCodec::encode(value, sink, {}, path);
        }
        if (sink.hasErrors())
            fail(path, sink.errors.first().message);
        if (result.isUndefined())
            fail(path, QStringLiteral("Serialization failed"));
        return result;
    }

    static bool allowsField(const QString& key, const WidgetStyleSchema* schema, bool global, StateSet states) {
        if (key.trimmed().isEmpty() || key != key.trimmed() || key == QLatin1String("roles")
            || key == QLatin1String("renderer") || key == QLatin1String("states") || key == QLatin1String("effects"))
            return false;
        if (!global)
            return !schema || (schema->properties.contains(key) && (states.isEmpty()
                || (schema->stateProperties.contains(key) && schema->states.containsAll(states))));
        using P = StylePropertyNames;
        static const QSet<QString> colors{P::backgroundColor(), P::surfaceColor(), P::accentColor(), P::textColor(),
                                          P::borderColor(), P::successColor(), P::warningColor(), P::errorColor()};
        static const QSet<QString> fields{P::cornerRadius(), P::borderWidth(), P::animationDuration(), P::easingCurve(),
                                          P::hoverIntensity(), P::pressedIntensity(), P::checkedIntensity(), P::disabledOpacity()};
        return colors.contains(key) || (states.isEmpty() && fields.contains(key));
    }

    QJsonObject encodeProperties(const QVariantMap& values, const QString& prefix, const WidgetStyleSchema* schema,
                                 bool global, StateSet states = {}) {
        QJsonObject result;
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            if (!allowsField(it.key(), schema, global, states)) {
                fail(prefix + it.key(), QStringLiteral("Property is not allowed for this selector"));
                return {};
            }
            if (it.key() == StylePropertyNames::easingCurve()) {
                result.insert(it.key(), CodecPrimitives::easingCurveToString(QEasingCurve::Type(it.value().toInt())));
                continue;
            }
            const ThemePropertySchema* descriptor = nullptr;
            if (schema) {
                const auto ext = schema->extensions.constFind(it.key());
                if (ext != schema->extensions.cend())
                    descriptor = &ext.value();
            }
            result.insert(it.key(), encodeValue(it.value(), prefix + it.key(), descriptor));
        }
        return result;
    }

    QJsonArray encodeEffects(const QVector<EffectStyleData>& effects, const QString& prefix) {
        QJsonArray result;
        for (const auto& effect : effects) {
            const QString path = prefix + QStringLiteral("effects[%1].").arg(result.size());
            QJsonObject item;
            for (auto it = effect.properties.cbegin(); it != effect.properties.cend(); ++it) {
                if (it.key() == QLatin1String("type") || it.key() == QLatin1String("enabled") || it.key() == QLatin1String("zOrder"))
                    fail(path + it.key(), QStringLiteral("Reserved effect property"));
                item.insert(it.key(), encodeValue(it.value(), path + it.key()));
            }
            item.insert(QStringLiteral("type"), effect.effectId);
            if (effect.isDisabled())
                item.insert(QStringLiteral("enabled"), false);
            if (effect.zOrder)
                item.insert(QStringLiteral("zOrder"), *effect.zOrder);
            result.append(item);
        }
        return result;
    }

    QJsonObject encodeLayer(const QVariantMap& properties, const QMap<StateSet, StatePropertyBag>& states,
                            const QVector<EffectStyleData>& effects, const QString& prefix, const WidgetStyleSchema* schema) {
        QJsonObject result = encodeProperties(properties, prefix, schema, prefix.isEmpty());
        if (!states.isEmpty()) {
            QJsonObject groups;
            for (const auto& bag : states) {
                const QString key = bag.states.toKey();
                groups.insert(key, encodeProperties(bag.properties, prefix + QStringLiteral("states.") + key + QLatin1Char('.'),
                                                    schema, prefix.isEmpty(), bag.states));
            }
            result.insert(QStringLiteral("states"), groups);
        }
        if (!effects.isEmpty())
            result.insert(QStringLiteral("effects"), encodeEffects(effects, prefix));
        return result;
    }

    QJsonValue encodeRenderer(const RendererRef& ref, const QString& path) {
        if (ref.isNone())
            return QJsonValue::Null;
        const QString id = ref.isTypeLookup() ? catalog.rendererId(*ref.typeIndex()) : ref.rendererId();
        if (ref.isRuntimeHandle() || id.isEmpty()) {
            fail(path, ref.isTypeLookup()
                ? QStringLiteral("Unregistered renderer type '%1'").arg(QString::fromLatin1(ref.typeIndex()->name()))
                : QStringLiteral("Runtime renderer handles cannot be serialized"));
            return {};
        }
        QJsonObject obj{{QStringLiteral("type"), id}};
        if (!ref.properties().isEmpty()) {
            CodecErrorSink sink;
            obj.insert(QStringLiteral("properties"), VariantJsonCodec::encode(ref.properties(), sink, {}, path));
            if (sink.hasErrors())
                fail(path, sink.errors.first().message);
        }
        return obj;
    }

    QJsonObject encode(const Theme& theme) {
        if (!check(theme, {}))
            return {};
        const auto snapshot = theme.snapshot();
        QJsonObject root = encodeLayer(snapshot->globalProperties(), snapshot->globalStateProperties(),
                                       snapshot->themeEffects(), {}, nullptr);
        root.insert(QStringLiteral("version"), ThemeCodec::currentSchemaVersion);
        root.insert(QStringLiteral("name"), snapshot->name());
        if (snapshot->colorScheme() != ColorScheme::Unspecified)
            root.insert(QStringLiteral("colorScheme"), snapshot->colorScheme() == ColorScheme::Light
                ? QStringLiteral("light") : QStringLiteral("dark"));
        if (snapshot->hasNativeStyleSheet())
            root.insert(QStringLiteral("nativeStyleSheet"), snapshot->nativeStyleSheet());
        QJsonObject widgets;
        QMap<QString, QString> spellings;
        for (const auto& style : snapshot->widgetStyles()) {
            const auto& target = style.target();
            const auto* schema = catalog.widget(target.widgetType);
            const QString type = schema ? schema->name : target.widgetType;
            const QString path = QStringLiteral("widgets.") + type + QLatin1Char('.')
                + (target.role.isEmpty() ? QString() : QStringLiteral("roles.") + target.role + QLatin1Char('.'));
            if (spellings.contains(type) && spellings.value(type) != target.widgetType)
                fail(path, QStringLiteral("Duplicate widget alias"));
            spellings.insert(type, target.widgetType);
            QJsonObject rule = encodeLayer(style.baseProperties(), style.stateProperties(), style.effects(), path, schema);
            if (style.hasRenderer())
                rule.insert(QStringLiteral("renderer"), encodeRenderer(*style.renderer(), path + QStringLiteral("renderer")));
            QJsonObject item = widgets.value(type).toObject();
            if (!target.role.isEmpty()) {
                QJsonObject roles = item.value(QStringLiteral("roles")).toObject();
                roles.insert(target.role, rule);
                item.insert(QStringLiteral("roles"), roles);
            } else {
                if (item.contains(QStringLiteral("roles")))
                    rule.insert(QStringLiteral("roles"), item.value(QStringLiteral("roles")));
                item = rule;
            }
            widgets.insert(type, item);
        }
        if (!widgets.isEmpty())
            root.insert(QStringLiteral("widgets"), widgets);
        return failed ? QJsonObject{} : root;
    }

    bool decodeEffects(const QJsonValue& raw, const QString& prefix, WidgetStyleData& layer) {
        if (!raw.isArray())
            return fail(prefix + QStringLiteral("effects"), QStringLiteral("Expected an effect array"), raw);
        int index = 0;
        for (const auto& item : raw.toArray()) {
            const QString path = prefix + QStringLiteral("effects[%1]").arg(index++);
            QJsonObject obj = item.toObject();
            const QString id = extractField(obj, QStringLiteral("type")).toString().trimmed();
            const auto* schema = catalog.effectSchemas().find(id);
            const bool glass = id == GlassStyle::staticEffectId();
            if (id.isEmpty() || (strict && !schema && !glass))
                return fail(path + QStringLiteral(".type"), QStringLiteral("Missing or unknown effect type"), item);
            const auto enabled = extractField(obj, QStringLiteral("enabled"));
            if (!enabled.isUndefined() && !enabled.isBool())
                return fail(path + QStringLiteral(".enabled"), QStringLiteral("Expected a boolean"), enabled);
            EffectStyleData effect = enabled.toBool(true) ? EffectStyleData::enabled(id) : EffectStyleData::disabled(id);
            effect.deferred = !schema && !glass;
            if (obj.contains(QStringLiteral("zOrder"))) {
                const auto order = extractField(obj, QStringLiteral("zOrder"));
                int z = 0;
                if (!CodecPrimitives::decodeInt(order, &z))
                    return fail(path + QStringLiteral(".zOrder"), QStringLiteral("Expected an integer"), order);
                effect.zOrder = z;
            }
            for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
                const QString field = path + QLatin1Char('.') + it.key();
                const QJsonValue value = it.value();
                QVariant decoded = QVariant::fromValue(value);
                if (glass) {
                    decoded = value.isDouble() ? QVariant(value.toDouble()) : value.toVariant();
                    if (it.key() == QLatin1String("tint") || it.key() == QLatin1String("edgeHighlightColor")) {
                        QColor color;
                        if (!CodecPrimitives::decodeColor(value, &color))
                            return fail(field, QStringLiteral("Invalid color"), value);
                        decoded = color;
                    }
                }
                if (schema) {
                    QString reason;
                    QVariant normalized;
                    if (!catalog.effectSchemas().validateProperty(id, it.key(), decoded, &normalized, &reason))
                        return fail(field, reason, value);
                    decoded = normalized;
                }
                effect.setProperty(it.key(), decoded);
            }
            if (glass) {
                QVector<StyleValidationError> errors;
                if (!GlassStyle::validateEffectData(effect, {}, {}, errors)) {
                    const QString key = errors.first().field.section(QLatin1Char('.'), -1);
                    return fail(path + QLatin1Char('.') + key, errors.first().message, obj.value(key));
                }
            }
            layer.setEffect(effect);
        }
        return true;
    }

    bool decodeRenderer(const QJsonValue& value, const QString& path, WidgetStyleData& layer) {
        if (value.isNull()) {
            layer.setRenderer(RendererRef::none());
            return true;
        }
        const QJsonObject obj = value.toObject();
        const QString id = value.isString() ? value.toString().trimmed() : obj.value(QStringLiteral("type")).toString().trimmed();
        const bool known = !catalog.rendererFamily(id).isEmpty();
        if (id.isEmpty() || (strict && !known))
            return fail(path + QStringLiteral(".type"), QStringLiteral("Missing or unknown renderer type"), value);
        QVariant properties;
        if (obj.contains(QStringLiteral("properties"))) {
            CodecErrorSink sink;
            const auto data = obj.value(QStringLiteral("properties"));
            const auto propertyPath = path + QStringLiteral(".properties");
            if (!VariantJsonCodec::decode(data, &properties, sink, {}, propertyPath) && sink.hasErrors()) {
                const auto& issue = sink.errors.first();
                QJsonValue invalid = data;
                for (const auto& key : issue.field.mid(propertyPath.size() + 1).split(QLatin1Char('.'), Qt::SkipEmptyParts))
                    invalid = invalid.toObject().value(key);
                return fail(issue.field, issue.message, invalid);
            }
            if (properties.userType() != QMetaType::QVariantMap)
                return fail(path + QStringLiteral(".properties"), QStringLiteral("Invalid renderer properties"), data);
        }
        layer.setRenderer(known ? RendererRef::byId(id, properties.toMap()) : RendererRef::deferredById(id, properties.toMap()));
        return true;
    }

    bool decodeProperties(const QJsonObject& fields, const QString& prefix, const WidgetStyleSchema* schema,
                          StateSet states, WidgetStyleData& layer) {
        for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
            const QString key = it.key();
            const QString path = prefix + key;
            if (!allowsField(key, schema, !layer.target().isValid(), states))
                return fail(path, QStringLiteral("Property is not allowed for this selector"), it.value());
            const QVariant decoded = decodeField(key, it.value(), path, schema);
            if (failed)
                return false;
            if (states.isEmpty())
                layer.setProperty(key, decoded);
            else
                layer.setStateProperty(states, key, decoded);
        }
        return true;
    }

    bool decodeLayer(QJsonObject object, const QString& prefix, const WidgetStyleSchema* schema, WidgetStyleData& layer) {
        if (object.contains(QStringLiteral("effects")) && !decodeEffects(extractField(object, QStringLiteral("effects")), prefix, layer))
            return false;
        if (layer.target().isValid() && object.contains(QStringLiteral("renderer"))
            && !decodeRenderer(extractField(object, QStringLiteral("renderer")), prefix + QStringLiteral("renderer"), layer))
            return false;
        const auto states = extractField(object, QStringLiteral("states"));
        if (!states.isUndefined() && !states.isObject())
            return fail(prefix + QStringLiteral("states"), QStringLiteral("Expected an object"), states);
        const auto groups = states.toObject();
        QSet<QString> seen;
        for (auto it = groups.constBegin(); it != groups.constEnd(); ++it) {
            const QString path = prefix + QStringLiteral("states.") + it.key();
            bool ok = false;
            const auto mask = StateSet::fromKey(it.key(), &ok);
            if (!ok || mask.isEmpty() || seen.contains(mask.toKey()) || !it.value().isObject()
                || (schema && !schema->states.containsAll(mask)))
                return fail(path, QStringLiteral("Invalid or duplicate state selector"), it.value());
            seen.insert(mask.toKey());
            if (!decodeProperties(it.value().toObject(), path + QLatin1Char('.'), schema, mask, layer))
                return false;
        }
        return decodeProperties(object, prefix, schema, {}, layer);
    }

    bool decodeWidgets(const QJsonValue& raw, Theme& theme) {
        if (raw.isUndefined())
            return true;
        if (!raw.isObject())
            return fail(QStringLiteral("widgets"), QStringLiteral("Expected an object"), raw);
        const auto widgets = raw.toObject();
        QSet<QString> seen;
        for (auto it = widgets.constBegin(); it != widgets.constEnd(); ++it) {
            const auto* schema = catalog.widget(it.key());
            const QString path = QStringLiteral("widgets.") + it.key();
            if (it.key().trimmed().isEmpty() || it.key() != it.key().trimmed() || (strict && !schema) || !it.value().isObject())
                return fail(path, QStringLiteral("Invalid or unknown widget type"), it.value());
            const QString name = schema ? schema->name : it.key();
            if (seen.contains(name))
                return fail(path, QStringLiteral("Duplicate widget alias"), it.value());
            seen.insert(name);
            QJsonObject node = it.value().toObject();
            const auto rawRoles = extractField(node, QStringLiteral("roles"));
            if (!rawRoles.isUndefined() && !rawRoles.isObject())
                return fail(path + QStringLiteral(".roles"), QStringLiteral("Expected an object"), rawRoles);
            if (!node.isEmpty() || rawRoles.isUndefined()) {
                WidgetStyleData layer(StyleTargetKey::make(name));
                if (!decodeLayer(node, path + QLatin1Char('.'), schema, layer))
                    return false;
                theme.addWidgetStyle(layer);
            }
            const auto roles = rawRoles.toObject();
            for (auto role = roles.constBegin(); role != roles.constEnd(); ++role) {
                const QString rolePath = path + QStringLiteral(".roles.") + role.key();
                if (role.key().trimmed().isEmpty() || role.key() != role.key().trimmed() || !role.value().isObject())
                    return fail(rolePath, QStringLiteral("Invalid role"), role.value());
                WidgetStyleData layer(StyleTargetKey::make(name, role.key()));
                if (!decodeLayer(role.value().toObject(), rolePath + QLatin1Char('.'), schema, layer))
                    return false;
                theme.addWidgetStyle(layer);
            }
        }
        return true;
    }

    Theme decode(QJsonObject root) {
        const auto version = extractField(root, QStringLiteral("version"));
        if (!version.isDouble() || version.toDouble() != ThemeCodec::currentSchemaVersion) {
            fail(QStringLiteral("version"), QStringLiteral("Expected theme version 2"), version);
            return {};
        }
        const auto name = extractField(root, QStringLiteral("name"));
        Theme theme = Theme::create(name.toString());
        if (!theme.isValid()) {
            fail(QStringLiteral("name"), QStringLiteral("Expected a non-empty theme name"), name);
            return {};
        }
        const auto scheme = extractField(root, QStringLiteral("colorScheme"));
        if (scheme == QJsonValue(QStringLiteral("light")))
            theme.setColorScheme(ColorScheme::Light);
        else if (scheme == QJsonValue(QStringLiteral("dark")))
            theme.setColorScheme(ColorScheme::Dark);
        else if (!scheme.isUndefined()) {
            fail(QStringLiteral("colorScheme"), QStringLiteral("Invalid color scheme"), scheme);
            return {};
        }
        const auto sheet = extractField(root, QStringLiteral("nativeStyleSheet"));
        if (sheet.isString())
            theme.setNativeStyleSheet(sheet.toString());
        else if (!sheet.isUndefined()) {
            fail(QStringLiteral("nativeStyleSheet"), QStringLiteral("Expected a string"), sheet);
            return {};
        }
        const QJsonObject source = root;
        if (!decodeWidgets(extractField(root, QStringLiteral("widgets")), theme))
            return {};
        WidgetStyleData globals;
        if (!decodeLayer(root, {}, nullptr, globals))
            return {};
        for (auto it = globals.baseProperties().cbegin(); it != globals.baseProperties().cend(); ++it)
            theme.setGlobalProperty(it.key(), it.value());
        for (const auto& bag : globals.stateProperties()) {
            for (auto it = bag.properties.cbegin(); it != bag.properties.cend(); ++it)
                theme.setGlobalStateProperty(bag.states, it.key(), it.value());
        }
        for (const auto& effect : globals.effects())
            theme.addEffect(effect);
        return check(theme, source) ? theme : Theme{};
    }

private:
    // Qt 5 can move a value out of shared storage before QJsonObject::take detaches it.
    static QJsonValue extractField(QJsonObject& object, const QString& key) {
        const auto value = object.value(key);
        object.remove(key);
        return value;
    }

    const ThemeCodecContext catalog;
    bool strict;
    ThemeLoadError* diagnostic;
    bool failed = false;
};

} // namespace

bool ThemeCodecContext::normalizeProperty(const ThemePropertySchema& schema, const QVariant& value,
                                          QVariant* result, QString* error) const {
    if (value.userType() != QMetaType::QJsonValue)
        return schema.normalize(value, result, error);
    ThemeLoadError issue;
    const auto decoded = ThemeJson(*this, ThemeLoadMode::Strict, &issue).decodeExtension(schema, value.value<QJsonValue>(), {});
    if (!decoded.isValid()) {
        if (error)
            *error = issue.message();
        return false;
    }
    if (result)
        *result = decoded;
    return true;
}

QJsonObject ThemeCodec::themeToJsonObject(const Theme& theme, const ThemeCodecContext& context, ThemeLoadError* error) {
    return ThemeJson(context, ThemeLoadMode::Lenient, error).encode(theme);
}

Theme ThemeCodec::themeFromJsonObject(const QJsonObject& object, const ThemeCodecContext& context,
                                       ThemeLoadMode mode, ThemeLoadError* error) {
    return ThemeJson(context, mode, error).decode(object);
}

QString ThemeLoadError::message() const {
    QStringList lines;
    if (!source.isEmpty())
        lines.append(QStringLiteral("File: ") + source);
    if (!path.isEmpty())
        lines.append(QStringLiteral("Path: ") + path);
    if (!reason.isEmpty())
        lines.append(QStringLiteral("Reason: ") + reason);
    if (!value.isUndefined()) {
        const QByteArray encoded = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
        lines.append(QStringLiteral("Value: ") + QString::fromUtf8(encoded.mid(1, encoded.size() - 2)));
    }
    return lines.join(QLatin1Char('\n'));
}

Theme Theme::load(const QString& path, ThemeLoadMode mode, ThemeLoadError* error) {
    return load(path, ThemeCodecContext::builtIn(), mode, error);
}

Theme Theme::load(const QString& path, ThemeLoadError* error) {
    return load(path, ThemeLoadMode::Lenient, error);
}

Theme Theme::load(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error) {
    return load(path, context, ThemeLoadMode::Lenient, error);
}

Theme Theme::load(const QString& path, const ThemeCodecContext& context, ThemeLoadMode mode, ThemeLoadError* error) {
    QFile file(path);
    const bool opened = file.open(QIODevice::ReadOnly);
    const QByteArray content = opened ? file.readAll() : QByteArray();
    if (!opened || file.error() != QFile::NoError) {
        if (error)
            *error = {path, {}, file.errorString()};
        return {};
    }
    Theme theme = fromJson(content, context, mode, error);
    if (error && !theme.isValid())
        error->source = path;
    return theme;
}

Theme Theme::fromJson(const QByteArray& json, ThemeLoadMode mode, ThemeLoadError* error) {
    return fromJson(json, ThemeCodecContext::builtIn(), mode, error);
}

Theme Theme::fromJson(const QByteArray& json, ThemeLoadError* error) {
    return fromJson(json, ThemeLoadMode::Lenient, error);
}

Theme Theme::fromJson(const QByteArray& json, const ThemeCodecContext& context, ThemeLoadError* error) {
    return fromJson(json, context, ThemeLoadMode::Lenient, error);
}

Theme Theme::fromJson(const QByteArray& json, const ThemeCodecContext& context, ThemeLoadMode mode, ThemeLoadError* error) {
    QJsonParseError parse;
    const auto document = QJsonDocument::fromJson(json, &parse);
    if (!document.isObject()) {
        if (error)
            *error = {{}, {}, parse.error == QJsonParseError::NoError ? QStringLiteral("Expected a JSON object") : parse.errorString()};
        return {};
    }
    return ThemeCodec::themeFromJsonObject(document.object(), context, mode, error);
}

QByteArray Theme::toJson(QJsonDocument::JsonFormat format, ThemeLoadError* error) const {
    return toJson(ThemeCodecContext::builtIn(), format, error);
}

QByteArray Theme::toJson(const ThemeCodecContext& context, QJsonDocument::JsonFormat format, ThemeLoadError* error) const {
    const auto object = ThemeCodec::themeToJsonObject(*this, context, error);
    return object.isEmpty() ? QByteArray() : QJsonDocument(object).toJson(format);
}

bool Theme::save(const QString& path, ThemeLoadError* error) const {
    return save(path, ThemeCodecContext::builtIn(), error);
}

bool Theme::save(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error) const {
    const auto data = toJson(context, QJsonDocument::Indented, error);
    if (data.isEmpty()) {
        if (error)
            error->source = path;
        return false;
    }
    if (path.startsWith(QLatin1Char(':'))) {
        if (error)
            *error = {path, {}, QStringLiteral("Resource paths are read-only")};
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = {path, {}, file.errorString()};
        return false;
    }
    return true;
}

} // namespace animatedwidgets

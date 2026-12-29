#include "animatedwidgets/style/themecodec.h"

#include "animatedwidgets/style/styleresolver.h"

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
             const QString& tokenKey, const QString& message) {
        StyleValidationError err;
        err.themeId = themeId;
        err.selector = selector;
        err.field = field;
        err.effectId = effectId;
        err.tokenKey = tokenKey;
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

    static bool parseBuiltInTokenName(const QString& name, TokenId* out) {
        static const QHash<QString, TokenId> table = {
            {QStringLiteral("canvas"), TokenId::Canvas},
            {QStringLiteral("surface"), TokenId::Surface},
            {QStringLiteral("surfaceRaised"), TokenId::SurfaceRaised},
            {QStringLiteral("surfaceHover"), TokenId::SurfaceHover},
            {QStringLiteral("surfacePressed"), TokenId::SurfacePressed},
            {QStringLiteral("accent"), TokenId::Accent},
            {QStringLiteral("accentHover"), TokenId::AccentHover},
            {QStringLiteral("accentPressed"), TokenId::AccentPressed},
            {QStringLiteral("textPrimary"), TokenId::TextPrimary},
            {QStringLiteral("textSecondary"), TokenId::TextSecondary},
            {QStringLiteral("textDisabled"), TokenId::TextDisabled},
            {QStringLiteral("border"), TokenId::Border},
            {QStringLiteral("borderHover"), TokenId::BorderHover},
            {QStringLiteral("focusRing"), TokenId::FocusRing},
            {QStringLiteral("success"), TokenId::Success},
            {QStringLiteral("warning"), TokenId::Warning},
            {QStringLiteral("error"), TokenId::Error},
            {QStringLiteral("shadowColor"), TokenId::ShadowColor},
            {QStringLiteral("shadowRadius"), TokenId::ShadowRadius},
            {QStringLiteral("shadowOffset"), TokenId::ShadowOffset},
            {QStringLiteral("glassTint"), TokenId::GlassTint},
            {QStringLiteral("glassBlurRadius"), TokenId::GlassBlurRadius},
            {QStringLiteral("glassDownsampleRatio"), TokenId::GlassDownsampleRatio},
            {QStringLiteral("glassSaturation"), TokenId::GlassSaturation},
            {QStringLiteral("glassBrightness"), TokenId::GlassBrightness},
            {QStringLiteral("glassHueDegrees"), TokenId::GlassHueDegrees},
            {QStringLiteral("glassEdgeHighlightColor"), TokenId::GlassEdgeHighlightColor},
            {QStringLiteral("cornerRadius"), TokenId::CornerRadius},
            {QStringLiteral("borderWidth"), TokenId::BorderWidth},
            {QStringLiteral("animationDuration"), TokenId::AnimationDuration}
        };
        const auto it = table.constFind(name);
        if (it == table.cend())
            return false;
        *out = it.value();
        return true;
    }

    static QString slotName(StateSlot slot) {
        switch (slot) {
            case StateSlot::Hover: return QStringLiteral("hover");
            case StateSlot::Pressed: return QStringLiteral("pressed");
            case StateSlot::Checked: return QStringLiteral("checked");
            case StateSlot::Disabled: return QStringLiteral("disabled");
            case StateSlot::Normal: break;
        }
        return QStringLiteral("normal");
    }

    static bool parseStateSlot(const QString& name, StateSlot* out) {
        if (name == QLatin1String("normal")) {
            *out = StateSlot::Normal;
            return true;
        }
        if (name == QLatin1String("hover")) {
            *out = StateSlot::Hover;
            return true;
        }
        if (name == QLatin1String("pressed")) {
            *out = StateSlot::Pressed;
            return true;
        }
        if (name == QLatin1String("checked")) {
            *out = StateSlot::Checked;
            return true;
        }
        if (name == QLatin1String("disabled")) {
            *out = StateSlot::Disabled;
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
                    sink.add(selector, field, {}, {},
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
                sink.add(selector, field, {}, {}, QStringLiteral("Invalid SurfaceFill expression '%1'").arg(text));
                return false;
            }
            *out = parsed;
            return true;
        }

        if (!value.isObject()) {
            sink.add(selector, field, {}, {}, QStringLiteral("SurfaceFill must be a JSON object or CSS string"));
            return false;
        }

        const QJsonObject obj = value.toObject();
        const QString type = obj.value(QStringLiteral("type")).toString();
        qreal opacity = 1.0;
        if (obj.contains(QStringLiteral("opacity"))
            && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("opacity")), &opacity)) {
            sink.add(selector, field + QStringLiteral(".opacity"), {}, {}, QStringLiteral("Invalid opacity number"));
            return false;
        }

        SurfaceFill result;
        if (type == QLatin1String("none")) {
            result = SurfaceFill::none();
        } else if (type == QLatin1String("solid")) {
            QColor color;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("color")), &color)) {
                sink.add(selector, field + QStringLiteral(".color"), {}, {}, QStringLiteral("Invalid solid fill color"));
                return false;
            }
            result = SurfaceFill::solid(color, opacity);
        } else if (type == QLatin1String("linearGradient")) {
            qreal angle = 180.0;
            if (obj.contains(QStringLiteral("angle"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("angle")), &angle)) {
                sink.add(selector, field + QStringLiteral(".angle"), {}, {}, QStringLiteral("Invalid gradient angle"));
                return false;
            }
            QGradient::Spread spread = QGradient::PadSpread;
            if (obj.contains(QStringLiteral("spread"))
                && !CodecPrimitives::decodeSpread(obj.value(QStringLiteral("spread")), &spread)) {
                sink.add(selector, field + QStringLiteral(".spread"), {}, {}, QStringLiteral("Invalid gradient spread"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::linearGradient(angle, stops, opacity, spread);
        } else if (type == QLatin1String("radialGradient")) {
            QPointF center(0.5, 0.5);
            qreal radius = 0.5;
            QGradient::Spread spread = QGradient::PadSpread;
            if (obj.contains(QStringLiteral("center"))
                && !CodecPrimitives::decodePointF(obj.value(QStringLiteral("center")), &center)) {
                sink.add(selector, field + QStringLiteral(".center"), {}, {}, QStringLiteral("Invalid radial center"));
                return false;
            }
            if (obj.contains(QStringLiteral("radius"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("radius")), &radius)) {
                sink.add(selector, field + QStringLiteral(".radius"), {}, {}, QStringLiteral("Invalid radial radius"));
                return false;
            }
            if (obj.contains(QStringLiteral("spread"))
                && !CodecPrimitives::decodeSpread(obj.value(QStringLiteral("spread")), &spread)) {
                sink.add(selector, field + QStringLiteral(".spread"), {}, {}, QStringLiteral("Invalid gradient spread"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::radialGradient(stops, center, radius, opacity, spread);
        } else if (type == QLatin1String("conicalGradient")) {
            QPointF center(0.5, 0.5);
            qreal angle = 0.0;
            if (obj.contains(QStringLiteral("center"))
                && !CodecPrimitives::decodePointF(obj.value(QStringLiteral("center")), &center)) {
                sink.add(selector, field + QStringLiteral(".center"), {}, {}, QStringLiteral("Invalid conical center"));
                return false;
            }
            if (obj.contains(QStringLiteral("angle"))
                && !CodecPrimitives::decodeReal(obj.value(QStringLiteral("angle")), &angle)) {
                sink.add(selector, field + QStringLiteral(".angle"), {}, {}, QStringLiteral("Invalid conical angle"));
                return false;
            }
            QGradientStops stops;
            if (!decodeStops(obj.value(QStringLiteral("stops")), &stops)) {
                sink.add(selector, field + QStringLiteral(".stops"), {}, {}, QStringLiteral("Invalid gradient stops"));
                return false;
            }
            result = SurfaceFill::conicalGradient(stops, center, angle, opacity);
        } else if (type == QLatin1String("meshGradient")) {
            QVector<SurfaceFill::MeshPoint> points;
            if (!decodeMeshPoints(obj.value(QStringLiteral("points")), &points)) {
                sink.add(selector, field + QStringLiteral(".points"), {}, {}, QStringLiteral("Invalid mesh points"));
                return false;
            }
            result = SurfaceFill::meshGradient(points, opacity);
        } else if (type == QLatin1String("auroraGradient")) {
            QColor baseColor;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("baseColor")), &baseColor)) {
                sink.add(selector, field + QStringLiteral(".baseColor"), {}, {}, QStringLiteral("Invalid aurora baseColor"));
                return false;
            }
            QVector<SurfaceFill::AuroraRibbon> ribbons;
            if (!decodeAuroraRibbons(obj.value(QStringLiteral("ribbons")), &ribbons)) {
                sink.add(selector, field + QStringLiteral(".ribbons"), {}, {}, QStringLiteral("Invalid aurora ribbons"));
                return false;
            }
            result = SurfaceFill::auroraGradient(baseColor, ribbons, opacity);
        } else if (type == QLatin1String("image")) {
            const QString source = obj.value(QStringLiteral("source")).toString();
            if (source.isEmpty()) {
                sink.add(selector, field + QStringLiteral(".source"), {}, {},
                         QStringLiteral("Image SurfaceFill requires a non-empty source"));
                return false;
            }
            SurfaceFill::ImageFillMode mode = SurfaceFill::ImageFillMode::Cover;
            if (obj.contains(QStringLiteral("fillMode"))
                && !CodecPrimitives::decodeImageFillMode(obj.value(QStringLiteral("fillMode")), &mode)) {
                sink.add(selector, field + QStringLiteral(".fillMode"), {}, {}, QStringLiteral("Invalid image fillMode"));
                return false;
            }
            QMargins margins;
            if (obj.contains(QStringLiteral("ninePatchMargins"))
                && !decodeMargins(obj.value(QStringLiteral("ninePatchMargins")), &margins)) {
                sink.add(selector, field + QStringLiteral(".ninePatchMargins"), {}, {},
                         QStringLiteral("Invalid ninePatchMargins"));
                return false;
            }
            result = SurfaceFill::fromImage(source, mode, margins, opacity);
            if (obj.contains(QStringLiteral("overlay"))) {
                QColor overlay;
                if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("overlay")), &overlay)) {
                    sink.add(selector, field + QStringLiteral(".overlay"), {}, {},
                             QStringLiteral("Invalid image overlay color"));
                    return false;
                }
                result.setImageOverlay(overlay);
            }
        } else {
            sink.add(selector, field + QStringLiteral(".type"), {}, {},
                     QStringLiteral("Unknown SurfaceFill type '%1'").arg(type));
            return false;
        }

        if (obj.contains(QStringLiteral("grainStrength"))) {
            qreal strength = 0.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("grainStrength")), &strength)) {
                sink.add(selector, field + QStringLiteral(".grainStrength"), {}, {},
                         QStringLiteral("Invalid grainStrength"));
                return false;
            }
            result.setGrainStrength(strength);
        }
        if (obj.contains(QStringLiteral("grainScale"))) {
            qreal scale = 1.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("grainScale")), &scale)) {
                sink.add(selector, field + QStringLiteral(".grainScale"), {}, {},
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Non-finite floating point value"));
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Non-finite floating point value"));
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
        if (type == qMetaTypeId<TokenRef>()) {
            const TokenRef ref = value.value<TokenRef>();
            QJsonObject tagged;
            if (ref.isBuiltIn()) {
                tagged.insert(QStringLiteral("$type"), QStringLiteral("token"));
                tagged.insert(QStringLiteral("name"), ThemeTokens::tokenName(ref));
            } else {
                tagged.insert(QStringLiteral("$type"), QStringLiteral("customToken"));
                tagged.insert(QStringLiteral("key"), ref.customKey);
            }
            return tagged;
        }
        if (type == QMetaType::QVariantMap) {
            const QVariantMap map = value.toMap();
            QJsonObject obj;
            for (auto it = map.cbegin(); it != map.cend(); ++it)
                obj.insert(it.key(), encode(it.value(), sink, selector, field + QLatin1Char('.') + it.key(), effectId));
            // Wrap plain maps that collide with codec sentinel keys so round-trip is always lossless (S5-04).
            const bool collides = obj.contains(QStringLiteral("$type"))
                || (obj.size() == 1
                    && (obj.contains(QStringLiteral("token")) || obj.contains(QStringLiteral("customToken"))));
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

        sink.add(selector, field, effectId, {},
                 QStringLiteral("Unsupported QVariant type '%1' for JSON serialization")
                     .arg(QString::fromLatin1(value.typeName() ? value.typeName() : "unknown")));
        return QJsonValue::Null;
    }

    static bool decode(const QJsonValue& value, QVariant* out, CodecErrorSink& sink,
                       const QString& selector, const QString& field,
                       const QString& effectId = {}, bool allowTokenShorthand = false) {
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
                    sink.add(selector, field, effectId, {}, QStringLiteral("Non-finite number in JSON"));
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
                                effectId, false)) {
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
                // Only allow bare {"token": ...} shorthand in top-level effect properties so plain maps
                // in renderer properties, custom tokens, extras, and nested maps never silently convert (S5-04).
                if (allowTokenShorthand && obj.size() == 1 && obj.contains(QStringLiteral("token"))
                    && obj.value(QStringLiteral("token")).isString()) {
                    TokenId id = TokenId::Canvas;
                    const QString name = obj.value(QStringLiteral("token")).toString();
                    if (!CodecPrimitives::parseBuiltInTokenName(name, &id)) {
                        sink.add(selector, field, effectId, name,
                                 QStringLiteral("Unknown built-in token '%1'").arg(name));
                        return false;
                    }
                    *out = QVariant::fromValue(TokenRef::of(id));
                    return true;
                }
                if (allowTokenShorthand && obj.size() == 1 && obj.contains(QStringLiteral("customToken"))
                    && obj.value(QStringLiteral("customToken")).isString()) {
                    const QString key = obj.value(QStringLiteral("customToken")).toString();
                    if (key.isEmpty()) {
                        sink.add(selector, field, effectId, {}, QStringLiteral("Custom token key must not be empty"));
                        return false;
                    }
                    *out = QVariant::fromValue(TokenRef::custom(key));
                    return true;
                }

                QVariantMap map;
                for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
                    QVariant child;
                    if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(),
                                effectId, false)) {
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged short value"));
                return false;
            }
            *out = QVariant::fromValue(static_cast<short>(v));
            return true;
        }
        if (tag == QLatin1String("ushort")) {
            int v = 0;
            if (!CodecPrimitives::decodeInt(obj.value(QStringLiteral("value")), &v)
                || v < 0 || v > std::numeric_limits<ushort>::max()) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged ushort value"));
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged uint value"));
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged int64 value"));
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged uint64 value"));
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
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged float value"));
                return false;
            }
            const float narrowed = static_cast<float>(v);
            if (!std::isfinite(narrowed)) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid or out-of-range tagged float value"));
                return false;
            }
            *out = QVariant::fromValue(narrowed);
            return true;
        }
        if (tag == QLatin1String("double")) {
            qreal v = 0.0;
            if (!CodecPrimitives::decodeReal(obj.value(QStringLiteral("value")), &v)) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged double value"));
                return false;
            }
            *out = v;
            return true;
        }
        if (tag == QLatin1String("map")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isObject()) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged map value"));
                return false;
            }
            const QJsonObject inner = raw.toObject();
            QVariantMap map;
            for (auto it = inner.constBegin(); it != inner.constEnd(); ++it) {
                QVariant child;
                if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(), effectId, false))
                    return false;
                map.insert(it.key(), child);
            }
            *out = map;
            return true;
        }
        if (tag == QLatin1String("hash")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isObject()) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged hash value"));
                return false;
            }
            const QJsonObject inner = raw.toObject();
            QVariantHash hash;
            for (auto it = inner.constBegin(); it != inner.constEnd(); ++it) {
                QVariant child;
                if (!decode(it.value(), &child, sink, selector, field + QLatin1Char('.') + it.key(), effectId, false))
                    return false;
                hash.insert(it.key(), child);
            }
            *out = hash;
            return true;
        }
        if (tag == QLatin1String("color")) {
            QColor color;
            if (!CodecPrimitives::decodeColor(obj.value(QStringLiteral("value")), &color)) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged color value"));
                return false;
            }
            *out = color;
            return true;
        }
        if (tag == QLatin1String("point")) {
            QPoint pt;
            if (!CodecPrimitives::decodePoint(obj, &pt)) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged point value"));
                return false;
            }
            *out = pt;
            return true;
        }
        if (tag == QLatin1String("pointF")) {
            QPointF pt;
            if (!CodecPrimitives::decodePointF(obj, &pt)) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged pointF value"));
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
        if (tag == QLatin1String("token")) {
            const QString name = obj.value(QStringLiteral("name")).toString();
            TokenId id = TokenId::Canvas;
            if (!CodecPrimitives::parseBuiltInTokenName(name, &id)) {
                sink.add(selector, field, effectId, name, QStringLiteral("Unknown built-in token '%1'").arg(name));
                return false;
            }
            *out = QVariant::fromValue(TokenRef::of(id));
            return true;
        }
        if (tag == QLatin1String("customToken")) {
            const QString key = obj.value(QStringLiteral("key")).toString();
            if (key.isEmpty()) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Custom token key must not be empty"));
                return false;
            }
            *out = QVariant::fromValue(TokenRef::custom(key));
            return true;
        }
        if (tag == QLatin1String("stringList")) {
            const QJsonValue raw = obj.value(QStringLiteral("value"));
            if (!raw.isArray()) {
                sink.add(selector, field, effectId, {}, QStringLiteral("Invalid tagged stringList value"));
                return false;
            }
            QStringList result;
            for (const QJsonValue& item : raw.toArray()) {
                if (!item.isString()) {
                    sink.add(selector, field, effectId, {}, QStringLiteral("stringList entries must be strings"));
                    return false;
                }
                result.append(item.toString());
            }
            *out = result;
            return true;
        }

        sink.add(selector, field, effectId, {}, QStringLiteral("Unknown tagged value type '%1'").arg(tag));
        return false;
    }
};

class PatchFieldCodec final {
public:
    static QJsonValue encodeTokenRef(const TokenRef& ref) {
        QJsonObject obj;
        if (ref.isBuiltIn())
            obj.insert(QStringLiteral("token"), ThemeTokens::tokenName(ref));
        else
            obj.insert(QStringLiteral("customToken"), ref.customKey);
        return obj;
    }

    static bool tryDecodeTokenRef(const QJsonValue& value, TokenRef* out, bool* matchedTokenObject,
                                  CodecErrorSink& sink, const QString& selector, const QString& field) {
        *matchedTokenObject = false;
        if (!value.isObject())
            return false;
        const QJsonObject obj = value.toObject();
        if (obj.contains(QStringLiteral("token"))) {
            *matchedTokenObject = true;
            if (obj.size() != 1 || !obj.value(QStringLiteral("token")).isString()) {
                sink.add(selector, field, {}, {}, QStringLiteral("Invalid token reference object"));
                return false;
            }
            const QString name = obj.value(QStringLiteral("token")).toString();
            TokenId id = TokenId::Canvas;
            if (!CodecPrimitives::parseBuiltInTokenName(name, &id)) {
                sink.add(selector, field, {}, name, QStringLiteral("Unknown built-in token '%1'").arg(name));
                return false;
            }
            *out = TokenRef::of(id);
            return true;
        }
        if (obj.contains(QStringLiteral("customToken"))) {
            *matchedTokenObject = true;
            if (obj.size() != 1 || !obj.value(QStringLiteral("customToken")).isString()) {
                sink.add(selector, field, {}, {}, QStringLiteral("Invalid customToken reference object"));
                return false;
            }
            const QString key = obj.value(QStringLiteral("customToken")).toString();
            if (key.isEmpty()) {
                sink.add(selector, field, {}, {}, QStringLiteral("Custom token key must not be empty"));
                return false;
            }
            *out = TokenRef::custom(key);
            return true;
        }
        return false;
    }

    template <typename T, typename Encoder>
    static void insertField(QJsonObject& target, const QString& key, const StylePatchValue<T>& patchVal,
                            Encoder&& encodeFixed) {
        if (patchVal.isInherit())
            return;
        if (patchVal.isClear()) {
            target.insert(key, QJsonValue::Null);
            return;
        }
        const StyleValue<T>& styleVal = patchVal.value();
        if (styleVal.isToken())
            target.insert(key, encodeTokenRef(styleVal.tokenRef()));
        else
            target.insert(key, encodeFixed(styleVal.value()));
    }

    template <typename T, typename Decoder>
    static void decodeField(const QJsonValue& raw, StylePatchValue<T>& target, CodecErrorSink& sink,
                            const QString& selector, const QString& field, Decoder&& decodeFixed) {
        if (raw.isNull()) {
            target = StylePatchValue<T>::clear();
            return;
        }
        TokenRef tokenRef;
        bool isTokenObj = false;
        if (tryDecodeTokenRef(raw, &tokenRef, &isTokenObj, sink, selector, field)) {
            target = StylePatchValue<T>::set(StyleValue<T>(tokenRef));
            return;
        }
        if (isTokenObj)
            return;

        T fixed{};
        if (decodeFixed(raw, &fixed))
            target = StylePatchValue<T>::set(StyleValue<T>::fixed(fixed));
    }
};

class TokensJsonCodec final {
public:
    static QJsonObject encode(const ThemeTokens& tokens, CodecErrorSink& sink) {
        QJsonObject obj;
        obj.insert(QStringLiteral("canvas"), CodecPrimitives::encodeColor(tokens.canvas));
        obj.insert(QStringLiteral("surface"), CodecPrimitives::encodeColor(tokens.surface));
        obj.insert(QStringLiteral("surfaceRaised"), CodecPrimitives::encodeColor(tokens.surfaceRaised));
        obj.insert(QStringLiteral("surfaceHover"), CodecPrimitives::encodeColor(tokens.surfaceHover));
        obj.insert(QStringLiteral("surfacePressed"), CodecPrimitives::encodeColor(tokens.surfacePressed));
        obj.insert(QStringLiteral("accent"), CodecPrimitives::encodeColor(tokens.accent));
        obj.insert(QStringLiteral("accentHover"), CodecPrimitives::encodeColor(tokens.accentHover));
        obj.insert(QStringLiteral("accentPressed"), CodecPrimitives::encodeColor(tokens.accentPressed));
        obj.insert(QStringLiteral("textPrimary"), CodecPrimitives::encodeColor(tokens.textPrimary));
        obj.insert(QStringLiteral("textSecondary"), CodecPrimitives::encodeColor(tokens.textSecondary));
        obj.insert(QStringLiteral("textDisabled"), CodecPrimitives::encodeColor(tokens.textDisabled));
        obj.insert(QStringLiteral("border"), CodecPrimitives::encodeColor(tokens.border));
        obj.insert(QStringLiteral("borderHover"), CodecPrimitives::encodeColor(tokens.borderHover));
        obj.insert(QStringLiteral("focusRing"), CodecPrimitives::encodeColor(tokens.focusRing));
        obj.insert(QStringLiteral("success"), CodecPrimitives::encodeColor(tokens.success));
        obj.insert(QStringLiteral("warning"), CodecPrimitives::encodeColor(tokens.warning));
        obj.insert(QStringLiteral("error"), CodecPrimitives::encodeColor(tokens.error));

        obj.insert(QStringLiteral("shadowColor"), CodecPrimitives::encodeColor(tokens.shadowColor));
        obj.insert(QStringLiteral("shadowRadius"), tokens.shadowRadius);
        obj.insert(QStringLiteral("shadowOffset"), CodecPrimitives::encodePoint(tokens.shadowOffset));

        obj.insert(QStringLiteral("glassTint"), CodecPrimitives::encodeColor(tokens.glassTint));
        obj.insert(QStringLiteral("glassBlurRadius"), tokens.glassBlurRadius);
        obj.insert(QStringLiteral("glassDownsampleRatio"), tokens.glassDownsampleRatio);
        obj.insert(QStringLiteral("glassSaturation"), tokens.glassSaturation);
        obj.insert(QStringLiteral("glassBrightness"), tokens.glassBrightness);
        obj.insert(QStringLiteral("glassHueDegrees"), tokens.glassHueDegrees);
        obj.insert(QStringLiteral("glassEdgeHighlightColor"),
                   CodecPrimitives::encodeColor(tokens.glassEdgeHighlightColor));

        obj.insert(QStringLiteral("cornerRadius"), tokens.cornerRadius);
        obj.insert(QStringLiteral("borderWidth"), tokens.borderWidth);
        obj.insert(QStringLiteral("animationDuration"), tokens.animationDuration);
        obj.insert(QStringLiteral("easingCurve"), CodecPrimitives::easingCurveToString(tokens.easingCurve));

        if (!tokens.customTokens.isEmpty()) {
            QJsonObject customObj;
            for (auto it = tokens.customTokens.cbegin(); it != tokens.customTokens.cend(); ++it) {
                customObj.insert(it.key(), VariantJsonCodec::encode(it.value(), sink, {},
                                                                    QStringLiteral("tokens.custom.") + it.key()));
            }
            obj.insert(QStringLiteral("custom"), customObj);
        }
        return obj;
    }

    static ThemeTokens decode(const QJsonObject& obj, bool isDark, CodecErrorSink& sink) {
        ThemeTokens tokens = isDark ? ThemeTokens::dark() : ThemeTokens::light();

        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString key = it.key();
            const QJsonValue val = it.value();
            const QString field = QStringLiteral("tokens.") + key;

            if (key == QLatin1String("custom")) {
                if (!val.isObject()) {
                    sink.add({}, field, {}, {}, QStringLiteral("tokens.custom must be a JSON object"));
                    continue;
                }
                const QJsonObject customObj = val.toObject();
                for (auto cit = customObj.constBegin(); cit != customObj.constEnd(); ++cit) {
                    QVariant parsed;
                    if (VariantJsonCodec::decode(cit.value(), &parsed, sink, {}, field + QLatin1Char('.') + cit.key()))
                        tokens.setCustom(cit.key(), parsed);
                }
                continue;
            }

            if (key == QLatin1String("easingCurve")) {
                QEasingCurve::Type curve = QEasingCurve::OutCubic;
                if (!CodecPrimitives::decodeEasingCurve(val, &curve))
                    sink.add({}, field, {}, key, QStringLiteral("Invalid easingCurve value"));
                else
                    tokens.easingCurve = curve;
                continue;
            }

            if (!decodeBuiltInToken(key, val, tokens, sink, field))
                sink.add({}, field, {}, key, QStringLiteral("Unknown token '%1'").arg(key));
        }

        return tokens;
    }

private:
    static bool decodeBuiltInToken(const QString& key, const QJsonValue& val, ThemeTokens& tokens,
                                   CodecErrorSink& sink, const QString& field) {
        const auto assignColor = [&](QColor& dest) {
            QColor parsed;
            if (!CodecPrimitives::decodeColor(val, &parsed))
                sink.add({}, field, {}, key, QStringLiteral("Expected valid color string for token '%1'").arg(key));
            else
                dest = parsed;
        };
        const auto assignInt = [&](int& dest) {
            int parsed = 0;
            if (!CodecPrimitives::decodeInt(val, &parsed))
                sink.add({}, field, {}, key, QStringLiteral("Expected integer for token '%1'").arg(key));
            else
                dest = parsed;
        };
        const auto assignReal = [&](qreal& dest) {
            qreal parsed = 0.0;
            if (!CodecPrimitives::decodeReal(val, &parsed))
                sink.add({}, field, {}, key, QStringLiteral("Expected number for token '%1'").arg(key));
            else
                dest = parsed;
        };

        if (key == QLatin1String("canvas")) { assignColor(tokens.canvas); return true; }
        if (key == QLatin1String("surface")) { assignColor(tokens.surface); return true; }
        if (key == QLatin1String("surfaceRaised")) { assignColor(tokens.surfaceRaised); return true; }
        if (key == QLatin1String("surfaceHover")) { assignColor(tokens.surfaceHover); return true; }
        if (key == QLatin1String("surfacePressed")) { assignColor(tokens.surfacePressed); return true; }
        if (key == QLatin1String("accent")) { assignColor(tokens.accent); return true; }
        if (key == QLatin1String("accentHover")) { assignColor(tokens.accentHover); return true; }
        if (key == QLatin1String("accentPressed")) { assignColor(tokens.accentPressed); return true; }
        if (key == QLatin1String("textPrimary")) { assignColor(tokens.textPrimary); return true; }
        if (key == QLatin1String("textSecondary")) { assignColor(tokens.textSecondary); return true; }
        if (key == QLatin1String("textDisabled")) { assignColor(tokens.textDisabled); return true; }
        if (key == QLatin1String("border")) { assignColor(tokens.border); return true; }
        if (key == QLatin1String("borderHover")) { assignColor(tokens.borderHover); return true; }
        if (key == QLatin1String("focusRing")) { assignColor(tokens.focusRing); return true; }
        if (key == QLatin1String("success")) { assignColor(tokens.success); return true; }
        if (key == QLatin1String("warning")) { assignColor(tokens.warning); return true; }
        if (key == QLatin1String("error")) { assignColor(tokens.error); return true; }
        if (key == QLatin1String("shadowColor")) { assignColor(tokens.shadowColor); return true; }
        if (key == QLatin1String("shadowRadius")) { assignInt(tokens.shadowRadius); return true; }
        if (key == QLatin1String("shadowOffset")) {
            QPoint pt;
            if (!CodecPrimitives::decodePoint(val, &pt))
                sink.add({}, field, {}, key, QStringLiteral("Expected {x, y} object for token 'shadowOffset'"));
            else
                tokens.shadowOffset = pt;
            return true;
        }
        if (key == QLatin1String("glassTint")) { assignColor(tokens.glassTint); return true; }
        if (key == QLatin1String("glassBlurRadius")) { assignReal(tokens.glassBlurRadius); return true; }
        if (key == QLatin1String("glassDownsampleRatio")) { assignReal(tokens.glassDownsampleRatio); return true; }
        if (key == QLatin1String("glassSaturation")) { assignReal(tokens.glassSaturation); return true; }
        if (key == QLatin1String("glassBrightness")) { assignReal(tokens.glassBrightness); return true; }
        if (key == QLatin1String("glassHueDegrees")) { assignReal(tokens.glassHueDegrees); return true; }
        if (key == QLatin1String("glassEdgeHighlightColor")) { assignColor(tokens.glassEdgeHighlightColor); return true; }
        if (key == QLatin1String("cornerRadius")) { assignInt(tokens.cornerRadius); return true; }
        if (key == QLatin1String("borderWidth")) { assignReal(tokens.borderWidth); return true; }
        if (key == QLatin1String("animationDuration")) { assignInt(tokens.animationDuration); return true; }
        return false;
    }
};

class RuleJsonCodec final {
public:
    static QJsonObject encodeRule(const StyleRulePatch& rule, const QString& selector, CodecErrorSink& sink) {
        QJsonObject obj;

        if (!rule.surface().isEmpty()) {
            const QJsonObject surfaceObj = encodeSurface(rule.surface(), selector, sink);
            if (!surfaceObj.isEmpty())
                obj.insert(QStringLiteral("surface"), surfaceObj);
        }

        if (!rule.glass().isEmpty()) {
            const QJsonObject glassObj = encodeGlass(rule.glass());
            if (!glassObj.isEmpty())
                obj.insert(QStringLiteral("glass"), glassObj);
        }

        if (!rule.shadow().isEmpty()) {
            const QJsonObject shadowObj = encodeShadow(rule.shadow());
            if (!shadowObj.isEmpty())
                obj.insert(QStringLiteral("shadow"), shadowObj);
        }

        if (rule.renderer().isClear()) {
            obj.insert(QStringLiteral("renderer"), QJsonValue::Null);
        } else if (rule.renderer().isSet()) {
            const RendererSpec& spec = rule.renderer().value();
            if (!spec.isSerializable()) {
                sink.add(selector, QStringLiteral("renderer"), {}, {},
                         QStringLiteral("Runtime-only RendererSpec cannot be serialized to JSON"));
            } else {
                QJsonObject rendererObj;
                rendererObj.insert(QStringLiteral("id"), spec.rendererId);
                if (!spec.properties.isEmpty()) {
                    QJsonObject propsObj;
                    for (auto it = spec.properties.cbegin(); it != spec.properties.cend(); ++it) {
                        propsObj.insert(it.key(), VariantJsonCodec::encode(it.value(), sink, selector,
                                                                           QStringLiteral("renderer.properties.") + it.key()));
                    }
                    rendererObj.insert(QStringLiteral("properties"), propsObj);
                }
                obj.insert(QStringLiteral("renderer"), rendererObj);
            }
        }

        if (!rule.effects().isEmpty()) {
            QJsonArray effectsArr;
            for (const EffectSpec& spec : rule.effects())
                effectsArr.append(encodeEffect(spec, selector, sink));
            obj.insert(QStringLiteral("effects"), effectsArr);
        }

        if (!rule.extras().isEmpty()) {
            QJsonObject extrasObj;
            for (auto it = rule.extras().cbegin(); it != rule.extras().cend(); ++it) {
                const QString& key = it.key();
                const QString field = QStringLiteral("extras.") + key;
                PatchFieldCodec::insertField(extrasObj, key, it.value(), [&](const QVariant& fixed) {
                    return VariantJsonCodec::encode(fixed, sink, selector, field);
                });
            }
            if (!extrasObj.isEmpty())
                obj.insert(QStringLiteral("extras"), extrasObj);
        }

        return obj;
    }

    static StyleRulePatch decodeRule(const QJsonObject& obj, const QString& selector, CodecErrorSink& sink) {
        StyleRulePatch rule;
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString section = it.key();
            const QJsonValue val = it.value();
            if (section == QLatin1String("surface")) {
                decodeSurface(val, rule.surface(), selector, sink);
            } else if (section == QLatin1String("glass")) {
                decodeGlass(val, rule.glass(), selector, sink);
            } else if (section == QLatin1String("shadow")) {
                decodeShadow(val, rule.shadow(), selector, sink);
            } else if (section == QLatin1String("renderer")) {
                decodeRenderer(val, rule, selector, sink);
            } else if (section == QLatin1String("effects")) {
                decodeEffects(val, rule, selector, sink);
            } else if (section == QLatin1String("extras")) {
                decodeExtras(val, rule, selector, sink);
            } else {
                sink.add(selector, section, {}, {}, QStringLiteral("Unknown rule section '%1'").arg(section));
            }
        }
        return rule;
    }

private:
    static QJsonObject encodeSurface(const SurfaceStylePatch& surface, const QString& selector, CodecErrorSink& sink) {
        QJsonObject obj;

        QJsonObject bgObj;
        QJsonObject borderObj;
        QJsonObject contentObj;
        for (const StateSlot slot : kAllStateSlots) {
            const QString state = CodecPrimitives::slotName(slot);
            PatchFieldCodec::insertField(bgObj, state, surface.background.at(slot), [&](const SurfaceFill& fill) {
                return FillJsonCodec::encode(fill, sink, selector, QStringLiteral("surface.background.") + state);
            });
            PatchFieldCodec::insertField(borderObj, state, surface.border.at(slot), [](const QColor& color) {
                return CodecPrimitives::encodeColor(color);
            });
            PatchFieldCodec::insertField(contentObj, state, surface.content.at(slot), [](const QColor& color) {
                return CodecPrimitives::encodeColor(color);
            });
        }
        if (!bgObj.isEmpty())
            obj.insert(QStringLiteral("background"), bgObj);
        if (!borderObj.isEmpty())
            obj.insert(QStringLiteral("border"), borderObj);
        if (!contentObj.isEmpty())
            obj.insert(QStringLiteral("content"), contentObj);

        PatchFieldCodec::insertField(obj, QStringLiteral("cornerRadius"), surface.cornerRadius,
                                     [](int v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("borderWidth"), surface.borderWidth,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("animationDuration"), surface.animationDuration,
                                     [](int v) { return QJsonValue(v); });
        return obj;
    }

    static void decodeSurface(const QJsonValue& value, SurfaceStylePatch& surface,
                              const QString& selector, CodecErrorSink& sink) {
        if (!value.isObject()) {
            sink.add(selector, QStringLiteral("surface"), {}, {}, QStringLiteral("surface must be a JSON object"));
            return;
        }
        const QJsonObject obj = value.toObject();
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString key = it.key();
            const QJsonValue val = it.value();
            const QString field = QStringLiteral("surface.") + key;

            if (key == QLatin1String("background")) {
                if (!val.isObject()) {
                    sink.add(selector, field, {}, {}, QStringLiteral("surface.background must be a JSON object"));
                    continue;
                }
                const QJsonObject stateObj = val.toObject();
                for (auto sit = stateObj.constBegin(); sit != stateObj.constEnd(); ++sit) {
                    StateSlot slot = StateSlot::Normal;
                    const QString stateField = field + QLatin1Char('.') + sit.key();
                    if (!CodecPrimitives::parseStateSlot(sit.key(), &slot)) {
                        sink.add(selector, stateField, {}, {}, QStringLiteral("Unknown state slot '%1'").arg(sit.key()));
                        continue;
                    }
                    PatchFieldCodec::decodeField(sit.value(), surface.background.at(slot), sink, selector, stateField,
                                                 [&](const QJsonValue& raw, SurfaceFill* out) {
                                                     return FillJsonCodec::decode(raw, out, sink, selector, stateField);
                                                 });
                }
            } else if (key == QLatin1String("border") || key == QLatin1String("content")) {
                if (!val.isObject()) {
                    sink.add(selector, field, {}, {}, QStringLiteral("%1 must be a JSON object").arg(field));
                    continue;
                }
                auto& targetStates = (key == QLatin1String("border")) ? surface.border : surface.content;
                const QJsonObject stateObj = val.toObject();
                for (auto sit = stateObj.constBegin(); sit != stateObj.constEnd(); ++sit) {
                    StateSlot slot = StateSlot::Normal;
                    const QString stateField = field + QLatin1Char('.') + sit.key();
                    if (!CodecPrimitives::parseStateSlot(sit.key(), &slot)) {
                        sink.add(selector, stateField, {}, {}, QStringLiteral("Unknown state slot '%1'").arg(sit.key()));
                        continue;
                    }
                    PatchFieldCodec::decodeField(sit.value(), targetStates.at(slot), sink, selector, stateField,
                                                 [&](const QJsonValue& raw, QColor* out) {
                                                     if (!CodecPrimitives::decodeColor(raw, out)) {
                                                         sink.add(selector, stateField, {}, {},
                                                                  QStringLiteral("Expected valid color string"));
                                                         return false;
                                                     }
                                                     return true;
                                                 });
                }
            } else if (key == QLatin1String("cornerRadius")) {
                PatchFieldCodec::decodeField(val, surface.cornerRadius, sink, selector, field,
                                             [&](const QJsonValue& raw, int* out) {
                                                 if (!CodecPrimitives::decodeInt(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected integer"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else if (key == QLatin1String("borderWidth")) {
                PatchFieldCodec::decodeField(val, surface.borderWidth, sink, selector, field,
                                             [&](const QJsonValue& raw, qreal* out) {
                                                 if (!CodecPrimitives::decodeReal(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected number"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else if (key == QLatin1String("animationDuration")) {
                PatchFieldCodec::decodeField(val, surface.animationDuration, sink, selector, field,
                                             [&](const QJsonValue& raw, int* out) {
                                                 if (!CodecPrimitives::decodeInt(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected integer"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else {
                sink.add(selector, field, {}, {}, QStringLiteral("Unknown surface field '%1'").arg(key));
            }
        }
    }

    static QJsonObject encodeGlass(const GlassPatch& glass) {
        QJsonObject obj;
        PatchFieldCodec::insertField(obj, QStringLiteral("enabled"), glass.enabled,
                                     [](bool v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("blurRadius"), glass.blurRadius,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("downsampleRatio"), glass.downsampleRatio,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("tint"), glass.tint,
                                     [](const QColor& c) { return CodecPrimitives::encodeColor(c); });
        PatchFieldCodec::insertField(obj, QStringLiteral("saturation"), glass.saturation,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("brightness"), glass.brightness,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("hueDegrees"), glass.hueDegrees,
                                     [](qreal v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("edgeHighlight"), glass.edgeHighlight,
                                     [](bool v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("edgeHighlightColor"), glass.edgeHighlightColor,
                                     [](const QColor& c) { return CodecPrimitives::encodeColor(c); });
        PatchFieldCodec::insertField(obj, QStringLiteral("realtime"), glass.realtime,
                                     [](bool v) { return QJsonValue(v); });
        return obj;
    }

    static void decodeGlass(const QJsonValue& value, GlassPatch& glass,
                            const QString& selector, CodecErrorSink& sink) {
        if (!value.isObject()) {
            sink.add(selector, QStringLiteral("glass"), {}, {}, QStringLiteral("glass must be a JSON object"));
            return;
        }
        const QJsonObject obj = value.toObject();
        const auto decodeBool = [&](const QJsonValue& v, StylePatchValue<bool>& target, const QString& field) {
            PatchFieldCodec::decodeField(v, target, sink, selector, field, [&](const QJsonValue& raw, bool* out) {
                if (!raw.isBool()) {
                    sink.add(selector, field, {}, {}, QStringLiteral("Expected boolean"));
                    return false;
                }
                *out = raw.toBool();
                return true;
            });
        };
        const auto decodeRealField = [&](const QJsonValue& v, StylePatchValue<qreal>& target, const QString& field) {
            PatchFieldCodec::decodeField(v, target, sink, selector, field, [&](const QJsonValue& raw, qreal* out) {
                if (!CodecPrimitives::decodeReal(raw, out)) {
                    sink.add(selector, field, {}, {}, QStringLiteral("Expected number"));
                    return false;
                }
                return true;
            });
        };
        const auto decodeColorField = [&](const QJsonValue& v, StylePatchValue<QColor>& target, const QString& field) {
            PatchFieldCodec::decodeField(v, target, sink, selector, field, [&](const QJsonValue& raw, QColor* out) {
                if (!CodecPrimitives::decodeColor(raw, out)) {
                    sink.add(selector, field, {}, {}, QStringLiteral("Expected valid color string"));
                    return false;
                }
                return true;
            });
        };

        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString key = it.key();
            const QString field = QStringLiteral("glass.") + key;
            if (key == QLatin1String("enabled")) decodeBool(it.value(), glass.enabled, field);
            else if (key == QLatin1String("blurRadius")) decodeRealField(it.value(), glass.blurRadius, field);
            else if (key == QLatin1String("downsampleRatio")) decodeRealField(it.value(), glass.downsampleRatio, field);
            else if (key == QLatin1String("tint")) decodeColorField(it.value(), glass.tint, field);
            else if (key == QLatin1String("saturation")) decodeRealField(it.value(), glass.saturation, field);
            else if (key == QLatin1String("brightness")) decodeRealField(it.value(), glass.brightness, field);
            else if (key == QLatin1String("hueDegrees")) decodeRealField(it.value(), glass.hueDegrees, field);
            else if (key == QLatin1String("edgeHighlight")) decodeBool(it.value(), glass.edgeHighlight, field);
            else if (key == QLatin1String("edgeHighlightColor")) decodeColorField(it.value(), glass.edgeHighlightColor, field);
            else if (key == QLatin1String("realtime")) decodeBool(it.value(), glass.realtime, field);
            else sink.add(selector, field, {}, {}, QStringLiteral("Unknown glass field '%1'").arg(key));
        }
    }

    static QJsonObject encodeShadow(const ShadowPatch& shadow) {
        QJsonObject obj;
        PatchFieldCodec::insertField(obj, QStringLiteral("visible"), shadow.visible,
                                     [](bool v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("color"), shadow.color,
                                     [](const QColor& c) { return CodecPrimitives::encodeColor(c); });
        PatchFieldCodec::insertField(obj, QStringLiteral("radius"), shadow.radius,
                                     [](int v) { return QJsonValue(v); });
        PatchFieldCodec::insertField(obj, QStringLiteral("offset"), shadow.offset,
                                     [](const QPoint& pt) { return CodecPrimitives::encodePoint(pt); });
        return obj;
    }

    static void decodeShadow(const QJsonValue& value, ShadowPatch& shadow,
                             const QString& selector, CodecErrorSink& sink) {
        if (!value.isObject()) {
            sink.add(selector, QStringLiteral("shadow"), {}, {}, QStringLiteral("shadow must be a JSON object"));
            return;
        }
        const QJsonObject obj = value.toObject();
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString key = it.key();
            const QString field = QStringLiteral("shadow.") + key;
            if (key == QLatin1String("visible")) {
                PatchFieldCodec::decodeField(it.value(), shadow.visible, sink, selector, field,
                                             [&](const QJsonValue& raw, bool* out) {
                                                 if (!raw.isBool()) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected boolean"));
                                                     return false;
                                                 }
                                                 *out = raw.toBool();
                                                 return true;
                                             });
            } else if (key == QLatin1String("color")) {
                PatchFieldCodec::decodeField(it.value(), shadow.color, sink, selector, field,
                                             [&](const QJsonValue& raw, QColor* out) {
                                                 if (!CodecPrimitives::decodeColor(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected valid color string"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else if (key == QLatin1String("radius")) {
                PatchFieldCodec::decodeField(it.value(), shadow.radius, sink, selector, field,
                                             [&](const QJsonValue& raw, int* out) {
                                                 if (!CodecPrimitives::decodeInt(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected integer"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else if (key == QLatin1String("offset")) {
                PatchFieldCodec::decodeField(it.value(), shadow.offset, sink, selector, field,
                                             [&](const QJsonValue& raw, QPoint* out) {
                                                 if (!CodecPrimitives::decodePoint(raw, out)) {
                                                     sink.add(selector, field, {}, {}, QStringLiteral("Expected {x, y} object"));
                                                     return false;
                                                 }
                                                 return true;
                                             });
            } else {
                sink.add(selector, field, {}, {}, QStringLiteral("Unknown shadow field '%1'").arg(key));
            }
        }
    }

    static void decodeRenderer(const QJsonValue& value, StyleRulePatch& rule,
                               const QString& selector, CodecErrorSink& sink) {
        if (value.isNull()) {
            rule.clearRenderer();
            return;
        }
        if (value.isString()) {
            const QString id = value.toString();
            rule.setRenderer(id.isEmpty() ? RendererSpec::defaultRenderer() : RendererSpec::registered(id));
            return;
        }
        if (!value.isObject()) {
            sink.add(selector, QStringLiteral("renderer"), {}, {},
                     QStringLiteral("renderer must be null, a string ID, or a JSON object"));
            return;
        }
        const QJsonObject obj = value.toObject();
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            if (it.key() != QLatin1String("id") && it.key() != QLatin1String("properties")) {
                sink.add(selector, QStringLiteral("renderer.") + it.key(), {}, {},
                         QStringLiteral("Unknown renderer field '%1'").arg(it.key()));
            }
        }
        const QJsonValue idVal = obj.value(QStringLiteral("id"));
        if (!idVal.isString()) {
            sink.add(selector, QStringLiteral("renderer.id"), {}, {}, QStringLiteral("renderer.id must be a string"));
            return;
        }
        const QString id = idVal.toString();
        QVariantMap properties;
        if (obj.contains(QStringLiteral("properties"))) {
            const QJsonValue propsVal = obj.value(QStringLiteral("properties"));
            if (!propsVal.isObject()) {
                sink.add(selector, QStringLiteral("renderer.properties"), {}, {},
                         QStringLiteral("renderer.properties must be a JSON object"));
                return;
            }
            const QJsonObject propsObj = propsVal.toObject();
            for (auto pit = propsObj.constBegin(); pit != propsObj.constEnd(); ++pit) {
                QVariant decoded;
                if (VariantJsonCodec::decode(pit.value(), &decoded, sink, selector,
                                             QStringLiteral("renderer.properties.") + pit.key())) {
                    properties.insert(pit.key(), decoded);
                }
            }
        }
        rule.setRenderer(id.isEmpty() ? RendererSpec::defaultRenderer() : RendererSpec::registered(id, properties));
    }

    static QString operationToString(EffectOperation op) {
        switch (op) {
            case EffectOperation::Add: return QStringLiteral("add");
            case EffectOperation::Patch: return QStringLiteral("patch");
            case EffectOperation::Disable: return QStringLiteral("disable");
            case EffectOperation::Remove: return QStringLiteral("remove");
        }
        return QStringLiteral("add");
    }

    static bool decodeOperation(const QJsonValue& value, EffectOperation* out) {
        if (!value.isString())
            return false;
        const QString text = value.toString().trimmed().toLower();
        if (text == QLatin1String("add")) {
            *out = EffectOperation::Add;
            return true;
        }
        if (text == QLatin1String("patch")) {
            *out = EffectOperation::Patch;
            return true;
        }
        if (text == QLatin1String("disable")) {
            *out = EffectOperation::Disable;
            return true;
        }
        if (text == QLatin1String("remove")) {
            *out = EffectOperation::Remove;
            return true;
        }
        return false;
    }

    static QJsonObject encodeEffect(const EffectSpec& spec, const QString& selector, CodecErrorSink& sink) {
        QJsonObject obj;
        obj.insert(QStringLiteral("operation"), operationToString(spec.operation));
        obj.insert(QStringLiteral("effectId"), spec.effectId);
        if (spec.enabled.has_value())
            obj.insert(QStringLiteral("enabled"), *spec.enabled);
        if (spec.zOrder.has_value())
            obj.insert(QStringLiteral("zOrder"), *spec.zOrder);
        if (!spec.properties.isEmpty()) {
            QJsonObject propsObj;
            for (auto it = spec.properties.cbegin(); it != spec.properties.cend(); ++it) {
                propsObj.insert(it.key(), VariantJsonCodec::encode(
                    it.value(), sink, selector,
                    QStringLiteral("effects.%1.%2").arg(spec.effectId, it.key()), spec.effectId));
            }
            obj.insert(QStringLiteral("properties"), propsObj);
        }
        return obj;
    }

    static void decodeEffects(const QJsonValue& value, StyleRulePatch& rule,
                              const QString& selector, CodecErrorSink& sink) {
        if (!value.isArray()) {
            sink.add(selector, QStringLiteral("effects"), {}, {}, QStringLiteral("effects must be a JSON array"));
            return;
        }
        const QJsonArray arr = value.toArray();
        for (int i = 0; i < arr.size(); ++i) {
            const QString entryField = QStringLiteral("effects[%1]").arg(i);
            if (!arr.at(i).isObject()) {
                sink.add(selector, entryField, {}, {}, QStringLiteral("Effect entry must be a JSON object"));
                continue;
            }
            const QJsonObject obj = arr.at(i).toObject();
            const QString effectId = obj.value(QStringLiteral("effectId")).toString();
            if (effectId.trimmed().isEmpty()) {
                sink.add(selector, entryField + QStringLiteral(".effectId"), {}, {},
                         QStringLiteral("Effect entry requires a non-empty effectId"));
                continue;
            }

            EffectOperation op = EffectOperation::Add;
            if (obj.contains(QStringLiteral("operation"))
                && !decodeOperation(obj.value(QStringLiteral("operation")), &op)) {
                sink.add(selector, entryField + QStringLiteral(".operation"), effectId, {},
                         QStringLiteral("Unknown effect operation '%1'").arg(obj.value(QStringLiteral("operation")).toString()));
                continue;
            }

            EffectSpec spec;
            spec.effectId = effectId;
            spec.operation = op;

            for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
                const QString key = it.key();
                if (key == QLatin1String("effectId") || key == QLatin1String("operation"))
                    continue;
                if (key == QLatin1String("enabled")) {
                    if (!it.value().isBool()) {
                        sink.add(selector, QStringLiteral("effects.%1.enabled").arg(effectId), effectId, {},
                                 QStringLiteral("Effect enabled must be a boolean"));
                    } else {
                        spec.enabled = it.value().toBool();
                    }
                } else if (key == QLatin1String("zOrder")) {
                    int z = 0;
                    if (!CodecPrimitives::decodeInt(it.value(), &z)) {
                        sink.add(selector, QStringLiteral("effects.%1.zOrder").arg(effectId), effectId, {},
                                 QStringLiteral("Effect zOrder must be an integer"));
                    } else {
                        spec.zOrder = z;
                    }
                } else if (key == QLatin1String("properties")) {
                    if (!it.value().isObject()) {
                        sink.add(selector, QStringLiteral("effects.%1.properties").arg(effectId), effectId, {},
                                 QStringLiteral("Effect properties must be a JSON object"));
                    } else {
                        const QJsonObject propsObj = it.value().toObject();
                        for (auto pit = propsObj.constBegin(); pit != propsObj.constEnd(); ++pit) {
                            QVariant decoded;
                            if (VariantJsonCodec::decode(
                                    pit.value(), &decoded, sink, selector,
                                    QStringLiteral("effects.%1.%2").arg(effectId, pit.key()), effectId, true)) {
                                spec.properties.insert(pit.key(), decoded);
                            }
                        }
                    }
                } else {
                    sink.add(selector, QStringLiteral("effects.%1.%2").arg(effectId, key), effectId, {},
                             QStringLiteral("Unknown effect entry field '%1'").arg(key));
                }
            }

            switch (spec.operation) {
                case EffectOperation::Add:
                    rule.addEffect(std::move(spec));
                    break;
                case EffectOperation::Patch:
                    rule.patchEffect(std::move(spec));
                    break;
                case EffectOperation::Disable:
                    rule.disableEffect(spec.effectId);
                    break;
                case EffectOperation::Remove:
                    rule.removeEffect(spec.effectId);
                    break;
            }
        }
    }

    static void decodeExtras(const QJsonValue& value, StyleRulePatch& rule,
                             const QString& selector, CodecErrorSink& sink) {
        if (!value.isObject()) {
            sink.add(selector, QStringLiteral("extras"), {}, {}, QStringLiteral("extras must be a JSON object"));
            return;
        }
        const QJsonObject obj = value.toObject();
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QString field = QStringLiteral("extras.") + it.key();
            StylePatchValue<QVariant> decoded;
            PatchFieldCodec::decodeField(it.value(), decoded, sink, selector, field,
                                         [&](const QJsonValue& raw, QVariant* out) {
                                             return VariantJsonCodec::decode(raw, out, sink, selector, field);
                                         });
            if (!decoded.isInherit())
                rule.setExtra(it.key(), decoded);
        }
    }
};

class PatchJsonCodec final {
public:
    static QJsonObject encodeRulesObject(const ThemePatch& patch, CodecErrorSink& sink) {
        QJsonObject rulesObj;
        const auto& rules = patch.rules();
        for (auto it = rules.cbegin(); it != rules.cend(); ++it) {
            const QString selector = it.key().toString();
            const QJsonObject encoded = RuleJsonCodec::encodeRule(it.value(), selector, sink);
            if (!encoded.isEmpty())
                rulesObj.insert(selector, encoded);
        }
        return rulesObj;
    }

    static ThemePatch decodeRulesObject(const QJsonObject& rulesObj, CodecErrorSink& sink) {
        ThemePatch patch;
        for (auto it = rulesObj.constBegin(); it != rulesObj.constEnd(); ++it) {
            const QString selectorText = it.key();
            bool validSelector = false;
            const StyleSelector selector = StyleSelector::parse(selectorText, &validSelector);
            if (!validSelector) {
                sink.add(selectorText, QStringLiteral("selector"), {}, {},
                         QStringLiteral("Invalid selector syntax: '%1'").arg(selectorText));
                continue;
            }
            if (!it.value().isObject()) {
                sink.add(selectorText, QStringLiteral("rules.") + selectorText, {}, {},
                         QStringLiteral("Rule entry must be a JSON object"));
                continue;
            }
            patch.rule(selector).mergeFrom(RuleJsonCodec::decodeRule(it.value().toObject(), selectorText, sink));
        }
        return patch;
    }
};

} // namespace

QJsonObject ThemeCodec::themeToJsonObject(const Theme& theme, QVector<StyleValidationError>* errors) {
    CodecErrorSink sink;
    sink.themeId = theme.name();

    if (!theme.isValid()) {
        sink.add({}, QStringLiteral("id"), {}, {}, QStringLiteral("Theme must be valid with a non-empty name"));
        if (errors)
            *errors = sink.errors;
        return {};
    }

    const ThemeSnapshotPtr snap = theme.snapshot();
    if (!snap || !snap->isValid()) {
        sink.add({}, QStringLiteral("id"), {}, {}, QStringLiteral("Theme snapshot must have a non-empty name"));
        if (errors)
            *errors = sink.errors;
        return {};
    }

    // Reject V2 sparse theme configurations that V1 schema version 1 cannot serialize losslessly (D-045).
    if (!snap->globalProperties().isEmpty()) {
        sink.add({}, QStringLiteral("globalProperties"), {}, {},
                 QStringLiteral("ThemeCodec V1 cannot losslessly serialize V2 global properties"));
    }
    if (!snap->globalStateProperties().isEmpty()) {
        sink.add({}, QStringLiteral("globalStateProperties"), {}, {},
                 QStringLiteral("ThemeCodec V1 cannot losslessly serialize V2 global state properties"));
    }
    if (!snap->widgetStyles().isEmpty()) {
        sink.add({}, QStringLiteral("widgets"), {}, {},
                 QStringLiteral("ThemeCodec V1 cannot losslessly serialize V2 widget styles"));
    }
    if (!snap->themeEffects().isEmpty()) {
        sink.add({}, QStringLiteral("effects"), {}, {},
                 QStringLiteral("ThemeCodec V1 cannot losslessly serialize V2 theme effects"));
    }
    if (!LegacyThemeBridge::hasPayload(*snap)) {
        sink.add({}, QStringLiteral("version"), {}, {},
                 QStringLiteral("ThemeCodec V1 requires a legacy V1 token/rule payload; V2 sparse themes require V2 codec"));
    }
    if (snap->colorScheme() == ColorScheme::Unspecified) {
        sink.add({}, QStringLiteral("colorScheme"), {}, {},
                 QStringLiteral("ThemeCodec V1 cannot losslessly serialize ColorScheme::Unspecified"));
    }

    if (sink.hasErrors()) {
        if (errors)
            *errors = sink.errors;
        return {};
    }

    const bool isDark = (snap->colorScheme() == ColorScheme::Dark);
    const ThemeTokens* activeTokens = LegacyThemeBridge::tokens(*snap);
    const ThemePatch* activeRules = LegacyThemeBridge::rules(*snap);

    QJsonObject root;
    root.insert(QStringLiteral("version"), currentSchemaVersion);
    root.insert(QStringLiteral("id"), snap->name());
    root.insert(QStringLiteral("isDark"), isDark);
    root.insert(QStringLiteral("tokens"), TokensJsonCodec::encode(*activeTokens, sink));
    root.insert(QStringLiteral("rules"), PatchJsonCodec::encodeRulesObject(*activeRules, sink));
    if (snap->hasNativeStyleSheet())
        root.insert(QStringLiteral("nativeStyleSheet"), snap->nativeStyleSheet());

    if (errors)
        *errors = sink.errors;
    if (sink.hasErrors())
        return {};
    return root;
}

QByteArray ThemeCodec::themeToJson(const Theme& theme, QJsonDocument::JsonFormat format,
                                   QVector<StyleValidationError>* errors) {
    const QJsonObject obj = themeToJsonObject(theme, errors);
    if (obj.isEmpty())
        return {};
    return QJsonDocument(obj).toJson(format);
}

Theme ThemeCodec::themeFromJsonObject(const QJsonObject& object,
                                      const EffectSchemaTable* effectSchemas,
                                      QVector<StyleValidationError>* errors) {
    CodecErrorSink sink;
    const QString themeId = object.value(QStringLiteral("id")).toString();
    sink.themeId = themeId;

    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        const QString key = it.key();
        if (key != QLatin1String("version") && key != QLatin1String("id")
            && key != QLatin1String("isDark") && key != QLatin1String("tokens")
            && key != QLatin1String("rules") && key != QLatin1String("nativeStyleSheet")) {
            sink.add({}, key, {}, {}, QStringLiteral("Unknown top-level theme field '%1'").arg(key));
        }
    }

    if (object.contains(QStringLiteral("version"))) {
        int version = 0;
        if (!CodecPrimitives::decodeInt(object.value(QStringLiteral("version")), &version)
            || version != currentSchemaVersion) {
            sink.add({}, QStringLiteral("version"), {}, {},
                     QStringLiteral("Unsupported theme JSON schema version"));
        }
    }

    if (!object.value(QStringLiteral("id")).isString() || themeId.trimmed().isEmpty()) {
        sink.add({}, QStringLiteral("id"), {}, {}, QStringLiteral("Theme id must be a non-empty string"));
    }

    bool isDark = false;
    if (object.contains(QStringLiteral("isDark"))) {
        if (!object.value(QStringLiteral("isDark")).isBool())
            sink.add({}, QStringLiteral("isDark"), {}, {}, QStringLiteral("Theme isDark must be a boolean"));
        else
            isDark = object.value(QStringLiteral("isDark")).toBool();
    }

    ThemeTokens tokens = isDark ? ThemeTokens::dark() : ThemeTokens::light();
    if (object.contains(QStringLiteral("tokens"))) {
        const QJsonValue tokensVal = object.value(QStringLiteral("tokens"));
        if (!tokensVal.isObject())
            sink.add({}, QStringLiteral("tokens"), {}, {}, QStringLiteral("Theme tokens must be a JSON object"));
        else
            tokens = TokensJsonCodec::decode(tokensVal.toObject(), isDark, sink);
    }

    ThemePatch rules;
    if (object.contains(QStringLiteral("rules"))) {
        const QJsonValue rulesVal = object.value(QStringLiteral("rules"));
        if (!rulesVal.isObject())
            sink.add({}, QStringLiteral("rules"), {}, {}, QStringLiteral("Theme rules must be a JSON object"));
        else
            rules = PatchJsonCodec::decodeRulesObject(rulesVal.toObject(), sink);
    }

    const bool hasNativeStyleSheet = object.contains(QStringLiteral("nativeStyleSheet"));
    QString nativeStyleSheet;
    if (hasNativeStyleSheet) {
        const QJsonValue qssVal = object.value(QStringLiteral("nativeStyleSheet"));
        if (!qssVal.isString()) {
            sink.add({}, QStringLiteral("nativeStyleSheet"), {}, {},
                     QStringLiteral("Theme nativeStyleSheet must be a string"));
        } else {
            nativeStyleSheet = qssVal.toString();
        }
    }

    if (sink.hasErrors()) {
        if (errors)
            *errors = std::move(sink.errors);
        return {};
    }

    Theme result = LegacyThemeBridge::make(themeId, isDark, std::move(tokens), std::move(rules),
                                           nativeStyleSheet);
    if (hasNativeStyleSheet && nativeStyleSheet.isEmpty())
        result.setNativeStyleSheet(QString());
    const ThemeSnapshotPtr snap = result.snapshot();
    const QVector<StyleValidationError> validationErrors =
        snap ? LegacyThemeBridge::validate(*snap, effectSchemas) : QVector<StyleValidationError>{};
    if (!snap || !validationErrors.isEmpty()) {
        if (errors)
            *errors = validationErrors;
        return {};
    }
    if (errors)
        errors->clear();
    return result;
}

Theme ThemeCodec::themeFromJson(const QByteArray& json,
                                const EffectSchemaTable* effectSchemas,
                                QVector<StyleValidationError>* errors) {
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errors) {
            errors->clear();
            StyleValidationError err;
            err.field = QStringLiteral("$");
            err.message = parseError.error != QJsonParseError::NoError
                ? QStringLiteral("JSON parse error at offset %1: %2")
                      .arg(parseError.offset)
                      .arg(parseError.errorString())
                : QStringLiteral("Root JSON value must be an object");
            errors->append(std::move(err));
        }
        return {};
    }

    return themeFromJsonObject(doc.object(), effectSchemas, errors);
}

QJsonObject ThemeCodec::patchToJsonObject(const ThemePatch& patch, QVector<StyleValidationError>* errors) {
    CodecErrorSink sink;
    if (patch.hasInvalidSelectors()) {
        for (const QString& invalid : patch.invalidSelectors()) {
            sink.add(invalid, QStringLiteral("selector"), {}, {},
                     QStringLiteral("Cannot serialize patch with invalid selector '%1'").arg(invalid));
        }
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), currentSchemaVersion);
    root.insert(QStringLiteral("rules"), PatchJsonCodec::encodeRulesObject(patch, sink));

    if (errors)
        *errors = sink.errors;
    if (sink.hasErrors())
        return {};
    return root;
}

QByteArray ThemeCodec::patchToJson(const ThemePatch& patch, QJsonDocument::JsonFormat format,
                                   QVector<StyleValidationError>* errors) {
    const QJsonObject obj = patchToJsonObject(patch, errors);
    if (obj.isEmpty())
        return {};
    return QJsonDocument(obj).toJson(format);
}

ThemePatch ThemeCodec::patchFromJsonObject(const QJsonObject& object,
                                           const EffectSchemaTable* effectSchemas,
                                           const ThemeTokens* tokens,
                                           bool* ok,
                                           QVector<StyleValidationError>* errors) {
    CodecErrorSink sink;
    QJsonObject rulesObj;

    if (object.contains(QStringLiteral("rules")) || object.contains(QStringLiteral("version"))) {
        for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
            if (it.key() != QLatin1String("version") && it.key() != QLatin1String("rules")) {
                sink.add({}, it.key(), {}, {}, QStringLiteral("Unknown patch field '%1'").arg(it.key()));
            }
        }
        if (object.contains(QStringLiteral("version"))) {
            int version = 0;
            if (!CodecPrimitives::decodeInt(object.value(QStringLiteral("version")), &version)
                || version != currentSchemaVersion) {
                sink.add({}, QStringLiteral("version"), {}, {},
                         QStringLiteral("Unsupported patch JSON schema version"));
            }
        }
        const QJsonValue rulesVal = object.value(QStringLiteral("rules"));
        if (!rulesVal.isObject())
            sink.add({}, QStringLiteral("rules"), {}, {}, QStringLiteral("Patch rules must be a JSON object"));
        else
            rulesObj = rulesVal.toObject();
    } else {
        // Also accept a bare selector -> rule map object directly for convenience.
        rulesObj = object;
    }

    ThemePatch patch = PatchJsonCodec::decodeRulesObject(rulesObj, sink);

    if (!sink.hasErrors()) {
        const QVector<StyleValidationError> validationErrors =
            StyleResolver::validatePatch(patch, tokens, effectSchemas, {}, false);
        for (const StyleValidationError& err : validationErrors)
            sink.errors.append(err);
    }

    if (sink.hasErrors()) {
        if (ok)
            *ok = false;
        if (errors)
            *errors = std::move(sink.errors);
        return {};
    }

    if (ok)
        *ok = true;
    if (errors)
        errors->clear();
    return patch;
}

ThemePatch ThemeCodec::patchFromJson(const QByteArray& json,
                                     const EffectSchemaTable* effectSchemas,
                                     const ThemeTokens* tokens,
                                     bool* ok,
                                     QVector<StyleValidationError>* errors) {
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (ok)
            *ok = false;
        if (errors) {
            errors->clear();
            StyleValidationError err;
            err.field = QStringLiteral("$");
            err.message = parseError.error != QJsonParseError::NoError
                ? QStringLiteral("JSON parse error at offset %1: %2")
                      .arg(parseError.offset)
                      .arg(parseError.errorString())
                : QStringLiteral("Root JSON value must be an object");
            errors->append(std::move(err));
        }
        return {};
    }

    return patchFromJsonObject(doc.object(), effectSchemas, tokens, ok, errors);
}

} // namespace animatedwidgets

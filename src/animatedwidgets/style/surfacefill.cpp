#include "animatedwidgets/style/surfacefill.h"

#include <QRegularExpression>
#include <QStringList>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace animatedwidgets {
namespace {

QString formatNumber(qreal value) {
    QString text = QString::number(value, 'f', 2);
    while (text.contains(QLatin1Char('.')) && (text.endsWith(QLatin1Char('0')) || text.endsWith(QLatin1Char('.'))))
        text.chop(1);
    return text.isEmpty() ? QStringLiteral("0") : text;
}

QString formatCssColor(const QColor& color) {
    if (!color.isValid())
        return QStringLiteral("rgba(0, 0, 0, 0)");
    if (color.alpha() == 255)
        return color.name();
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(color.alpha());
}

QColor parseCssColor(const QString& raw, bool* ok = nullptr) {
    const QString text = raw.trimmed();
    if (text.isEmpty()) {
        if (ok)
            *ok = false;
        return {};
    }

    if (text.compare(QStringLiteral("transparent"), Qt::CaseInsensitive) == 0) {
        if (ok)
            *ok = true;
        return Qt::transparent;
    }

    static const QRegularExpression rgbaPattern(
        QStringLiteral(R"(^rgba?\(\s*([0-9]+)\s*,\s*([0-9]+)\s*,\s*([0-9]+)(?:\s*,\s*([0-9]*\.?[0-9]+%?))?\s*\)$)"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = rgbaPattern.match(text);
    if (match.hasMatch()) {
        const int r = qBound(0, match.captured(1).toInt(), 255);
        const int g = qBound(0, match.captured(2).toInt(), 255);
        const int b = qBound(0, match.captured(3).toInt(), 255);
        int a = 255;
        const QString alphaToken = match.captured(4);
        if (!alphaToken.isEmpty()) {
            if (alphaToken.endsWith(QLatin1Char('%'))) {
                a = qBound(0, qRound(alphaToken.left(alphaToken.size() - 1).toDouble() * 2.55), 255);
            } else if (alphaToken.contains(QLatin1Char('.'))) {
                const double f = alphaToken.toDouble();
                a = f <= 1.0 ? qBound(0, qRound(f * 255.0), 255) : qBound(0, qRound(f), 255);
            } else {
                const int v = alphaToken.toInt();
                a = qBound(0, v, 255);
            }
        }
        if (ok)
            *ok = true;
        return QColor(r, g, b, a);
    }

    const QColor direct(text);
    if (ok)
        *ok = direct.isValid();
    return direct;
}

QStringList splitTopLevel(const QString& text, QChar separator) {
    QStringList parts;
    int depth = 0;
    QChar quote;
    int start = 0;
    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (!quote.isNull()) {
            if (ch == QLatin1Char('\\') && i + 1 < text.size()) {
                ++i;
            } else if (ch == quote) {
                quote = QChar();
            }
            continue;
        }
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            quote = ch;
        } else if (ch == QLatin1Char('(')) {
            ++depth;
        } else if (ch == QLatin1Char(')')) {
            depth = qMax(0, depth - 1);
        } else if (ch == separator && depth == 0) {
            parts.append(text.mid(start, i - start).trimmed());
            start = i + 1;
        }
    }
    parts.append(text.mid(start).trimmed());
    return parts;
}

QString escapeQuoted(QString text) {
    text.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    text.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return text;
}

QString unquote(const QString& raw) {
    QString text = raw.trimmed();
    if (text.size() >= 2 && ((text.startsWith(QLatin1Char('"')) && text.endsWith(QLatin1Char('"')))
                             || (text.startsWith(QLatin1Char('\'')) && text.endsWith(QLatin1Char('\''))))) {
        text = text.mid(1, text.size() - 2);
        QString result;
        result.reserve(text.size());
        for (int i = 0; i < text.size(); ++i) {
            if (text.at(i) == QLatin1Char('\\') && i + 1 < text.size()) {
                ++i;
                result.append(text.at(i));
            } else {
                result.append(text.at(i));
            }
        }
        return result;
    }
    return text;
}

bool parsePercentOrUnit(const QString& token, qreal& value) {
    const QString text = token.trimmed();
    bool parsed = false;
    if (text.endsWith(QLatin1Char('%'))) {
        const qreal v = text.left(text.size() - 1).toDouble(&parsed);
        if (parsed)
            value = v / 100.0;
        return parsed;
    }
    const qreal v = text.toDouble(&parsed);
    if (parsed)
        value = v;
    return parsed;
}

bool parseStops(const QStringList& tokens, int firstIndex, QGradientStops& stops) {
    stops.clear();
    struct RawStop {
        QColor color;
        qreal pos = -1.0;
    };
    QVector<RawStop> raw;
    for (int i = firstIndex; i < tokens.size(); ++i) {
        const QString entry = tokens.at(i).trimmed();
        if (entry.isEmpty())
            continue;

        // Split color expression from optional trailing stop position (handling rgba(...) with spaces).
        int splitAt = -1;
        int depth = 0;
        for (int j = entry.size() - 1; j >= 0; --j) {
            const QChar ch = entry.at(j);
            if (ch == QLatin1Char(')'))
                ++depth;
            else if (ch == QLatin1Char('('))
                depth = qMax(0, depth - 1);
            else if (ch.isSpace() && depth == 0) {
                splitAt = j;
                break;
            }
        }

        QColor color;
        qreal pos = -1.0;
        bool colorOk = false;
        if (splitAt > 0) {
            const QString maybePos = entry.mid(splitAt + 1).trimmed();
            qreal parsedPos = 0.0;
            if (parsePercentOrUnit(maybePos, parsedPos)) {
                color = parseCssColor(entry.left(splitAt), &colorOk);
                if (colorOk)
                    pos = qBound(0.0, parsedPos, 1.0);
            }
        }
        if (!colorOk)
            color = parseCssColor(entry, &colorOk);
        if (!colorOk)
            return false;
        raw.append({color, pos});
    }

    if (raw.isEmpty())
        return false;
    if (raw.size() == 1) {
        stops.append({0.0, raw.first().color});
        stops.append({1.0, raw.first().color});
        return true;
    }

    if (raw.first().pos < 0.0)
        raw.first().pos = 0.0;
    if (raw.last().pos < 0.0)
        raw.last().pos = 1.0;

    int lastSpecified = 0;
    for (int i = 1; i < raw.size(); ++i) {
        if (raw.at(i).pos >= 0.0) {
            const int gap = i - lastSpecified;
            if (gap > 1) {
                const qreal startPos = raw.at(lastSpecified).pos;
                const qreal endPos = raw.at(i).pos;
                for (int k = 1; k < gap; ++k)
                    raw[lastSpecified + k].pos = startPos + (endPos - startPos) * (qreal(k) / gap);
            }
            lastSpecified = i;
        }
    }

    stops.reserve(raw.size());
    for (const RawStop& item : raw)
        stops.append({qBound(0.0, item.pos, 1.0), item.color});
    return true;
}

bool parseMeshPoints(const QStringList& tokens, QVector<SurfaceFill::MeshPoint>& points) {
    points.clear();
    for (const QString& rawEntry : tokens) {
        const QString entry = rawEntry.trimmed();
        if (entry.isEmpty())
            continue;

        // Locate the last two top-level whitespace-separated tokens (x y) while preserving spaces inside rgba(...).
        int end = entry.size();
        int splitY = -1;
        int splitX = -1;
        int depth = 0;
        for (int j = entry.size() - 1; j >= 0; --j) {
            const QChar ch = entry.at(j);
            if (ch == QLatin1Char(')')) {
                ++depth;
            } else if (ch == QLatin1Char('(')) {
                depth = qMax(0, depth - 1);
            } else if (ch.isSpace() && depth == 0) {
                if (splitY < 0) {
                    if (j + 1 < end) {
                        splitY = j;
                        while (j > 0 && entry.at(j - 1).isSpace())
                            --j;
                        end = j;
                    }
                } else {
                    if (j + 1 < end) {
                        splitX = j;
                        break;
                    }
                }
            }
        }

        if (splitX <= 0 || splitY <= splitX)
            return false;

        const QString colorExpr = entry.left(splitX).trimmed();
        const QString xToken = entry.mid(splitX + 1, splitY - splitX - 1).trimmed();
        const QString yToken = entry.mid(splitY + 1).trimmed();

        qreal x = 0.0;
        qreal y = 0.0;
        bool colorOk = false;
        const QColor color = parseCssColor(colorExpr, &colorOk);
        if (!colorOk || !parsePercentOrUnit(xToken, x) || !parsePercentOrUnit(yToken, y))
            return false;

        points.append({QPointF(qBound(0.0, x, 1.0), qBound(0.0, y, 1.0)), color});
    }

    return points.size() >= 2;
}

bool parseAuroraRibbons(const QStringList& tokens, int firstIndex, QVector<SurfaceFill::AuroraRibbon>& ribbons) {
    ribbons.clear();
    for (int i = firstIndex; i < tokens.size(); ++i) {
        const QString entry = tokens.at(i).trimmed();
        if (entry.isEmpty())
            continue;

        // Split trailing 5 numeric tokens (cx cy rx ry angle) while preserving spaces inside rgba(...).
        QStringList tailTokens;
        int end = entry.size();
        int depth = 0;
        int colorEnd = -1;
        for (int j = entry.size() - 1; j >= 0 && tailTokens.size() < 5; --j) {
            const QChar ch = entry.at(j);
            if (ch == QLatin1Char(')')) {
                ++depth;
            } else if (ch == QLatin1Char('(')) {
                depth = qMax(0, depth - 1);
            } else if (ch.isSpace() && depth == 0) {
                if (j + 1 < end) {
                    tailTokens.prepend(entry.mid(j + 1, end - j - 1).trimmed());
                    if (tailTokens.size() == 5) {
                        colorEnd = j;
                        break;
                    }
                }
                while (j > 0 && entry.at(j - 1).isSpace())
                    --j;
                end = j;
            }
        }

        if (tailTokens.size() != 5 || colorEnd <= 0)
            return false;

        bool colorOk = false;
        const QColor color = parseCssColor(entry.left(colorEnd), &colorOk);
        qreal cx = 0.5;
        qreal cy = 0.5;
        qreal rx = 0.65;
        qreal ry = 0.24;
        if (!colorOk
            || !parsePercentOrUnit(tailTokens.at(0), cx)
            || !parsePercentOrUnit(tailTokens.at(1), cy)
            || !parsePercentOrUnit(tailTokens.at(2), rx)
            || !parsePercentOrUnit(tailTokens.at(3), ry)) {
            return false;
        }

        QString angleToken = tailTokens.at(4).toLower();
        if (angleToken.endsWith(QStringLiteral("deg")))
            angleToken.chop(3);
        bool angleOk = false;
        const qreal angle = angleToken.toDouble(&angleOk);
        if (!angleOk)
            return false;

        SurfaceFill::AuroraRibbon ribbon;
        ribbon.center = QPointF(qBound(0.0, cx, 1.0), qBound(0.0, cy, 1.0));
        ribbon.radiusX = qBound(0.05, rx, 2.5);
        ribbon.radiusY = qBound(0.05, ry, 2.5);
        ribbon.angle = angle;
        ribbon.color = color;
        ribbons.append(ribbon);
    }

    return !ribbons.isEmpty();
}

constexpr qreal kTranslucentThreshold = 0.92;

qreal boostedAlpha(qreal alpha, qreal intensity) {
    if (alpha <= 1e-4 || alpha >= kTranslucentThreshold || intensity <= 1e-4)
        return alpha;
    const qreal boost = qBound(0.06, intensity * 0.95, 0.38);
    return qBound(0.0, alpha + (1.0 - alpha) * boost + intensity * 0.25, 1.0);
}

QColor adjustStopColor(const QColor& color, int darkerFactor, qreal opacityMultiplier,
                       qreal fillOpacity, bool boostStopAlpha) {
    if (!color.isValid())
        return color;

    const int originalAlpha = color.alpha();
    if (originalAlpha == 0)
        return color;

    const qreal colorAlpha = color.alphaF();
    const qreal effectiveAlpha = colorAlpha * qBound(0.0, fillOpacity, 1.0);
    const bool interactiveState = darkerFactor > 100 && opacityMultiplier >= 1.0 - 1e-4;
    const qreal intensity = interactiveState ? qBound(0.0, (darkerFactor - 100) / 100.0, 1.0) : 0.0;

    QColor adjusted = color;
    if (darkerFactor != 100) {
        const qreal luma = 0.299 * color.red() + 0.587 * color.green() + 0.114 * color.blue();
        if (interactiveState && luma < 40.0) {
            // Very dark fills barely shift under darker(); lift luminance gently instead.
            const int lift = qBound(4, qRound(intensity * 75.0), 48);
            adjusted = QColor(qMin(255, color.red() + lift),
                              qMin(255, color.green() + lift),
                              qMin(255, color.blue() + lift),
                              originalAlpha);
        } else if (interactiveState && effectiveAlpha < kTranslucentThreshold) {
            // Scale darkening by opacity so frosted light tints thicken cleanly instead of turning muddy gray.
            const int scaledFactor = 100 + qRound((darkerFactor - 100) * effectiveAlpha);
            adjusted = scaledFactor == 100 ? color : color.darker(qMax(1, scaledFactor));
        } else {
            adjusted = color.darker(qMax(1, darkerFactor));
        }
    }

    int targetAlpha = qBound(0, qRound(originalAlpha * qBound(0.0, opacityMultiplier, 1.0)), 255);
    if (interactiveState && boostStopAlpha && colorAlpha < kTranslucentThreshold)
        targetAlpha = qBound(0, qRound(boostedAlpha(colorAlpha, intensity) * 255.0), 255);
    adjusted.setAlpha(targetAlpha);
    return adjusted;
}

QString spreadToString(QGradient::Spread spread) {
    switch (spread) {
    case QGradient::PadSpread:
        return QStringLiteral("pad");
    case QGradient::RepeatSpread:
        return QStringLiteral("repeat");
    case QGradient::ReflectSpread:
        return QStringLiteral("reflect");
    }
    return QStringLiteral("pad");
}

bool parseSpreadToken(const QString& raw, QGradient::Spread& spread) {
    const QString token = raw.trimmed().toLower();
    if (token == QStringLiteral("pad") || token == QStringLiteral("padspread")) {
        spread = QGradient::PadSpread;
        return true;
    }
    if (token == QStringLiteral("repeat") || token == QStringLiteral("repeatspread")) {
        spread = QGradient::RepeatSpread;
        return true;
    }
    if (token == QStringLiteral("reflect") || token == QStringLiteral("reflectspread")) {
        spread = QGradient::ReflectSpread;
        return true;
    }
    return false;
}

QString fillModeToString(SurfaceFill::ImageFillMode mode) {
    switch (mode) {
    case SurfaceFill::ImageFillMode::Cover:
        return QStringLiteral("cover");
    case SurfaceFill::ImageFillMode::Contain:
        return QStringLiteral("contain");
    case SurfaceFill::ImageFillMode::Stretch:
        return QStringLiteral("stretch");
    case SurfaceFill::ImageFillMode::NinePatch:
        return QStringLiteral("nine-patch");
    }
    return QStringLiteral("cover");
}

} // namespace

SurfaceFill SurfaceFill::none() {
    return {};
}

SurfaceFill SurfaceFill::solid(const QColor& color, qreal opacity) {
    if (!color.isValid())
        return {};
    SurfaceFill fill;
    fill.m_type = Type::Solid;
    fill.m_solidColor = color;
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::linearGradient(qreal angleDegrees, const QGradientStops& stops, qreal opacity, QGradient::Spread spread) {
    SurfaceFill fill;
    fill.m_type = Type::LinearGradient;
    fill.m_angle = normalizedAngle(angleDegrees);
    fill.m_stops = normalizedStops(stops);
    fill.m_spread = spread;
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::linearGradient(qreal angleDegrees, const QColor& startColor, const QColor& endColor,
                                        qreal opacity, QGradient::Spread spread) {
    return linearGradient(angleDegrees, {{0.0, startColor}, {1.0, endColor}}, opacity, spread);
}

SurfaceFill SurfaceFill::meshGradient(const QVector<MeshPoint>& points, qreal opacity) {
    SurfaceFill fill;
    fill.m_type = Type::MeshGradient;
    fill.m_meshPoints = normalizedMeshPoints(points);
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::radialGradient(const QGradientStops& stops, const QPointF& center, qreal radius,
                                        qreal opacity, QGradient::Spread spread) {
    SurfaceFill fill;
    fill.m_type = Type::RadialGradient;
    fill.m_center = QPointF(qBound(0.0, center.x(), 1.0), qBound(0.0, center.y(), 1.0));
    fill.m_radius = qBound(0.01, radius, 4.0);
    fill.m_stops = normalizedStops(stops);
    fill.m_spread = spread;
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::radialGradient(const QColor& innerColor, const QColor& outerColor,
                                        const QPointF& center, qreal radius, qreal opacity, QGradient::Spread spread) {
    return radialGradient({{0.0, innerColor}, {1.0, outerColor}}, center, radius, opacity, spread);
}

SurfaceFill SurfaceFill::conicalGradient(const QGradientStops& stops, const QPointF& center, qreal angleDegrees, qreal opacity) {
    SurfaceFill fill;
    fill.m_type = Type::ConicalGradient;
    fill.m_center = QPointF(qBound(0.0, center.x(), 1.0), qBound(0.0, center.y(), 1.0));
    fill.m_angle = normalizedAngle(angleDegrees);
    fill.m_stops = normalizedStops(stops);
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::conicalGradient(const QColor& startColor, const QColor& endColor,
                                         const QPointF& center, qreal angleDegrees, qreal opacity) {
    return conicalGradient({{0.0, startColor}, {1.0, endColor}}, center, angleDegrees, opacity);
}

SurfaceFill SurfaceFill::auroraGradient(const QColor& baseColor, const QVector<AuroraRibbon>& ribbons, qreal opacity) {
    SurfaceFill fill;
    fill.m_type = Type::AuroraGradient;
    fill.m_auroraBaseColor = baseColor.isValid() ? baseColor : QColor(QStringLiteral("#1b2238"));
    fill.m_auroraRibbons = normalizedAuroraRibbons(ribbons);
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::fromImage(const QPixmap& pixmap, ImageFillMode mode, const QMargins& ninePatchMargins, qreal opacity) {
    SurfaceFill fill;
    fill.m_type = Type::Image;
    fill.m_image = pixmap.toImage();
    fill.m_imageFillMode = mode;
    fill.m_ninePatchMargins = QMargins(qMax(0, ninePatchMargins.left()), qMax(0, ninePatchMargins.top()),
                                       qMax(0, ninePatchMargins.right()), qMax(0, ninePatchMargins.bottom()));
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill SurfaceFill::fromImage(const QString& source, ImageFillMode mode, const QMargins& ninePatchMargins, qreal opacity) {
    SurfaceFill fill;
    fill.m_type = Type::Image;
    fill.m_imageSource = source.trimmed();
    fill.m_imageFillMode = mode;
    fill.m_ninePatchMargins = QMargins(qMax(0, ninePatchMargins.left()), qMax(0, ninePatchMargins.top()),
                                       qMax(0, ninePatchMargins.right()), qMax(0, ninePatchMargins.bottom()));
    fill.m_opacity = qBound(0.0, opacity, 1.0);
    return fill;
}

SurfaceFill::Type SurfaceFill::type() const {
    return m_type;
}

bool SurfaceFill::isEmpty() const {
    return m_type == Type::None;
}

bool SurfaceFill::isGradient() const {
    return m_type == Type::LinearGradient || m_type == Type::MeshGradient
        || m_type == Type::RadialGradient || m_type == Type::ConicalGradient
        || m_type == Type::AuroraGradient;
}

bool SurfaceFill::isImage() const {
    return m_type == Type::Image;
}

bool SurfaceFill::isOpaque() const {
    if (m_opacity < 1.0 - 1e-4)
        return false;
    switch (m_type) {
    case Type::None:
        return false;
    case Type::Solid:
        return m_solidColor.isValid() && m_solidColor.alpha() == 255;
    case Type::MeshGradient:
        if (m_meshPoints.isEmpty())
            return false;
        for (const auto& point : m_meshPoints) {
            if (!point.color.isValid() || point.color.alpha() < 255)
                return false;
        }
        return true;
    case Type::LinearGradient:
    case Type::RadialGradient:
    case Type::ConicalGradient:
        if (m_stops.isEmpty())
            return false;
        for (const auto& stop : m_stops) {
            if (!stop.second.isValid() || stop.second.alpha() < 255)
                return false;
        }
        return true;
    case Type::AuroraGradient:
        return m_auroraBaseColor.isValid() && m_auroraBaseColor.alpha() == 255;
    case Type::Image: {
        if (m_imageFillMode == ImageFillMode::Contain)
            return false;
        if (!m_image.isNull())
            return !m_image.hasAlphaChannel();
        const QPixmap pixmap = resolvedPixmap();
        return !pixmap.isNull() && !pixmap.hasAlphaChannel();
    }
    }
    return false;
}

QColor SurfaceFill::solidColor() const {
    return m_solidColor;
}

void SurfaceFill::setSolidColor(const QColor& color) {
    m_type = color.isValid() ? Type::Solid : Type::None;
    m_solidColor = color;
}

const QVector<SurfaceFill::MeshPoint>& SurfaceFill::meshPoints() const {
    return m_meshPoints;
}

void SurfaceFill::setMeshPoints(const QVector<MeshPoint>& points) {
    m_meshPoints = normalizedMeshPoints(points);
}

QColor SurfaceFill::auroraBaseColor() const {
    return m_auroraBaseColor;
}

void SurfaceFill::setAuroraBaseColor(const QColor& color) {
    if (color.isValid())
        m_auroraBaseColor = color;
}

const QVector<SurfaceFill::AuroraRibbon>& SurfaceFill::auroraRibbons() const {
    return m_auroraRibbons;
}

void SurfaceFill::setAuroraRibbons(const QVector<AuroraRibbon>& ribbons) {
    m_auroraRibbons = normalizedAuroraRibbons(ribbons);
}

QPointF SurfaceFill::center() const {
    return m_center;
}

void SurfaceFill::setCenter(const QPointF& normalizedCenter) {
    m_center = QPointF(qBound(0.0, normalizedCenter.x(), 1.0), qBound(0.0, normalizedCenter.y(), 1.0));
}

qreal SurfaceFill::radius() const {
    return m_radius;
}

void SurfaceFill::setRadius(qreal normalizedRadius) {
    m_radius = qBound(0.01, normalizedRadius, 4.0);
}

qreal SurfaceFill::angle() const {
    return m_angle;
}

void SurfaceFill::setAngle(qreal degrees) {
    m_angle = normalizedAngle(degrees);
}

const QGradientStops& SurfaceFill::stops() const {
    return m_stops;
}

void SurfaceFill::setStops(const QGradientStops& stops) {
    m_stops = normalizedStops(stops);
}

QGradient::Spread SurfaceFill::spread() const {
    return m_spread;
}

void SurfaceFill::setSpread(QGradient::Spread spread) {
    m_spread = spread;
}

QPixmap SurfaceFill::image() const {
    return m_image.isNull() ? QPixmap() : QPixmap::fromImage(m_image);
}

void SurfaceFill::setImage(const QPixmap& pixmap) {
    m_type = Type::Image;
    m_image = pixmap.toImage();
}

QString SurfaceFill::imageSource() const {
    return m_imageSource;
}

void SurfaceFill::setImageSource(const QString& source) {
    m_type = Type::Image;
    if (m_imageSource != source.trimmed()) {
        m_imageSource = source.trimmed();
        m_image = QImage();
    }
}

QPixmap SurfaceFill::resolvedPixmap() const {
    if (!m_image.isNull())
        return QPixmap::fromImage(m_image);
    if (m_imageSource.isEmpty())
        return {};
    return QPixmap(m_imageSource);
}

SurfaceFill::ImageFillMode SurfaceFill::imageFillMode() const {
    return m_imageFillMode;
}

void SurfaceFill::setImageFillMode(ImageFillMode mode) {
    m_imageFillMode = mode;
}

QMargins SurfaceFill::ninePatchMargins() const {
    return m_ninePatchMargins;
}

void SurfaceFill::setNinePatchMargins(const QMargins& margins) {
    m_ninePatchMargins = QMargins(qMax(0, margins.left()), qMax(0, margins.top()),
                                  qMax(0, margins.right()), qMax(0, margins.bottom()));
}

QColor SurfaceFill::imageOverlay() const {
    return m_imageOverlay;
}

void SurfaceFill::setImageOverlay(const QColor& overlay) {
    m_imageOverlay = overlay;
}

qreal SurfaceFill::opacity() const {
    return m_opacity;
}

void SurfaceFill::setOpacity(qreal opacity) {
    m_opacity = qBound(0.0, opacity, 1.0);
}

qreal SurfaceFill::grainStrength() const {
    return m_grainStrength;
}

void SurfaceFill::setGrainStrength(qreal strength) {
    m_grainStrength = qIsFinite(strength) ? qBound(0.0, strength, 1.0) : 0.0;
}

qreal SurfaceFill::grainScale() const {
    return m_grainScale;
}

void SurfaceFill::setGrainScale(qreal scale) {
    m_grainScale = qIsFinite(scale) ? qBound(0.5, scale, 4.0) : 1.0;
}

SurfaceFill SurfaceFill::withGrain(qreal strength, qreal scale) const {
    SurfaceFill result = *this;
    result.setGrainStrength(strength);
    result.setGrainScale(scale);
    return result;
}

SurfaceFill SurfaceFill::adjusted(int darkerFactor, qreal opacityMultiplier) const {
    SurfaceFill result = *this;
    const qreal clampedOpacity = qBound(0.0, opacityMultiplier, 1.0);
    const bool interactiveState = darkerFactor > 100 && clampedOpacity >= 1.0 - 1e-4;
    const qreal intensity = interactiveState ? qBound(0.0, (darkerFactor - 100) / 100.0, 1.0) : 0.0;
    const bool boostFillOpacity = interactiveState && m_opacity > 1e-4 && m_opacity < kTranslucentThreshold;
    const bool boostStopAlpha = interactiveState && !boostFillOpacity;
    const qreal nextOpacity = boostFillOpacity
        ? boostedAlpha(m_opacity, intensity)
        : qBound(0.0, m_opacity * clampedOpacity, 1.0);

    switch (m_type) {
    case Type::None:
        return result;
    case Type::Solid:
        result.m_solidColor = adjustStopColor(m_solidColor, darkerFactor, 1.0, m_opacity, boostStopAlpha);
        result.m_opacity = nextOpacity;
        return result;
    case Type::MeshGradient:
        for (auto& point : result.m_meshPoints)
            point.color = adjustStopColor(point.color, darkerFactor, 1.0, m_opacity, boostStopAlpha);
        result.m_opacity = nextOpacity;
        return result;
    case Type::LinearGradient:
    case Type::RadialGradient:
    case Type::ConicalGradient:
        for (auto& stop : result.m_stops)
            stop.second = adjustStopColor(stop.second, darkerFactor, 1.0, m_opacity, boostStopAlpha);
        result.m_opacity = nextOpacity;
        return result;
    case Type::AuroraGradient:
        result.m_auroraBaseColor = adjustStopColor(m_auroraBaseColor, darkerFactor, 1.0, m_opacity, boostStopAlpha);
        for (auto& ribbon : result.m_auroraRibbons)
            ribbon.color = adjustStopColor(ribbon.color, darkerFactor, 1.0, m_opacity, boostStopAlpha);
        result.m_opacity = nextOpacity;
        return result;
    case Type::Image: {
        result.m_opacity = nextOpacity;
        if (darkerFactor > 100) {
            const int alpha = qBound(12, qRound((darkerFactor - 100) * 1.4), 96);
            result.m_imageOverlay = QColor(0, 0, 0, alpha);
        } else if (darkerFactor < 100) {
            const int alpha = qBound(12, qRound((100 - darkerFactor) * 1.4), 96);
            result.m_imageOverlay = QColor(255, 255, 255, alpha);
        }
        return result;
    }
    }
    return result;
}

SurfaceFill SurfaceFill::withImageOverlay(const QColor& overlay, qreal opacityMultiplier) const {
    SurfaceFill result = *this;
    if (m_type == Type::Image)
        result.m_imageOverlay = overlay;
    result.m_opacity = qBound(0.0, m_opacity * qBound(0.0, opacityMultiplier, 1.0), 1.0);
    return result;
}

SurfaceFill SurfaceFill::withResolvedImageFile(const QString& resolvedPath) const {
    if (m_type != Type::Image || resolvedPath.isEmpty())
        return *this;
    SurfaceFill result = *this;
    QImage loaded(resolvedPath);
    if (!loaded.isNull())
        result.m_image = loaded;
    return result;
}

QString SurfaceFill::toCssString() const {
    QString base;
    switch (m_type) {
    case Type::None:
        return {};
    case Type::Solid:
        base = formatCssColor(m_solidColor);
        break;
    case Type::LinearGradient: {
        QStringList parts;
        parts.append(formatNumber(m_angle) + QStringLiteral("deg"));
        if (m_spread != QGradient::PadSpread)
            parts.append(spreadToString(m_spread));
        for (const auto& stop : m_stops)
            parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
        base = QStringLiteral("linear-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
        break;
    }
    case Type::MeshGradient: {
        QStringList parts;
        parts.reserve(m_meshPoints.size());
        for (const auto& point : m_meshPoints) {
            parts.append(QStringLiteral("%1 %2% %3%")
                             .arg(formatCssColor(point.color),
                                  formatNumber(point.position.x() * 100.0),
                                  formatNumber(point.position.y() * 100.0)));
        }
        base = QStringLiteral("mesh-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
        break;
    }
    case Type::RadialGradient: {
        QStringList parts;
        const bool defaultGeom = qFuzzyCompare(m_center.x() + 1.0, 1.5)
            && qFuzzyCompare(m_center.y() + 1.0, 1.5)
            && qFuzzyCompare(m_radius + 1.0, 1.5);
        if (!defaultGeom) {
            parts.append(QStringLiteral("at %1% %2% %3%")
                             .arg(formatNumber(m_center.x() * 100.0),
                                  formatNumber(m_center.y() * 100.0),
                                  formatNumber(m_radius * 100.0)));
        }
        if (m_spread != QGradient::PadSpread)
            parts.append(spreadToString(m_spread));
        for (const auto& stop : m_stops)
            parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
        base = QStringLiteral("radial-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
        break;
    }
    case Type::ConicalGradient: {
        QStringList parts;
        const bool defaultAngle = qFuzzyCompare(m_angle + 1.0, 1.0);
        const bool defaultCenter = qFuzzyCompare(m_center.x() + 1.0, 1.5)
            && qFuzzyCompare(m_center.y() + 1.0, 1.5);
        if (!defaultAngle || !defaultCenter) {
            QStringList header;
            if (!defaultAngle)
                header.append(QStringLiteral("from %1deg").arg(formatNumber(m_angle)));
            if (!defaultCenter) {
                header.append(QStringLiteral("at %1% %2%")
                                  .arg(formatNumber(m_center.x() * 100.0),
                                       formatNumber(m_center.y() * 100.0)));
            }
            parts.append(header.join(QLatin1Char(' ')));
        }
        for (const auto& stop : m_stops)
            parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
        base = QStringLiteral("conical-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
        break;
    }
    case Type::AuroraGradient: {
        QStringList parts;
        parts.reserve(m_auroraRibbons.size() + 1);
        parts.append(formatCssColor(m_auroraBaseColor));
        for (const auto& ribbon : m_auroraRibbons) {
            parts.append(QStringLiteral("%1 %2% %3% %4% %5% %6deg")
                             .arg(formatCssColor(ribbon.color),
                                  formatNumber(ribbon.center.x() * 100.0),
                                  formatNumber(ribbon.center.y() * 100.0),
                                  formatNumber(ribbon.radiusX * 100.0),
                                  formatNumber(ribbon.radiusY * 100.0),
                                  formatNumber(ribbon.angle)));
        }
        base = QStringLiteral("aurora-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
        break;
    }
    case Type::Image: {
        QString mode = fillModeToString(m_imageFillMode);
        if (m_imageFillMode == ImageFillMode::NinePatch) {
            mode = QStringLiteral("nine-patch %1 %2 %3 %4")
                       .arg(m_ninePatchMargins.left())
                       .arg(m_ninePatchMargins.top())
                       .arg(m_ninePatchMargins.right())
                       .arg(m_ninePatchMargins.bottom());
        }
        base = QStringLiteral("image(\"%1\", %2)").arg(escapeQuoted(m_imageSource), mode);
        break;
    }
    }

    if (m_grainStrength > 1e-4) {
        if (!qFuzzyCompare(m_grainScale + 1.0, 2.0))
            base += QStringLiteral(" grain(%1% %2x)").arg(formatNumber(m_grainStrength * 100.0), formatNumber(m_grainScale));
        else
            base += QStringLiteral(" grain(%1%)").arg(formatNumber(m_grainStrength * 100.0));
    }
    if (m_opacity < 1.0 - 1e-4)
        base += QStringLiteral(" opacity(%1)").arg(formatNumber(m_opacity));
    return base;
}

SurfaceFill SurfaceFill::fromCssString(const QString& raw, bool* ok) {
    if (ok)
        *ok = false;
    QString text = raw.trimmed();
    if (text.isEmpty() || text.compare(QStringLiteral("none"), Qt::CaseInsensitive) == 0) {
        if (ok)
            *ok = true;
        return none();
    }

    qreal opacity = 1.0;
    qreal grainStrength = 0.0;
    qreal grainScale = 1.0;
    static const QRegularExpression opacitySuffix(
        QStringLiteral(R"(\s+opacity\(\s*([0-9]*\.?[0-9]+%?)\s*\)$)"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression grainSuffix(
        QStringLiteral(R"(\s+grain\(\s*([0-9]*\.?[0-9]+%?)(?:\s+([0-9]*\.?[0-9]+)x?)?\s*\)$)"),
        QRegularExpression::CaseInsensitiveOption);

    bool matchedModifier = true;
    while (matchedModifier) {
        matchedModifier = false;
        const QRegularExpressionMatch opacityMatch = opacitySuffix.match(text);
        if (opacityMatch.hasMatch()) {
            qreal parsed = 1.0;
            if (!parsePercentOrUnit(opacityMatch.captured(1), parsed))
                return {};
            opacity = qBound(0.0, parsed, 1.0);
            text = text.left(opacityMatch.capturedStart()).trimmed();
            matchedModifier = true;
            continue;
        }
        const QRegularExpressionMatch grainMatch = grainSuffix.match(text);
        if (grainMatch.hasMatch()) {
            qreal parsedStrength = 0.0;
            if (!parsePercentOrUnit(grainMatch.captured(1), parsedStrength))
                return {};
            grainStrength = qBound(0.0, parsedStrength, 1.0);
            const QString scaleToken = grainMatch.captured(2);
            if (!scaleToken.isEmpty()) {
                bool scaleOk = false;
                const qreal parsedScale = scaleToken.toDouble(&scaleOk);
                if (!scaleOk)
                    return {};
                grainScale = qBound(0.5, parsedScale, 4.0);
            }
            text = text.left(grainMatch.capturedStart()).trimmed();
            matchedModifier = true;
        }
    }

    const auto applyModifiers = [&](SurfaceFill fill) -> SurfaceFill {
        if (grainStrength > 1e-4) {
            fill.setGrainStrength(grainStrength);
            fill.setGrainScale(grainScale);
        }
        return fill;
    };

    const QString lower = text.toLower();
    if (lower.startsWith(QStringLiteral("linear-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        const QString inner = text.mid(16, text.size() - 17);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        if (args.size() < 2)
            return {};
        qreal angle = 180.0;
        QGradient::Spread spread = QGradient::PadSpread;
        int stopStart = 0;
        const QString first = args.first().trimmed().toLower();
        if (first.endsWith(QStringLiteral("deg"))) {
            bool angleOk = false;
            const qreal parsed = first.left(first.size() - 3).trimmed().toDouble(&angleOk);
            if (!angleOk)
                return {};
            angle = parsed;
            stopStart = 1;
        } else if (first == QStringLiteral("to top")) {
            angle = 0.0;
            stopStart = 1;
        } else if (first == QStringLiteral("to right")) {
            angle = 90.0;
            stopStart = 1;
        } else if (first == QStringLiteral("to bottom")) {
            angle = 180.0;
            stopStart = 1;
        } else if (first == QStringLiteral("to left")) {
            angle = 270.0;
            stopStart = 1;
        }
        if (stopStart < args.size() && parseSpreadToken(args.at(stopStart), spread))
            ++stopStart;
        QGradientStops stops;
        if (!parseStops(args, stopStart, stops))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(linearGradient(angle, stops, opacity, spread));
    }

    if (lower.startsWith(QStringLiteral("mesh-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        const QString inner = text.mid(14, text.size() - 15);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        QVector<MeshPoint> points;
        if (!parseMeshPoints(args, points))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(meshGradient(points, opacity));
    }

    if (lower.startsWith(QStringLiteral("aurora-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        const QString inner = text.mid(16, text.size() - 17);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        if (args.size() < 2)
            return {};
        bool baseOk = false;
        const QColor baseColor = parseCssColor(args.first(), &baseOk);
        if (!baseOk)
            return {};
        QVector<AuroraRibbon> ribbons;
        if (!parseAuroraRibbons(args, 1, ribbons))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(auroraGradient(baseColor, ribbons, opacity));
    }

    if (lower.startsWith(QStringLiteral("radial-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        const QString inner = text.mid(16, text.size() - 17);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        if (args.size() < 2)
            return {};
        QPointF center(0.5, 0.5);
        qreal radius = 0.5;
        QGradient::Spread spread = QGradient::PadSpread;
        int stopStart = 0;
        const QString first = args.first().trimmed();
        if (first.startsWith(QStringLiteral("at "), Qt::CaseInsensitive)) {
            const QStringList nums = first.mid(3).trimmed().split(QRegularExpression(QStringLiteral("\\s+")),
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
                                                                  Qt::SkipEmptyParts);
#else
                                                                  QString::SkipEmptyParts);
#endif
            if (nums.size() < 2 || nums.size() > 3)
                return {};
            qreal cx = 0.5;
            qreal cy = 0.5;
            qreal r = 0.5;
            if (!parsePercentOrUnit(nums.at(0), cx) || !parsePercentOrUnit(nums.at(1), cy))
                return {};
            if (nums.size() == 3 && !parsePercentOrUnit(nums.at(2), r))
                return {};
            center = QPointF(cx, cy);
            radius = r;
            stopStart = 1;
        }
        if (stopStart < args.size() && parseSpreadToken(args.at(stopStart), spread))
            ++stopStart;
        QGradientStops stops;
        if (!parseStops(args, stopStart, stops))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(radialGradient(stops, center, radius, opacity, spread));
    }

    if ((lower.startsWith(QStringLiteral("conical-gradient(")) || lower.startsWith(QStringLiteral("conic-gradient(")))
        && text.endsWith(QLatin1Char(')'))) {
        const int openIdx = text.indexOf(QLatin1Char('('));
        const QString inner = text.mid(openIdx + 1, text.size() - openIdx - 2);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        if (args.size() < 2)
            return {};
        QPointF center(0.5, 0.5);
        qreal angle = 0.0;
        int stopStart = 0;
        const QString first = args.first().trimmed();
        if (first.startsWith(QStringLiteral("from "), Qt::CaseInsensitive)
            || first.startsWith(QStringLiteral("at "), Qt::CaseInsensitive)) {
            const QStringList tokens = first.split(QRegularExpression(QStringLiteral("\\s+")),
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
                                                   Qt::SkipEmptyParts);
#else
                                                   QString::SkipEmptyParts);
#endif
            int idx = 0;
            if (idx < tokens.size() && tokens.at(idx).compare(QStringLiteral("from"), Qt::CaseInsensitive) == 0) {
                ++idx;
                if (idx >= tokens.size())
                    return {};
                QString degToken = tokens.at(idx).toLower();
                if (degToken.endsWith(QStringLiteral("deg")))
                    degToken.chop(3);
                bool angleOk = false;
                angle = degToken.toDouble(&angleOk);
                if (!angleOk)
                    return {};
                ++idx;
            }
            if (idx < tokens.size() && tokens.at(idx).compare(QStringLiteral("at"), Qt::CaseInsensitive) == 0) {
                ++idx;
                if (idx + 1 >= tokens.size())
                    return {};
                qreal cx = 0.5;
                qreal cy = 0.5;
                if (!parsePercentOrUnit(tokens.at(idx), cx) || !parsePercentOrUnit(tokens.at(idx + 1), cy))
                    return {};
                center = QPointF(cx, cy);
                idx += 2;
            }
            if (idx != tokens.size())
                return {};
            stopStart = 1;
        }
        QGradientStops stops;
        if (!parseStops(args, stopStart, stops))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(conicalGradient(stops, center, angle, opacity));
    }

    const auto parseImageMode = [](const QString& modeText, ImageFillMode& mode, QMargins& margins) -> bool {
        const QString trimmed = modeText.trimmed().toLower();
        if (trimmed.isEmpty() || trimmed == QStringLiteral("cover")) {
            mode = ImageFillMode::Cover;
            return true;
        }
        if (trimmed == QStringLiteral("contain")) {
            mode = ImageFillMode::Contain;
            return true;
        }
        if (trimmed == QStringLiteral("stretch")) {
            mode = ImageFillMode::Stretch;
            return true;
        }
        if (trimmed.startsWith(QStringLiteral("nine-patch")) || trimmed.startsWith(QStringLiteral("ninepatch"))) {
            mode = ImageFillMode::NinePatch;
            const QStringList parts = trimmed.split(QRegularExpression(QStringLiteral("\\s+")),
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
                                                    Qt::SkipEmptyParts);
#else
                                                    QString::SkipEmptyParts);
#endif
            if (parts.size() == 2) {
                bool valid = false;
                const int m = parts.at(1).toInt(&valid);
                if (!valid)
                    return false;
                margins = QMargins(m, m, m, m);
                return true;
            }
            if (parts.size() == 5) {
                bool okL = false, okT = false, okR = false, okB = false;
                const int l = parts.at(1).toInt(&okL);
                const int t = parts.at(2).toInt(&okT);
                const int r = parts.at(3).toInt(&okR);
                const int b = parts.at(4).toInt(&okB);
                if (!okL || !okT || !okR || !okB)
                    return false;
                margins = QMargins(l, t, r, b);
                return true;
            }
            return parts.size() == 1;
        }
        return false;
    };

    if (lower.startsWith(QStringLiteral("image(")) && text.endsWith(QLatin1Char(')'))) {
        const QString inner = text.mid(6, text.size() - 7);
        const QStringList args = splitTopLevel(inner, QLatin1Char(','));
        if (args.isEmpty())
            return {};
        const QString source = unquote(args.first());
        ImageFillMode mode = ImageFillMode::Cover;
        QMargins margins;
        if (args.size() >= 2 && !parseImageMode(args.at(1), mode, margins))
            return {};
        if (ok)
            *ok = true;
        return applyModifiers(fromImage(source, mode, margins, opacity));
    }

    if (lower.startsWith(QStringLiteral("url("))) {
        const int closeIdx = text.indexOf(QLatin1Char(')'));
        if (closeIdx > 4) {
            const QString source = unquote(text.mid(4, closeIdx - 4));
            const QString rest = text.mid(closeIdx + 1).trimmed();
            ImageFillMode mode = ImageFillMode::Cover;
            QMargins margins;
            if (!parseImageMode(rest, mode, margins))
                return {};
            if (ok)
                *ok = true;
            return applyModifiers(fromImage(source, mode, margins, opacity));
        }
    }

    bool colorOk = false;
    const QColor color = parseCssColor(text, &colorOk);
    if (colorOk) {
        if (ok)
            *ok = true;
        return applyModifiers(solid(color, opacity));
    }

    return {};
}

bool SurfaceFill::operator==(const SurfaceFill& other) const {
    if (m_type != other.m_type
        || !qFuzzyCompare(m_opacity + 1.0, other.m_opacity + 1.0)
        || !qFuzzyCompare(m_grainStrength + 1.0, other.m_grainStrength + 1.0)
        || !qFuzzyCompare(m_grainScale + 1.0, other.m_grainScale + 1.0)) {
        return false;
    }
    switch (m_type) {
    case Type::None:
        return true;
    case Type::Solid:
        return m_solidColor == other.m_solidColor;
    case Type::LinearGradient:
        return qFuzzyCompare(m_angle + 1.0, other.m_angle + 1.0)
            && m_spread == other.m_spread
            && m_stops == other.m_stops;
    case Type::MeshGradient:
        return m_meshPoints == other.m_meshPoints;
    case Type::RadialGradient:
        return qFuzzyCompare(m_center.x() + 1.0, other.m_center.x() + 1.0)
            && qFuzzyCompare(m_center.y() + 1.0, other.m_center.y() + 1.0)
            && qFuzzyCompare(m_radius + 1.0, other.m_radius + 1.0)
            && m_spread == other.m_spread
            && m_stops == other.m_stops;
    case Type::ConicalGradient:
        return qFuzzyCompare(m_center.x() + 1.0, other.m_center.x() + 1.0)
            && qFuzzyCompare(m_center.y() + 1.0, other.m_center.y() + 1.0)
            && qFuzzyCompare(m_angle + 1.0, other.m_angle + 1.0)
            && m_stops == other.m_stops;
    case Type::AuroraGradient:
        return m_auroraBaseColor == other.m_auroraBaseColor
            && m_auroraRibbons == other.m_auroraRibbons;
    case Type::Image:
        return m_imageSource == other.m_imageSource
            && m_image.cacheKey() == other.m_image.cacheKey()
            && m_imageFillMode == other.m_imageFillMode
            && m_ninePatchMargins == other.m_ninePatchMargins
            && m_imageOverlay == other.m_imageOverlay;
    }
    return false;
}

bool SurfaceFill::operator!=(const SurfaceFill& other) const {
    return !(*this == other);
}

QGradientStops SurfaceFill::normalizedStops(const QGradientStops& stops) {
    if (stops.isEmpty())
        return {{0.0, Qt::transparent}, {1.0, Qt::transparent}};
    QGradientStops result = stops;
    for (auto& stop : result)
        stop.first = qBound(0.0, stop.first, 1.0);
    std::stable_sort(result.begin(), result.end(), [](const QGradientStop& left, const QGradientStop& right) {
        return left.first < right.first;
    });
    if (result.size() == 1)
        result.append({1.0, result.first().second});
    return result;
}

QVector<SurfaceFill::MeshPoint> SurfaceFill::normalizedMeshPoints(const QVector<MeshPoint>& points) {
    if (points.isEmpty())
        return {{QPointF(0.0, 0.0), Qt::transparent}, {QPointF(1.0, 1.0), Qt::transparent}};
    QVector<MeshPoint> result;
    result.reserve(points.size());
    for (const auto& point : points) {
        const qreal x = qIsFinite(point.position.x()) ? qBound(0.0, point.position.x(), 1.0) : 0.5;
        const qreal y = qIsFinite(point.position.y()) ? qBound(0.0, point.position.y(), 1.0) : 0.5;
        result.append({QPointF(x, y), point.color});
    }
    return result;
}

QVector<SurfaceFill::AuroraRibbon> SurfaceFill::normalizedAuroraRibbons(const QVector<AuroraRibbon>& ribbons) {
    if (ribbons.isEmpty()) {
        AuroraRibbon fallback;
        fallback.center = QPointF(0.5, 0.52);
        fallback.radiusX = 0.68;
        fallback.radiusY = 0.24;
        fallback.angle = -22.0;
        fallback.color = QColor(186, 230, 253, 200);
        return {fallback};
    }
    QVector<AuroraRibbon> result;
    result.reserve(ribbons.size());
    for (const auto& ribbon : ribbons) {
        AuroraRibbon clean;
        clean.center = QPointF(qIsFinite(ribbon.center.x()) ? qBound(0.0, ribbon.center.x(), 1.0) : 0.5,
                               qIsFinite(ribbon.center.y()) ? qBound(0.0, ribbon.center.y(), 1.0) : 0.5);
        clean.radiusX = qIsFinite(ribbon.radiusX) ? qBound(0.05, ribbon.radiusX, 2.5) : 0.65;
        clean.radiusY = qIsFinite(ribbon.radiusY) ? qBound(0.05, ribbon.radiusY, 2.5) : 0.24;
        clean.angle = qIsFinite(ribbon.angle) ? std::fmod(ribbon.angle, 360.0) : 0.0;
        if (clean.angle > 180.0)
            clean.angle -= 360.0;
        else if (clean.angle <= -180.0)
            clean.angle += 360.0;
        clean.color = ribbon.color;
        result.append(clean);
    }
    return result;
}

qreal SurfaceFill::normalizedAngle(qreal degrees) {
    if (!qIsFinite(degrees))
        return 0.0;
    qreal value = std::fmod(degrees, 360.0);
    if (value < 0.0)
        value += 360.0;
    if (qFuzzyCompare(value + 1.0, 361.0))
        value = 0.0;
    return value;
}

} // namespace animatedwidgets

#include "animatedwidgets/style/internal/surfacefillcodec.h"

#include <QRegularExpression>
#include <QStringList>

namespace animatedwidgets {
namespace {

struct ParsedModifiers {
    qreal opacity = 1.0;
    qreal grainStrength = 0.0;
    qreal grainScale = 1.0;
};

QStringList splitWhitespace(const QString& text) {
    static const QRegularExpression whitespacePattern(QStringLiteral("\\s+"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    return text.split(whitespacePattern, Qt::SkipEmptyParts);
#else
    return text.split(whitespacePattern, QString::SkipEmptyParts);
#endif
}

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
                a = qBound(0, alphaToken.toInt(), 255);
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
            if (ch == QLatin1Char('\\') && i + 1 < text.size())
                ++i;
            else if (ch == quote)
                quote = QChar();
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

        // Split color expression from optional trailing stop position (preserving spaces inside rgba(...)).
        int splitAt = -1;
        int depth = 0;
        for (int j = entry.size() - 1; j >= 0; --j) {
            const QChar ch = entry.at(j);
            if (ch == QLatin1Char(')')) {
                ++depth;
            } else if (ch == QLatin1Char('(')) {
                depth = qMax(0, depth - 1);
            } else if (ch.isSpace() && depth == 0) {
                splitAt = j;
                break;
            }
        }

        QColor color;
        qreal pos = -1.0;
        bool colorOk = false;
        if (splitAt > 0) {
            qreal parsedPos = 0.0;
            if (parsePercentOrUnit(entry.mid(splitAt + 1).trimmed(), parsedPos)) {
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

bool splitTrailingTokens(const QString& entry, int tokenCount, QString& prefix, QStringList& tailTokens) {
    tailTokens.clear();
    int end = entry.size();
    int depth = 0;
    int prefixEnd = -1;

    for (int j = entry.size() - 1; j >= 0 && tailTokens.size() < tokenCount; --j) {
        const QChar ch = entry.at(j);
        if (ch == QLatin1Char(')')) {
            ++depth;
        } else if (ch == QLatin1Char('(')) {
            depth = qMax(0, depth - 1);
        } else if (ch.isSpace() && depth == 0) {
            if (j + 1 < end) {
                tailTokens.prepend(entry.mid(j + 1, end - j - 1).trimmed());
                if (tailTokens.size() == tokenCount) {
                    prefixEnd = j;
                    break;
                }
            }
            while (j > 0 && entry.at(j - 1).isSpace())
                --j;
            end = j;
        }
    }

    if (tailTokens.size() != tokenCount || prefixEnd <= 0)
        return false;
    prefix = entry.left(prefixEnd).trimmed();
    return !prefix.isEmpty();
}

bool parseMeshPoints(const QStringList& tokens, QVector<SurfaceFill::MeshPoint>& points) {
    points.clear();
    for (const QString& rawEntry : tokens) {
        const QString entry = rawEntry.trimmed();
        if (entry.isEmpty())
            continue;

        QString colorExpr;
        QStringList coords;
        if (!splitTrailingTokens(entry, 2, colorExpr, coords))
            return false;

        qreal x = 0.0;
        qreal y = 0.0;
        bool colorOk = false;
        const QColor color = parseCssColor(colorExpr, &colorOk);
        if (!colorOk || !parsePercentOrUnit(coords.at(0), x) || !parsePercentOrUnit(coords.at(1), y))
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

        QString colorExpr;
        QStringList tailTokens;
        if (!splitTrailingTokens(entry, 5, colorExpr, tailTokens))
            return false;

        bool colorOk = false;
        const QColor color = parseCssColor(colorExpr, &colorOk);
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

bool stripModifiers(QString& text, ParsedModifiers& modifiers) {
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
                return false;
            modifiers.opacity = qBound(0.0, parsed, 1.0);
            text = text.left(opacityMatch.capturedStart()).trimmed();
            matchedModifier = true;
            continue;
        }

        const QRegularExpressionMatch grainMatch = grainSuffix.match(text);
        if (grainMatch.hasMatch()) {
            qreal parsedStrength = 0.0;
            if (!parsePercentOrUnit(grainMatch.captured(1), parsedStrength))
                return false;
            modifiers.grainStrength = qBound(0.0, parsedStrength, 1.0);
            const QString scaleToken = grainMatch.captured(2);
            if (!scaleToken.isEmpty()) {
                bool scaleOk = false;
                const qreal parsedScale = scaleToken.toDouble(&scaleOk);
                if (!scaleOk)
                    return false;
                modifiers.grainScale = qBound(0.5, parsedScale, 4.0);
            }
            text = text.left(grainMatch.capturedStart()).trimmed();
            matchedModifier = true;
        }
    }

    return true;
}

bool parseImageMode(const QString& modeText, SurfaceFill::ImageFillMode& mode, QMargins& margins) {
    const QString trimmed = modeText.trimmed().toLower();
    if (trimmed.isEmpty() || trimmed == QStringLiteral("cover")) {
        mode = SurfaceFill::ImageFillMode::Cover;
        return true;
    }
    if (trimmed == QStringLiteral("contain")) {
        mode = SurfaceFill::ImageFillMode::Contain;
        return true;
    }
    if (trimmed == QStringLiteral("stretch")) {
        mode = SurfaceFill::ImageFillMode::Stretch;
        return true;
    }
    if (!trimmed.startsWith(QStringLiteral("nine-patch")) && !trimmed.startsWith(QStringLiteral("ninepatch")))
        return false;

    mode = SurfaceFill::ImageFillMode::NinePatch;
    const QStringList parts = splitWhitespace(trimmed);
    if (parts.size() == 2) {
        bool valid = false;
        const int margin = parts.at(1).toInt(&valid);
        if (!valid)
            return false;
        margins = QMargins(margin, margin, margin, margin);
        return true;
    }
    if (parts.size() == 5) {
        bool okL = false;
        bool okT = false;
        bool okR = false;
        bool okB = false;
        const int left = parts.at(1).toInt(&okL);
        const int top = parts.at(2).toInt(&okT);
        const int right = parts.at(3).toInt(&okR);
        const int bottom = parts.at(4).toInt(&okB);
        if (!okL || !okT || !okR || !okB)
            return false;
        margins = QMargins(left, top, right, bottom);
        return true;
    }
    return parts.size() == 1;
}

bool decodeLinearGradient(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    if (args.size() < 2)
        return false;

    qreal angle = 180.0;
    QGradient::Spread spread = QGradient::PadSpread;
    int stopStart = 0;

    const QString first = args.first().trimmed().toLower();
    if (first.endsWith(QStringLiteral("deg"))) {
        bool angleOk = false;
        const qreal parsed = first.left(first.size() - 3).trimmed().toDouble(&angleOk);
        if (!angleOk)
            return false;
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
        return false;

    out = SurfaceFill::linearGradient(angle, stops, opacity, spread);
    return true;
}

bool decodeMeshGradient(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    QVector<SurfaceFill::MeshPoint> points;
    if (!parseMeshPoints(args, points))
        return false;

    out = SurfaceFill::meshGradient(points, opacity);
    return true;
}

bool decodeAuroraGradient(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    if (args.size() < 2)
        return false;

    bool baseOk = false;
    const QColor baseColor = parseCssColor(args.first(), &baseOk);
    if (!baseOk)
        return false;

    QVector<SurfaceFill::AuroraRibbon> ribbons;
    if (!parseAuroraRibbons(args, 1, ribbons))
        return false;

    out = SurfaceFill::auroraGradient(baseColor, ribbons, opacity);
    return true;
}

bool decodeRadialGradient(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    if (args.size() < 2)
        return false;

    QPointF center(0.5, 0.5);
    qreal radius = 0.5;
    QGradient::Spread spread = QGradient::PadSpread;
    int stopStart = 0;

    const QString first = args.first().trimmed();
    if (first.startsWith(QStringLiteral("at "), Qt::CaseInsensitive)) {
        const QStringList nums = splitWhitespace(first.mid(3).trimmed());
        if (nums.size() < 2 || nums.size() > 3)
            return false;

        qreal cx = 0.5;
        qreal cy = 0.5;
        qreal r = 0.5;
        if (!parsePercentOrUnit(nums.at(0), cx) || !parsePercentOrUnit(nums.at(1), cy))
            return false;
        if (nums.size() == 3 && !parsePercentOrUnit(nums.at(2), r))
            return false;

        center = QPointF(cx, cy);
        radius = r;
        stopStart = 1;
    }

    if (stopStart < args.size() && parseSpreadToken(args.at(stopStart), spread))
        ++stopStart;

    QGradientStops stops;
    if (!parseStops(args, stopStart, stops))
        return false;

    out = SurfaceFill::radialGradient(stops, center, radius, opacity, spread);
    return true;
}

bool decodeConicalGradient(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    if (args.size() < 2)
        return false;

    QPointF center(0.5, 0.5);
    qreal angle = 0.0;
    int stopStart = 0;

    const QString first = args.first().trimmed();
    if (first.startsWith(QStringLiteral("from "), Qt::CaseInsensitive)
        || first.startsWith(QStringLiteral("at "), Qt::CaseInsensitive)) {
        const QStringList tokens = splitWhitespace(first);
        int idx = 0;
        if (idx < tokens.size() && tokens.at(idx).compare(QStringLiteral("from"), Qt::CaseInsensitive) == 0) {
            ++idx;
            if (idx >= tokens.size())
                return false;
            QString degToken = tokens.at(idx).toLower();
            if (degToken.endsWith(QStringLiteral("deg")))
                degToken.chop(3);
            bool angleOk = false;
            angle = degToken.toDouble(&angleOk);
            if (!angleOk)
                return false;
            ++idx;
        }
        if (idx < tokens.size() && tokens.at(idx).compare(QStringLiteral("at"), Qt::CaseInsensitive) == 0) {
            ++idx;
            if (idx + 1 >= tokens.size())
                return false;
            qreal cx = 0.5;
            qreal cy = 0.5;
            if (!parsePercentOrUnit(tokens.at(idx), cx) || !parsePercentOrUnit(tokens.at(idx + 1), cy))
                return false;
            center = QPointF(cx, cy);
            idx += 2;
        }
        if (idx != tokens.size())
            return false;
        stopStart = 1;
    }

    QGradientStops stops;
    if (!parseStops(args, stopStart, stops))
        return false;

    out = SurfaceFill::conicalGradient(stops, center, angle, opacity);
    return true;
}

bool decodeImageFunction(const QString& inner, qreal opacity, SurfaceFill& out) {
    const QStringList args = splitTopLevel(inner, QLatin1Char(','));
    if (args.isEmpty())
        return false;

    const QString source = unquote(args.first());
    SurfaceFill::ImageFillMode mode = SurfaceFill::ImageFillMode::Cover;
    QMargins margins;
    if (args.size() >= 2 && !parseImageMode(args.at(1), mode, margins))
        return false;

    out = SurfaceFill::fromImage(source, mode, margins, opacity);
    return true;
}

bool decodeUrlFunction(const QString& text, qreal opacity, SurfaceFill& out) {
    const int closeIdx = text.indexOf(QLatin1Char(')'));
    if (closeIdx <= 4)
        return false;

    const QString source = unquote(text.mid(4, closeIdx - 4));
    const QString rest = text.mid(closeIdx + 1).trimmed();
    SurfaceFill::ImageFillMode mode = SurfaceFill::ImageFillMode::Cover;
    QMargins margins;
    if (!parseImageMode(rest, mode, margins))
        return false;

    out = SurfaceFill::fromImage(source, mode, margins, opacity);
    return true;
}

QString encodeLinearGradient(const SurfaceFill& fill) {
    QStringList parts;
    parts.append(formatNumber(fill.angle()) + QStringLiteral("deg"));
    if (fill.spread() != QGradient::PadSpread)
        parts.append(spreadToString(fill.spread()));
    for (const auto& stop : fill.stops())
        parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
    return QStringLiteral("linear-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
}

QString encodeMeshGradient(const SurfaceFill& fill) {
    QStringList parts;
    parts.reserve(fill.meshPoints().size());
    for (const auto& point : fill.meshPoints()) {
        parts.append(QStringLiteral("%1 %2% %3%")
                         .arg(formatCssColor(point.color),
                              formatNumber(point.position.x() * 100.0),
                              formatNumber(point.position.y() * 100.0)));
    }
    return QStringLiteral("mesh-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
}

QString encodeRadialGradient(const SurfaceFill& fill) {
    QStringList parts;
    const QPointF center = fill.center();
    const bool defaultGeom = qFuzzyCompare(center.x() + 1.0, 1.5)
        && qFuzzyCompare(center.y() + 1.0, 1.5)
        && qFuzzyCompare(fill.radius() + 1.0, 1.5);
    if (!defaultGeom) {
        parts.append(QStringLiteral("at %1% %2% %3%")
                         .arg(formatNumber(center.x() * 100.0),
                              formatNumber(center.y() * 100.0),
                              formatNumber(fill.radius() * 100.0)));
    }
    if (fill.spread() != QGradient::PadSpread)
        parts.append(spreadToString(fill.spread()));
    for (const auto& stop : fill.stops())
        parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
    return QStringLiteral("radial-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
}

QString encodeConicalGradient(const SurfaceFill& fill) {
    QStringList parts;
    const QPointF center = fill.center();
    const bool defaultAngle = qFuzzyCompare(fill.angle() + 1.0, 1.0);
    const bool defaultCenter = qFuzzyCompare(center.x() + 1.0, 1.5)
        && qFuzzyCompare(center.y() + 1.0, 1.5);
    if (!defaultAngle || !defaultCenter) {
        QStringList header;
        if (!defaultAngle)
            header.append(QStringLiteral("from %1deg").arg(formatNumber(fill.angle())));
        if (!defaultCenter) {
            header.append(QStringLiteral("at %1% %2%")
                              .arg(formatNumber(center.x() * 100.0),
                                   formatNumber(center.y() * 100.0)));
        }
        parts.append(header.join(QLatin1Char(' ')));
    }
    for (const auto& stop : fill.stops())
        parts.append(QStringLiteral("%1 %2%").arg(formatCssColor(stop.second), formatNumber(stop.first * 100.0)));
    return QStringLiteral("conical-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
}

QString encodeAuroraGradient(const SurfaceFill& fill) {
    QStringList parts;
    parts.reserve(fill.auroraRibbons().size() + 1);
    parts.append(formatCssColor(fill.auroraBaseColor()));
    for (const auto& ribbon : fill.auroraRibbons()) {
        parts.append(QStringLiteral("%1 %2% %3% %4% %5% %6deg")
                         .arg(formatCssColor(ribbon.color),
                              formatNumber(ribbon.center.x() * 100.0),
                              formatNumber(ribbon.center.y() * 100.0),
                              formatNumber(ribbon.radiusX * 100.0),
                              formatNumber(ribbon.radiusY * 100.0),
                              formatNumber(ribbon.angle)));
    }
    return QStringLiteral("aurora-gradient(%1)").arg(parts.join(QStringLiteral(", ")));
}

QString encodeImage(const SurfaceFill& fill) {
    QString mode = fillModeToString(fill.imageFillMode());
    if (fill.imageFillMode() == SurfaceFill::ImageFillMode::NinePatch) {
        const QMargins margins = fill.ninePatchMargins();
        mode = QStringLiteral("nine-patch %1 %2 %3 %4")
                   .arg(margins.left())
                   .arg(margins.top())
                   .arg(margins.right())
                   .arg(margins.bottom());
    }
    return QStringLiteral("image(\"%1\", %2)").arg(escapeQuoted(fill.imageSource()), mode);
}

void appendModifiers(const SurfaceFill& fill, QString& css) {
    if (fill.grainStrength() > 1e-4) {
        if (!qFuzzyCompare(fill.grainScale() + 1.0, 2.0))
            css += QStringLiteral(" grain(%1% %2x)").arg(formatNumber(fill.grainStrength() * 100.0), formatNumber(fill.grainScale()));
        else
            css += QStringLiteral(" grain(%1%)").arg(formatNumber(fill.grainStrength() * 100.0));
    }
    if (fill.opacity() < 1.0 - 1e-4)
        css += QStringLiteral(" opacity(%1)").arg(formatNumber(fill.opacity()));
}

} // namespace

QString SurfaceFillCodec::encode(const SurfaceFill& fill) {
    QString base;
    switch (fill.type()) {
    case SurfaceFill::Type::None:
        return {};
    case SurfaceFill::Type::Solid:
        base = formatCssColor(fill.solidColor());
        break;
    case SurfaceFill::Type::LinearGradient:
        base = encodeLinearGradient(fill);
        break;
    case SurfaceFill::Type::MeshGradient:
        base = encodeMeshGradient(fill);
        break;
    case SurfaceFill::Type::RadialGradient:
        base = encodeRadialGradient(fill);
        break;
    case SurfaceFill::Type::ConicalGradient:
        base = encodeConicalGradient(fill);
        break;
    case SurfaceFill::Type::AuroraGradient:
        base = encodeAuroraGradient(fill);
        break;
    case SurfaceFill::Type::Image:
        base = encodeImage(fill);
        break;
    }

    appendModifiers(fill, base);
    return base;
}

SurfaceFill SurfaceFillCodec::decode(const QString& raw, bool* ok) {
    if (ok)
        *ok = false;

    QString text = raw.trimmed();
    if (text.isEmpty() || text.compare(QStringLiteral("none"), Qt::CaseInsensitive) == 0) {
        if (ok)
            *ok = true;
        return SurfaceFill::none();
    }

    ParsedModifiers modifiers;
    if (!stripModifiers(text, modifiers))
        return {};

    SurfaceFill result;
    bool parsed = false;
    const QString lower = text.toLower();

    if (lower.startsWith(QStringLiteral("linear-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        parsed = decodeLinearGradient(text.mid(16, text.size() - 17), modifiers.opacity, result);
    } else if (lower.startsWith(QStringLiteral("mesh-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        parsed = decodeMeshGradient(text.mid(14, text.size() - 15), modifiers.opacity, result);
    } else if (lower.startsWith(QStringLiteral("aurora-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        parsed = decodeAuroraGradient(text.mid(16, text.size() - 17), modifiers.opacity, result);
    } else if (lower.startsWith(QStringLiteral("radial-gradient(")) && text.endsWith(QLatin1Char(')'))) {
        parsed = decodeRadialGradient(text.mid(16, text.size() - 17), modifiers.opacity, result);
    } else if ((lower.startsWith(QStringLiteral("conical-gradient(")) || lower.startsWith(QStringLiteral("conic-gradient(")))
               && text.endsWith(QLatin1Char(')'))) {
        const int openIdx = text.indexOf(QLatin1Char('('));
        parsed = decodeConicalGradient(text.mid(openIdx + 1, text.size() - openIdx - 2), modifiers.opacity, result);
    } else if (lower.startsWith(QStringLiteral("image(")) && text.endsWith(QLatin1Char(')'))) {
        parsed = decodeImageFunction(text.mid(6, text.size() - 7), modifiers.opacity, result);
    } else if (lower.startsWith(QStringLiteral("url("))) {
        parsed = decodeUrlFunction(text, modifiers.opacity, result);
    } else {
        bool colorOk = false;
        const QColor color = parseCssColor(text, &colorOk);
        if (colorOk) {
            result = SurfaceFill::solid(color, modifiers.opacity);
            parsed = true;
        }
    }

    if (!parsed)
        return {};

    if (modifiers.grainStrength > 1e-4) {
        result.setGrainStrength(modifiers.grainStrength);
        result.setGrainScale(modifiers.grainScale);
    }
    if (ok)
        *ok = true;
    return result;
}

} // namespace animatedwidgets

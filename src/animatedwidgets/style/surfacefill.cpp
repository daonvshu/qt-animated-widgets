#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/internal/surfacefillcodec.h"

#include <QtMath>

#include <algorithm>
#include <cmath>

namespace animatedwidgets {
namespace {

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

// Composites an added translucent overlay over any existing image overlay via Porter-Duff source-over.
QColor compositeImageOverlay(const QColor& existing, const QColor& added) {
    if (!added.isValid() || added.alpha() == 0)
        return existing;
    if (!existing.isValid() || existing.alpha() == 0)
        return added;

    const qreal srcAlpha = added.alphaF();
    const qreal dstAlpha = existing.alphaF();
    const qreal outAlpha = srcAlpha + dstAlpha * (1.0 - srcAlpha);
    if (outAlpha <= 1e-6)
        return QColor(0, 0, 0, 0);

    const auto blend = [&](qreal srcChannel, qreal dstChannel) {
        return qBound(0, qRound((srcChannel * srcAlpha + dstChannel * dstAlpha * (1.0 - srcAlpha)) / outAlpha), 255);
    };
    return QColor(blend(added.red(), existing.red()),
                  blend(added.green(), existing.green()),
                  blend(added.blue(), existing.blue()),
                  qBound(0, qRound(outAlpha * 255.0), 255));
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
            result.m_imageOverlay = compositeImageOverlay(m_imageOverlay, QColor(0, 0, 0, alpha));
        } else if (darkerFactor < 100) {
            const int alpha = qBound(12, qRound((100 - darkerFactor) * 1.4), 96);
            result.m_imageOverlay = compositeImageOverlay(m_imageOverlay, QColor(255, 255, 255, alpha));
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

QColor SurfaceFill::deriveColor(const QColor& color, qreal intensity) {
    if (!color.isValid() || color.alpha() == 0 || !qIsFinite(intensity))
        return color;

    const qreal clamped = qBound(-1.0, intensity, 1.0);
    if (qFuzzyIsNull(clamped))
        return color;

    if (clamped > 0.0) {
        const qreal factor = 1.0 - clamped;
        return QColor(qBound(0, qRound(color.red() * factor), 255),
                      qBound(0, qRound(color.green() * factor), 255),
                      qBound(0, qRound(color.blue() * factor), 255),
                      color.alpha());
    }

    const qreal lift = -clamped;
    return QColor(qBound(0, qRound(color.red() + (255 - color.red()) * lift), 255),
                  qBound(0, qRound(color.green() + (255 - color.green()) * lift), 255),
                  qBound(0, qRound(color.blue() + (255 - color.blue()) * lift), 255),
                  color.alpha());
}

QColor SurfaceFill::applyDisabledOpacity(const QColor& color, qreal opacityMultiplier) {
    if (!color.isValid() || color.alpha() == 0)
        return color;

    const qreal clamped = qIsFinite(opacityMultiplier) ? qBound(0.0, opacityMultiplier, 1.0) : 1.0;
    QColor result = color;
    result.setAlpha(qBound(0, qRound(color.alpha() * clamped), 255));
    return result;
}

SurfaceFill SurfaceFill::withIntensity(qreal intensity) const {
    if (m_type == Type::None || !qIsFinite(intensity))
        return *this;

    const qreal clamped = qBound(-1.0, intensity, 1.0);
    if (qFuzzyIsNull(clamped))
        return *this;

    SurfaceFill result = *this;
    switch (m_type) {
    case Type::None:
        return result;
    case Type::Solid:
        result.m_solidColor = deriveColor(m_solidColor, clamped);
        return result;
    case Type::MeshGradient:
        for (auto& point : result.m_meshPoints)
            point.color = deriveColor(point.color, clamped);
        return result;
    case Type::LinearGradient:
    case Type::RadialGradient:
    case Type::ConicalGradient:
        for (auto& stop : result.m_stops)
            stop.second = deriveColor(stop.second, clamped);
        return result;
    case Type::AuroraGradient:
        result.m_auroraBaseColor = deriveColor(m_auroraBaseColor, clamped);
        for (auto& ribbon : result.m_auroraRibbons)
            ribbon.color = deriveColor(ribbon.color, clamped);
        return result;
    case Type::Image: {
        const int alpha = qBound(0, qRound(qAbs(clamped) * 255.0), 255);
        const int channel = clamped > 0.0 ? 0 : 255;
        result.m_imageOverlay = compositeImageOverlay(m_imageOverlay, QColor(channel, channel, channel, alpha));
        return result;
    }
    }
    return result;
}

SurfaceFill SurfaceFill::withDisabledOpacity(qreal opacityMultiplier) const {
    if (m_type == Type::None)
        return *this;

    const qreal clamped = qIsFinite(opacityMultiplier) ? qBound(0.0, opacityMultiplier, 1.0) : 1.0;
    SurfaceFill result = *this;
    result.m_opacity = qBound(0.0, m_opacity * clamped, 1.0);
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

SurfaceFill SurfaceFill::detachedCopy() const {
    SurfaceFill copy = *this;
    if (!copy.m_imageSource.isEmpty())
        copy.m_imageSource = StyleSnapshotUtils::detachedString(copy.m_imageSource);
    copy.m_stops.detach();
    copy.m_meshPoints.detach();
    copy.m_auroraRibbons.detach();
    return copy;
}

QString SurfaceFill::toCssString() const {
    return SurfaceFillCodec::encode(*this);
}

SurfaceFill SurfaceFill::fromCssString(const QString& raw, bool* ok) {
    return SurfaceFillCodec::decode(raw, ok);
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

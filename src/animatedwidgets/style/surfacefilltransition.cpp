#include "animatedwidgets/style/surfacefilltransition.h"

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QBrush>
#include <QImage>
#include <QPaintDevice>
#include <QPainter>
#include <QTransform>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace animatedwidgets {
namespace {

QColor interpolateColor(const QColor& start, const QColor& end, qreal progress) {
    const qreal t = qBound(0.0, progress, 1.0);
    const qreal a0 = start.isValid() ? start.alphaF() : 0.0;
    const qreal a1 = end.isValid() ? end.alphaF() : 0.0;
    const qreal a = a0 + (a1 - a0) * t;
    if (a <= 1e-5)
        return QColor(0, 0, 0, 0);

    const qreal r = (start.redF() * a0 + (end.redF() * a1 - start.redF() * a0) * t) / a;
    const qreal g = (start.greenF() * a0 + (end.greenF() * a1 - start.greenF() * a0) * t) / a;
    const qreal b = (start.blueF() * a0 + (end.blueF() * a1 - start.blueF() * a0) * t) / a;
    return QColor::fromRgbF(qBound(0.0, r, 1.0), qBound(0.0, g, 1.0), qBound(0.0, b, 1.0), qBound(0.0, a, 1.0));
}

QColor sampleStops(const QGradientStops& stops, qreal position) {
    if (stops.isEmpty())
        return Qt::transparent;
    if (position <= stops.first().first)
        return stops.first().second;
    if (position >= stops.last().first)
        return stops.last().second;

    for (int i = 1; i < stops.size(); ++i) {
        const auto& prev = stops.at(i - 1);
        const auto& curr = stops.at(i);
        if (position <= curr.first) {
            const qreal span = curr.first - prev.first;
            if (span <= 1e-6)
                return curr.second;
            return interpolateColor(prev.second, curr.second, (position - prev.first) / span);
        }
    }
    return stops.last().second;
}

qreal interpolateAngle(qreal fromAngle, qreal toAngle, qreal progress) {
    qreal delta = std::fmod(toAngle - fromAngle + 540.0, 360.0) - 180.0;
    if (delta < -180.0)
        delta += 360.0;
    qreal angle = std::fmod(fromAngle + delta * progress, 360.0);
    if (angle < 0.0)
        angle += 360.0;
    return angle;
}

SurfaceFill promoteForMorph(const SurfaceFill& fill, const SurfaceFill& reference) {
    if (fill.type() == reference.type())
        return fill;
    const QColor flatColor = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor(0, 0, 0, 0);
    const qreal opacity = fill.type() == SurfaceFill::Type::None ? 0.0 : fill.opacity();
    if (reference.type() == SurfaceFill::Type::LinearGradient) {
        return SurfaceFill::linearGradient(reference.angle(), {{0.0, flatColor}, {1.0, flatColor}}, opacity, reference.spread())
            .withGrain(fill.grainStrength(), fill.grainScale());
    }
    if (reference.type() == SurfaceFill::Type::MeshGradient) {
        QVector<SurfaceFill::MeshPoint> points;
        points.reserve(reference.meshPoints().size());
        for (const auto& refPoint : reference.meshPoints())
            points.append({refPoint.position, flatColor});
        return SurfaceFill::meshGradient(points, opacity).withGrain(fill.grainStrength(), fill.grainScale());
    }
    if (reference.type() == SurfaceFill::Type::RadialGradient) {
        return SurfaceFill::radialGradient({{0.0, flatColor}, {1.0, flatColor}}, reference.center(), reference.radius(), opacity, reference.spread())
            .withGrain(fill.grainStrength(), fill.grainScale());
    }
    if (reference.type() == SurfaceFill::Type::ConicalGradient) {
        return SurfaceFill::conicalGradient({{0.0, flatColor}, {1.0, flatColor}}, reference.center(), reference.angle(), opacity)
            .withGrain(fill.grainStrength(), fill.grainScale());
    }
    if (reference.type() == SurfaceFill::Type::AuroraGradient) {
        QVector<SurfaceFill::AuroraRibbon> ribbons;
        ribbons.reserve(reference.auroraRibbons().size());
        for (const auto& refRibbon : reference.auroraRibbons()) {
            SurfaceFill::AuroraRibbon flatRibbon = refRibbon;
            flatRibbon.color = QColor(refRibbon.color.red(), refRibbon.color.green(), refRibbon.color.blue(), 0);
            ribbons.append(flatRibbon);
        }
        return SurfaceFill::auroraGradient(flatColor, ribbons, opacity)
            .withGrain(fill.grainStrength(), fill.grainScale());
    }
    return SurfaceFill::solid(flatColor, opacity).withGrain(fill.grainStrength(), fill.grainScale());
}

bool canMorphDirectly(const SurfaceFill& from, const SurfaceFill& to) {
    const auto a = from.type();
    const auto b = to.type();
    if (a == SurfaceFill::Type::Image || b == SurfaceFill::Type::Image)
        return false;
    if (from.isGradient() && to.isGradient() && a != b)
        return false;
    if (a == SurfaceFill::Type::MeshGradient && b == SurfaceFill::Type::MeshGradient
        && from.meshPoints().size() != to.meshPoints().size()) {
        return false;
    }
    if (a == SurfaceFill::Type::AuroraGradient && b == SurfaceFill::Type::AuroraGradient
        && from.auroraRibbons().size() != to.auroraRibbons().size()) {
        return false;
    }
    if ((a == SurfaceFill::Type::LinearGradient || a == SurfaceFill::Type::RadialGradient)
        && a == b && from.spread() != to.spread()) {
        return false;
    }
    return true;
}

void alignGradientStops(const QGradientStops& a, const QGradientStops& b, QGradientStops& outA, QGradientStops& outB) {
    QVector<qreal> positions;
    positions.reserve(a.size() + b.size());
    for (const auto& s : a)
        positions.append(s.first);
    for (const auto& s : b)
        positions.append(s.first);
    std::sort(positions.begin(), positions.end());

    QVector<qreal> unique;
    unique.reserve(positions.size());
    for (qreal p : positions) {
        if (unique.isEmpty() || qAbs(p - unique.last()) > 1e-4)
            unique.append(p);
    }

    outA.clear();
    outB.clear();
    outA.reserve(unique.size());
    outB.reserve(unique.size());
    for (qreal p : unique) {
        outA.append({p, sampleStops(a, p)});
        outB.append({p, sampleStops(b, p)});
    }
}

void blendPremultipliedImages(const QImage& from, const QImage& to, QImage& output, qreal progress) {
    const int weightTo = qBound(0, qRound(progress * 256.0), 256);
    const int weightFrom = 256 - weightTo;
    const int width = output.width();
    const int height = output.height();
    for (int y = 0; y < height; ++y) {
        const auto* srcA = reinterpret_cast<const QRgb*>(from.constScanLine(y));
        const auto* srcB = reinterpret_cast<const QRgb*>(to.constScanLine(y));
        auto* dst = reinterpret_cast<QRgb*>(output.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const QRgb pa = srcA[x];
            const QRgb pb = srcB[x];
            const int r = (qRed(pa) * weightFrom + qRed(pb) * weightTo + 128) >> 8;
            const int g = (qGreen(pa) * weightFrom + qGreen(pb) * weightTo + 128) >> 8;
            const int b = (qBlue(pa) * weightFrom + qBlue(pb) * weightTo + 128) >> 8;
            const int a = (qAlpha(pa) * weightFrom + qAlpha(pb) * weightTo + 128) >> 8;
            dst[x] = qRgba(r, g, b, a);
        }
    }
}

} // namespace

struct SurfaceFillTransition::Private {
    explicit Private(SurfaceFillTransition* owner)
        : m_transition(owner)
    {
        m_transition.setDuration(m_duration);
        m_transition.setEasingCurve(QEasingCurve::OutCubic);
        m_transition.setTarget(1.0, true);
    }

    SurfaceFill evaluateMorph(qreal t) const {
        if (t <= 0.0)
            return m_from;
        if (t >= 1.0)
            return m_to;

        const qreal opacity = m_morphFrom.opacity() + (m_morphTo.opacity() - m_morphFrom.opacity()) * t;
        const qreal grainStrength = m_morphFrom.grainStrength() + (m_morphTo.grainStrength() - m_morphFrom.grainStrength()) * t;
        const qreal grainScale = m_morphFrom.grainScale() + (m_morphTo.grainScale() - m_morphFrom.grainScale()) * t;
        const auto applyGrain = [&](SurfaceFill fill) -> SurfaceFill {
            if (grainStrength > 1e-4) {
                fill.setGrainStrength(grainStrength);
                fill.setGrainScale(grainScale);
            }
            return fill;
        };

        if (m_morphTo.type() == SurfaceFill::Type::Solid) {
            return applyGrain(SurfaceFill::solid(interpolateColor(m_morphFrom.solidColor(), m_morphTo.solidColor(), t), opacity));
        }

        if (m_morphTo.type() == SurfaceFill::Type::MeshGradient) {
            const auto& fromPts = m_morphFrom.meshPoints();
            const auto& toPts = m_morphTo.meshPoints();
            const int count = qMin(fromPts.size(), toPts.size());
            QVector<SurfaceFill::MeshPoint> points;
            points.reserve(count);
            for (int i = 0; i < count; ++i) {
                const QPointF pos(fromPts.at(i).position.x() + (toPts.at(i).position.x() - fromPts.at(i).position.x()) * t,
                                  fromPts.at(i).position.y() + (toPts.at(i).position.y() - fromPts.at(i).position.y()) * t);
                points.append({pos, interpolateColor(fromPts.at(i).color, toPts.at(i).color, t)});
            }
            return applyGrain(SurfaceFill::meshGradient(points, opacity));
        }

        if (m_morphTo.type() == SurfaceFill::Type::AuroraGradient) {
            const auto& fromRibbons = m_morphFrom.auroraRibbons();
            const auto& toRibbons = m_morphTo.auroraRibbons();
            const int count = qMin(fromRibbons.size(), toRibbons.size());
            QVector<SurfaceFill::AuroraRibbon> ribbons;
            ribbons.reserve(count);
            for (int i = 0; i < count; ++i) {
                const auto& a = fromRibbons.at(i);
                const auto& b = toRibbons.at(i);
                SurfaceFill::AuroraRibbon r;
                r.center = QPointF(a.center.x() + (b.center.x() - a.center.x()) * t,
                                   a.center.y() + (b.center.y() - a.center.y()) * t);
                r.radiusX = a.radiusX + (b.radiusX - a.radiusX) * t;
                r.radiusY = a.radiusY + (b.radiusY - a.radiusY) * t;
                r.angle = a.angle + (b.angle - a.angle) * t;
                r.color = interpolateColor(a.color, b.color, t);
                ribbons.append(r);
            }
            return applyGrain(SurfaceFill::auroraGradient(
                interpolateColor(m_morphFrom.auroraBaseColor(), m_morphTo.auroraBaseColor(), t), ribbons, opacity));
        }

        if (m_morphTo.type() == SurfaceFill::Type::LinearGradient
            || m_morphTo.type() == SurfaceFill::Type::RadialGradient
            || m_morphTo.type() == SurfaceFill::Type::ConicalGradient) {
            QGradientStops stops;
            stops.reserve(m_alignedFromStops.size());
            for (int i = 0; i < m_alignedFromStops.size(); ++i) {
                stops.append({m_alignedFromStops.at(i).first,
                              interpolateColor(m_alignedFromStops.at(i).second, m_alignedToStops.at(i).second, t)});
            }
            if (m_morphTo.type() == SurfaceFill::Type::LinearGradient) {
                return applyGrain(SurfaceFill::linearGradient(
                    interpolateAngle(m_morphFrom.angle(), m_morphTo.angle(), t), stops, opacity, m_morphTo.spread()));
            }
            const QPointF center(m_morphFrom.center().x() + (m_morphTo.center().x() - m_morphFrom.center().x()) * t,
                                 m_morphFrom.center().y() + (m_morphTo.center().y() - m_morphFrom.center().y()) * t);
            if (m_morphTo.type() == SurfaceFill::Type::RadialGradient) {
                const qreal radius = m_morphFrom.radius() + (m_morphTo.radius() - m_morphFrom.radius()) * t;
                return applyGrain(SurfaceFill::radialGradient(stops, center, radius, opacity, m_morphTo.spread()));
            }
            const qreal angle = interpolateAngle(m_morphFrom.angle(), m_morphTo.angle(), t);
            return applyGrain(SurfaceFill::conicalGradient(stops, center, angle, opacity));
        }
        return m_to;
    }

    void prepareMorphData() {
        m_isMorph = canMorphDirectly(m_from, m_to);
        m_alignedFromStops.clear();
        m_alignedToStops.clear();
        if (!m_isMorph)
            return;

        if (m_from.type() == SurfaceFill::Type::None && m_to.type() == SurfaceFill::Type::None) {
            m_morphFrom = SurfaceFill::none();
            m_morphTo = SurfaceFill::none();
            return;
        }

        const SurfaceFill& reference = (m_to.isGradient() || m_from.type() == SurfaceFill::Type::None) ? m_to : m_from;
        m_morphFrom = promoteForMorph(m_from, reference);
        m_morphTo = promoteForMorph(m_to, reference);
        if (m_morphTo.type() == SurfaceFill::Type::LinearGradient
            || m_morphTo.type() == SurfaceFill::Type::RadialGradient
            || m_morphTo.type() == SurfaceFill::Type::ConicalGradient) {
            alignGradientStops(m_morphFrom.stops(), m_morphTo.stops(), m_alignedFromStops, m_alignedToStops);
        }
    }

    void ensureScratchImages(const QSize& pixelSize, qreal dpr) {
        const auto ensure = [&](QImage& image) {
            if (image.size() != pixelSize || image.format() != QImage::Format_ARGB32_Premultiplied)
                image = QImage(pixelSize, QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(dpr);
        };
        ensure(m_scratchFrom);
        ensure(m_scratchTo);
        ensure(m_scratchBlended);
    }

    QImage renderBlendedCrossFade(const QSizeF& logicalSize, qreal dpr, qreal t) {
        const QSize pixelSize(qMax(1, qCeil(logicalSize.width() * dpr)),
                              qMax(1, qCeil(logicalSize.height() * dpr)));
        ensureScratchImages(pixelSize, dpr);
        const QRectF localRect(0.0, 0.0, pixelSize.width() / dpr, pixelSize.height() / dpr);

        m_scratchFrom.fill(Qt::transparent);
        if (!m_from.isEmpty()) {
            QPainter painter(&m_scratchFrom);
            SurfaceFillPainter::paint(painter, localRect, m_from, 0.0, false, &m_fromCache);
        }

        m_scratchTo.fill(Qt::transparent);
        if (!m_to.isEmpty()) {
            QPainter painter(&m_scratchTo);
            SurfaceFillPainter::paint(painter, localRect, m_to, 0.0, false, &m_toCache);
        }

        blendPremultipliedImages(m_scratchFrom, m_scratchTo, m_scratchBlended, t);
        return m_scratchBlended;
    }

    ValueTransition m_transition;
    SurfaceFill m_from;
    SurfaceFill m_to;
    SurfaceFill m_morphFrom;
    SurfaceFill m_morphTo;
    QGradientStops m_alignedFromStops;
    QGradientStops m_alignedToStops;
    SurfaceFillPainter::Cache m_fromCache;
    SurfaceFillPainter::Cache m_toCache;
    QImage m_scratchFrom;
    QImage m_scratchTo;
    QImage m_scratchBlended;
    int m_duration = 300;
    bool m_isMorph = true;
    bool m_reversing = false;
};

SurfaceFillTransition::SurfaceFillTransition(QObject* parent)
    : QObject(parent)
    , d(new Private(this))
{
    connect(&d->m_transition, &ValueTransition::valueChanged, this, [this] {
        if (!d->m_transition.isRunning() && d->m_reversing) {
            d->m_reversing = false;
            d->m_to = d->m_from;
            d->m_toCache = d->m_fromCache;
            d->m_transition.setDuration(d->m_duration);
            d->m_transition.setTarget(1.0, true);
        }
        emit updated();
    });
}

SurfaceFillTransition::~SurfaceFillTransition() = default;

int SurfaceFillTransition::duration() const {
    return d->m_duration;
}

void SurfaceFillTransition::setDuration(int duration) {
    d->m_duration = qMax(0, duration);
    if (!d->m_reversing)
        d->m_transition.setDuration(d->m_duration);
}

QEasingCurve SurfaceFillTransition::easingCurve() const {
    return d->m_transition.easingCurve();
}

void SurfaceFillTransition::setEasingCurve(const QEasingCurve& easingCurve) {
    d->m_transition.setEasingCurve(easingCurve);
}

void SurfaceFillTransition::setTarget(const SurfaceFill& target, bool immediate,
                                      const QSizeF& snapshotSize, qreal devicePixelRatio) {
    const SurfaceFill effectiveTarget = d->m_reversing ? d->m_from : d->m_to;
    if (effectiveTarget == target) {
        if (immediate || d->m_duration <= 0) {
            d->m_reversing = false;
            d->m_from = target;
            d->m_to = target;
            d->m_transition.setDuration(d->m_duration);
            d->m_transition.setTarget(1.0, true);
            d->prepareMorphData();
            emit updated();
        }
        return;
    }

    if (immediate || d->m_duration <= 0) {
        d->m_reversing = false;
        d->m_from = target;
        d->m_to = target;
        d->m_transition.setDuration(d->m_duration);
        d->m_transition.setTarget(1.0, true);
        d->prepareMorphData();
        emit updated();
        return;
    }

    const qreal currentT = progress();
    if (d->m_transition.isRunning() && !d->m_isMorph && !d->m_reversing && target == d->m_from && currentT > 0.0) {
        // Reverse in place without re-rasterizing when returning to the previous state mid-transition.
        d->m_reversing = true;
        d->m_transition.setDuration(qMax(1, qRound(d->m_duration * currentT)));
        d->m_transition.setTarget(0.0, false);
        return;
    }

    if (d->m_transition.isRunning() && !d->m_isMorph && d->m_reversing && target == d->m_to) {
        d->m_reversing = false;
        d->m_transition.setDuration(qMax(1, qRound(d->m_duration * (1.0 - currentT))));
        d->m_transition.setTarget(1.0, false);
        return;
    }

    SurfaceFill startFill;
    if (d->m_transition.isRunning()) {
        if (currentT <= 0.0) {
            startFill = d->m_from;
        } else if (currentT >= 1.0) {
            startFill = d->m_to;
        } else if (d->m_isMorph) {
            startFill = d->evaluateMorph(currentT);
        } else {
            const QSizeF snapSize = !snapshotSize.isEmpty() ? snapshotSize : QSizeF(128.0, 48.0);
            const QImage blended = d->renderBlendedCrossFade(snapSize, qMax<qreal>(1.0, devicePixelRatio), currentT);
            startFill = SurfaceFill::fromImage(QPixmap::fromImage(blended), SurfaceFill::ImageFillMode::Stretch);
        }
    } else {
        startFill = effectiveTarget;
    }

    d->m_reversing = false;
    d->m_from = startFill;
    d->m_to = target;
    d->m_fromCache.clear();
    d->m_toCache.clear();
    d->prepareMorphData();
    d->m_transition.setDuration(d->m_duration);
    d->m_transition.setTarget(0.0, true);
    d->m_transition.setTarget(1.0, false);
}

SurfaceFill SurfaceFillTransition::target() const {
    return d->m_reversing ? d->m_from : d->m_to;
}

SurfaceFill SurfaceFillTransition::currentFill() const {
    const qreal t = progress();
    if (!d->m_transition.isRunning() || t >= 1.0)
        return d->m_reversing ? d->m_from : d->m_to;
    if (t <= 0.0)
        return d->m_from;
    if (d->m_isMorph)
        return d->evaluateMorph(t);
    return t >= 0.5 ? d->m_to : d->m_from;
}

qreal SurfaceFillTransition::progress() const {
    return qBound(0.0, d->m_transition.current().toDouble(), 1.0);
}

bool SurfaceFillTransition::isActive() const {
    return !d->m_to.isEmpty() || (d->m_transition.isRunning() && !d->m_from.isEmpty());
}

bool SurfaceFillTransition::isRunning() const {
    return d->m_transition.isRunning();
}

void SurfaceFillTransition::paint(QPainter& painter, const QRectF& rect, qreal cornerRadius, bool circle) {
    if (!isActive() || rect.isEmpty())
        return;

    const qreal t = progress();
    if (!d->m_transition.isRunning() || t >= 1.0 - 1e-4) {
        const SurfaceFill& active = d->m_reversing ? d->m_from : d->m_to;
        SurfaceFillPainter::paint(painter, rect, active, cornerRadius, circle, &d->m_toCache);
        return;
    }
    if (t <= 1e-4) {
        SurfaceFillPainter::paint(painter, rect, d->m_from, cornerRadius, circle, &d->m_fromCache);
        return;
    }

    if (d->m_isMorph) {
        const SurfaceFill morphed = d->evaluateMorph(t);
        SurfaceFillPainter::paint(painter, rect, morphed, cornerRadius, circle);
        return;
    }

    if (d->m_from.isOpaque() && d->m_to.isOpaque()) {
        SurfaceFillPainter::paint(painter, rect, d->m_from, cornerRadius, circle, &d->m_fromCache);
        painter.save();
        painter.setOpacity(painter.opacity() * t);
        SurfaceFillPainter::paint(painter, rect, d->m_to, cornerRadius, circle, &d->m_toCache);
        painter.restore();
        return;
    }

    const qreal dpr = painter.device() ? qMax<qreal>(1.0, painter.device()->devicePixelRatioF()) : 1.0;
    const QImage blended = d->renderBlendedCrossFade(rect.size(), dpr, t);
    QBrush brush(blended);
    brush.setTransform(QTransform::fromTranslate(rect.left(), rect.top()));

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(brush);
    if (circle) {
        const qreal side = qMin(rect.width(), rect.height());
        painter.drawEllipse(QRectF(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0, side, side));
    } else {
        const qreal radius = qBound(0.0, cornerRadius, qMin(rect.width(), rect.height()) / 2.0);
        painter.drawRoundedRect(rect, radius, radius);
    }
    painter.restore();
}

void SurfaceFillTransition::paint(QPainter& painter, const QPainterPath& shapePath, const QRectF& bounds) {
    if (!isActive() || shapePath.isEmpty() || bounds.isEmpty())
        return;

    const qreal t = progress();
    if (!d->m_transition.isRunning() || t >= 1.0 - 1e-4) {
        const SurfaceFill& active = d->m_reversing ? d->m_from : d->m_to;
        SurfaceFillPainter::paint(painter, shapePath, bounds, active, &d->m_toCache);
        return;
    }
    if (t <= 1e-4) {
        SurfaceFillPainter::paint(painter, shapePath, bounds, d->m_from, &d->m_fromCache);
        return;
    }

    if (d->m_isMorph) {
        const SurfaceFill morphed = d->evaluateMorph(t);
        SurfaceFillPainter::paint(painter, shapePath, bounds, morphed);
        return;
    }

    if (d->m_from.isOpaque() && d->m_to.isOpaque()) {
        SurfaceFillPainter::paint(painter, shapePath, bounds, d->m_from, &d->m_fromCache);
        painter.save();
        painter.setOpacity(painter.opacity() * t);
        SurfaceFillPainter::paint(painter, shapePath, bounds, d->m_to, &d->m_toCache);
        painter.restore();
        return;
    }

    const qreal dpr = painter.device() ? qMax<qreal>(1.0, painter.device()->devicePixelRatioF()) : 1.0;
    const QImage blended = d->renderBlendedCrossFade(bounds.size(), dpr, t);
    QBrush brush(blended);
    brush.setTransform(QTransform::fromTranslate(bounds.left(), bounds.top()));

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.fillPath(shapePath, brush);
    painter.restore();
}

} // namespace animatedwidgets

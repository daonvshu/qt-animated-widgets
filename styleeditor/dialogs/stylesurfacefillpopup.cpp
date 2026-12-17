#include "stylesurfacefillpopup.h"

#include "colorpickerdialog.h"
#include "styleiconresourcepopup.h"
#include "../themes/stylethememanager.h"
#include "../themes/stylethemescope.h"
#include "../utils/styleresourceutils.h"

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QImageReader>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QtMath>

#include <algorithm>
#include <cmath>

using animatedwidgets::SurfaceFill;
using animatedwidgets::SurfaceFillPainter;

namespace {

constexpr int kTypeNone = 0;
constexpr int kTypeSolid = 1;
constexpr int kTypeLinear = 2;
constexpr int kTypeMesh = 3;
constexpr int kTypeRadial = 4;
constexpr int kTypeConical = 5;
constexpr int kTypeAurora = 6;
constexpr int kTypeImage = 7;

bool isDarkThemeWidget(const QWidget* widget) {
    for (const QWidget* current = widget; current; current = current->parentWidget()) {
        if (const auto* scope = current->findChild<StyleThemeScope*>(QString(), Qt::FindDirectChildrenOnly)) {
            if (scope->surface().isValid())
                return scope->surface().lightness() < 128;
        }
    }
    return widget && widget->palette().color(QPalette::Window).lightness() < 128;
}

QGradient::Spread spreadFromComboIndex(int index) {
    switch (index) {
    case 1:
        return QGradient::RepeatSpread;
    case 2:
        return QGradient::ReflectSpread;
    default:
        return QGradient::PadSpread;
    }
}

int comboIndexFromSpread(QGradient::Spread spread) {
    switch (spread) {
    case QGradient::RepeatSpread:
        return 1;
    case QGradient::ReflectSpread:
        return 2;
    case QGradient::PadSpread:
    default:
        return 0;
    }
}

QColor sampleGradientStops(const QGradientStops& stops, qreal position) {
    if (stops.isEmpty())
        return QColor(QStringLiteral("#60a5fa"));

    QGradientStops sorted = stops;
    std::stable_sort(sorted.begin(), sorted.end(), [](const QGradientStop& left, const QGradientStop& right) {
        return left.first < right.first;
    });

    if (position <= sorted.first().first)
        return sorted.first().second;
    if (position >= sorted.last().first)
        return sorted.last().second;

    for (int i = 1; i < sorted.size(); ++i) {
        const auto& prev = sorted.at(i - 1);
        const auto& curr = sorted.at(i);
        if (position <= curr.first) {
            const qreal span = curr.first - prev.first;
            if (span <= 1e-6)
                return curr.second;
            const qreal t = qBound(0.0, (position - prev.first) / span, 1.0);
            const QColor& a = prev.second;
            const QColor& b = curr.second;
            return QColor(qRound(a.red() + (b.red() - a.red()) * t),
                          qRound(a.green() + (b.green() - a.green()) * t),
                          qRound(a.blue() + (b.blue() - a.blue()) * t),
                          qRound(a.alpha() + (b.alpha() - a.alpha()) * t));
        }
    }
    return sorted.last().second;
}

QPointF nextAvailableMeshPosition(const QVector<SurfaceFill::MeshPoint>& points) {
    static const QVector<QPointF> candidates = {
        QPointF(0.5, 0.5), QPointF(0.25, 0.25), QPointF(0.75, 0.25), QPointF(0.25, 0.75), QPointF(0.75, 0.75),
        QPointF(0.5, 0.2), QPointF(0.5, 0.8), QPointF(0.2, 0.5), QPointF(0.8, 0.5)
    };
    auto isOccupied = [&](const QPointF& candidate) {
        for (const auto& pt : points) {
            const QPointF delta = pt.position - candidate;
            if (delta.x() * delta.x() + delta.y() * delta.y() < 0.008)
                return true;
        }
        return false;
    };
    for (const QPointF& candidate : candidates) {
        if (!isOccupied(candidate))
            return candidate;
    }
    const int n = points.size();
    const qreal x = qBound(0.1, 0.15 + ((n * 19) % 71) / 100.0, 0.9);
    const qreal y = qBound(0.1, 0.15 + ((n * 31) % 71) / 100.0, 0.9);
    return QPointF(x, y);
}

} // namespace

class StyleSurfaceFillPopup::PreviewCanvas final : public QWidget {
public:
    std::function<void(int)> onStopSelected;
    std::function<int(qreal)> onStopAdded;
    std::function<void(int, qreal)> onStopMoved;
    std::function<void(int)> onStopDragFinished;
    std::function<void(int)> onStopDoubleClicked;
    std::function<void(int)> onPointSelected;
    std::function<int(const QPointF&)> onPointAdded;
    std::function<void(int, const QPointF&)> onPointMoved;
    std::function<void(int)> onPointDoubleClicked;
    std::function<void(int)> onAuroraSelected;
    std::function<int(const QPointF&)> onAuroraAdded;
    std::function<void(int, const QPointF&)> onAuroraMoved;
    std::function<void(int)> onAuroraDoubleClicked;
    std::function<void(const QPointF&)> onCenterMoved;
    std::function<void(qreal)> onRadiusChanged;
    std::function<void(qreal)> onAngleChanged;

    explicit PreviewCanvas(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setMouseTracking(true);
    }

    void setFill(const SurfaceFill& fill, const QGradientStops& stops,
                 const QVector<SurfaceFill::MeshPoint>& meshPoints,
                 const QVector<SurfaceFill::AuroraRibbon>& auroraRibbons, int selectedIndex) {
        const SurfaceFill::Type prevType = m_fill.type();
        m_fill = fill;
        m_stops = stops;
        m_meshPoints = meshPoints;
        m_auroraRibbons = auroraRibbons;
        m_selectedIndex = selectedIndex;
        if (prevType != m_fill.type() || !isInteractive()) {
            m_draggingIndex = -1;
            m_hoveredIndex = -1;
            m_dragTarget = DragTarget::None;
            m_hoverTarget = DragTarget::None;
            if (!isInteractive())
                setCursor(Qt::ArrowCursor);
        }
        m_cache.clear();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bounds = canvasBounds();
        constexpr qreal radius = 8.0;
        const bool darkTheme = isDarkThemeWidget(this);

        painter.save();
        painter.setClipPath(SurfaceFillPainter::shapePath(bounds, radius));
        const QColor light = darkTheme ? QColor(42, 50, 68) : QColor(236, 240, 246);
        const QColor dark = darkTheme ? QColor(30, 36, 52) : QColor(218, 224, 234);
        constexpr int tile = 10;
        for (int y = 0; y < height(); y += tile) {
            for (int x = 0; x < width(); x += tile) {
                const bool odd = ((x / tile) + (y / tile)) % 2 != 0;
                painter.fillRect(QRect(x, y, tile, tile), odd ? dark : light);
            }
        }
        painter.restore();

        SurfaceFillPainter::paint(painter, bounds, m_fill, radius, false, &m_cache);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(darkTheme ? QColor(QStringLiteral("#414d64")) : QColor(QStringLiteral("#cbd3df")), 1.0));
        painter.drawRoundedRect(bounds, radius, radius);

        if (isInteractiveLinear() && !m_stops.isEmpty())
            paintLinearStopOverlay(painter);
        else if (isInteractiveMesh() && !m_meshPoints.isEmpty())
            paintMeshOverlay(painter);
        else if (isInteractiveRadial())
            paintRadialOverlay(painter);
        else if (isInteractiveConical())
            paintConicalOverlay(painter);
        else if (isInteractiveAurora() && !m_auroraRibbons.isEmpty())
            paintAuroraOverlay(painter);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (!isInteractive() || event->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(event);
            return;
        }

        const QPointF pos(event->pos());
        if (isInteractiveLinear()) {
            const int hit = hitTestStop(pos);
            if (hit >= 0) {
                m_selectedIndex = hit;
                m_draggingIndex = hit;
                setCursor(Qt::ClosedHandCursor);
                if (onStopSelected)
                    onStopSelected(hit);
                update();
                return;
            }

            const qreal t = quantizedLinearPosition(pos);
            if (onStopAdded) {
                const int added = onStopAdded(t);
                if (added >= 0) {
                    m_selectedIndex = added;
                    m_draggingIndex = added;
                    setCursor(Qt::ClosedHandCursor);
                }
            }
            update();
            return;
        }

        if (isInteractiveMesh()) {
            const int hit = hitTestPoint(pos);
            if (hit >= 0) {
                m_selectedIndex = hit;
                m_draggingIndex = hit;
                setCursor(Qt::ClosedHandCursor);
                if (onPointSelected)
                    onPointSelected(hit);
                update();
                return;
            }

            const QPointF normalized = canvasToMeshPoint(pos);
            if (onPointAdded) {
                const int added = onPointAdded(normalized);
                if (added >= 0) {
                    m_selectedIndex = added;
                    m_draggingIndex = added;
                    setCursor(Qt::ClosedHandCursor);
                }
            }
            update();
            return;
        }

        if (isInteractiveAurora()) {
            const int hit = hitTestAurora(pos);
            if (hit >= 0) {
                m_selectedIndex = hit;
                m_draggingIndex = hit;
                setCursor(Qt::ClosedHandCursor);
                if (onAuroraSelected)
                    onAuroraSelected(hit);
                update();
                return;
            }

            const QPointF normalized = canvasToCenter(pos);
            if (onAuroraAdded) {
                const int added = onAuroraAdded(normalized);
                if (added >= 0) {
                    m_selectedIndex = added;
                    m_draggingIndex = added;
                    setCursor(Qt::ClosedHandCursor);
                }
            }
            update();
            return;
        }

        const DragTarget hit = hitTestGeometryHandle(pos);
        if (hit == DragTarget::Radius || hit == DragTarget::Angle) {
            m_dragTarget = hit;
            setCursor(Qt::ClosedHandCursor);
            update();
            return;
        }

        m_dragTarget = DragTarget::Center;
        setCursor(Qt::ClosedHandCursor);
        if (hit != DragTarget::Center) {
            const QPointF normalized = canvasToCenter(pos);
            m_fill.setCenter(normalized);
            if (onCenterMoved)
                onCenterMoved(normalized);
        }
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (!isInteractive()) {
            QWidget::mouseMoveEvent(event);
            return;
        }

        const QPointF pos(event->pos());
        if (isInteractiveLinear()) {
            if (m_draggingIndex >= 0 && m_draggingIndex < m_stops.size()) {
                const qreal t = quantizedLinearPosition(pos);
                if (!qFuzzyCompare(m_stops.at(m_draggingIndex).first + 1.0, t + 1.0)) {
                    m_stops[m_draggingIndex].first = t;
                    if (onStopMoved)
                        onStopMoved(m_draggingIndex, t);
                }
                return;
            }

            const int hit = hitTestStop(pos);
            if (hit != m_hoveredIndex) {
                m_hoveredIndex = hit;
                update();
            }
            setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
            return;
        }

        if (isInteractiveMesh()) {
            if (m_draggingIndex >= 0 && m_draggingIndex < m_meshPoints.size()) {
                const QPointF normalized = canvasToMeshPoint(pos);
                const QPointF current = m_meshPoints.at(m_draggingIndex).position;
                if (!qFuzzyCompare(current.x() + 1.0, normalized.x() + 1.0)
                    || !qFuzzyCompare(current.y() + 1.0, normalized.y() + 1.0)) {
                    m_meshPoints[m_draggingIndex].position = normalized;
                    if (onPointMoved)
                        onPointMoved(m_draggingIndex, normalized);
                }
                return;
            }

            const int hit = hitTestPoint(pos);
            if (hit != m_hoveredIndex) {
                m_hoveredIndex = hit;
                update();
            }
            setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
            return;
        }

        if (isInteractiveAurora()) {
            if (m_draggingIndex >= 0 && m_draggingIndex < m_auroraRibbons.size()) {
                const QPointF normalized = canvasToCenter(pos);
                const QPointF current = m_auroraRibbons.at(m_draggingIndex).center;
                if (!qFuzzyCompare(current.x() + 1.0, normalized.x() + 1.0)
                    || !qFuzzyCompare(current.y() + 1.0, normalized.y() + 1.0)) {
                    m_auroraRibbons[m_draggingIndex].center = normalized;
                    if (onAuroraMoved)
                        onAuroraMoved(m_draggingIndex, normalized);
                }
                return;
            }

            const int hit = hitTestAurora(pos);
            if (hit != m_hoveredIndex) {
                m_hoveredIndex = hit;
                update();
            }
            setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
            return;
        }

        if (m_dragTarget == DragTarget::Center) {
            const QPointF normalized = canvasToCenter(pos);
            const QPointF current = m_fill.center();
            if (!qFuzzyCompare(current.x() + 1.0, normalized.x() + 1.0)
                || !qFuzzyCompare(current.y() + 1.0, normalized.y() + 1.0)) {
                m_fill.setCenter(normalized);
                if (onCenterMoved)
                    onCenterMoved(normalized);
            }
            return;
        }

        if (m_dragTarget == DragTarget::Radius) {
            const QRectF bounds = canvasBounds();
            const qreal maxDim = qMax(1.0, qMax(bounds.width(), bounds.height()));
            const QPointF delta = pos - centerToCanvas(m_fill.center());
            const qreal dist = std::hypot(delta.x(), delta.y());
            const qreal radius = qBound(0.05, qRound((dist / maxDim) * 100.0) / 100.0, 2.0);
            if (!qFuzzyCompare(m_fill.radius() + 1.0, radius + 1.0)) {
                m_fill.setRadius(radius);
                if (onRadiusChanged)
                    onRadiusChanged(radius);
            }
            return;
        }

        if (m_dragTarget == DragTarget::Angle) {
            const QPointF delta = pos - centerToCanvas(m_fill.center());
            if (delta.x() * delta.x() + delta.y() * delta.y() > 4.0) {
                qreal deg = qRadiansToDegrees(std::atan2(-delta.y(), delta.x()));
                if (deg < 0.0)
                    deg += 360.0;
                const int snapped = qRound(deg) % 360;
                if (!qFuzzyCompare(m_fill.angle() + 1.0, snapped + 1.0)) {
                    m_fill.setAngle(snapped);
                    if (onAngleChanged)
                        onAngleChanged(snapped);
                }
            }
            return;
        }

        const DragTarget hit = hitTestGeometryHandle(pos);
        if (hit != m_hoverTarget) {
            m_hoverTarget = hit;
            update();
        }
        setCursor(hit != DragTarget::None ? Qt::OpenHandCursor : Qt::CrossCursor);
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && (m_draggingIndex >= 0 || m_dragTarget != DragTarget::None)) {
            const int finished = m_draggingIndex;
            m_draggingIndex = -1;
            m_dragTarget = DragTarget::None;
            const QPointF pos(event->pos());
            if (isInteractiveLinear()) {
                const int hit = hitTestStop(pos);
                m_hoveredIndex = hit;
                setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
                if (finished >= 0 && onStopDragFinished)
                    onStopDragFinished(finished);
            } else if (isInteractiveMesh()) {
                const int hit = hitTestPoint(pos);
                m_hoveredIndex = hit;
                setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
            } else if (isInteractiveAurora()) {
                const int hit = hitTestAurora(pos);
                m_hoveredIndex = hit;
                setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
            } else if (isInteractive()) {
                const DragTarget hit = hitTestGeometryHandle(pos);
                m_hoverTarget = hit;
                setCursor(hit != DragTarget::None ? Qt::OpenHandCursor : Qt::CrossCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
            update();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) {
            QWidget::mouseDoubleClickEvent(event);
            return;
        }
        if (isInteractiveLinear()) {
            const int hit = hitTestStop(QPointF(event->pos()));
            if (hit >= 0 && onStopDoubleClicked)
                onStopDoubleClicked(hit);
            return;
        }
        if (isInteractiveMesh()) {
            const int hit = hitTestPoint(QPointF(event->pos()));
            if (hit >= 0 && onPointDoubleClicked)
                onPointDoubleClicked(hit);
            return;
        }
        if (isInteractiveAurora()) {
            const int hit = hitTestAurora(QPointF(event->pos()));
            if (hit >= 0 && onAuroraDoubleClicked)
                onAuroraDoubleClicked(hit);
            return;
        }
        QWidget::mouseDoubleClickEvent(event);
    }

    void leaveEvent(QEvent* event) override {
        if (m_draggingIndex < 0 && m_hoveredIndex >= 0) {
            m_hoveredIndex = -1;
            update();
        }
        if (m_dragTarget == DragTarget::None && m_hoverTarget != DragTarget::None) {
            m_hoverTarget = DragTarget::None;
            update();
        }
        QWidget::leaveEvent(event);
    }

private:
    enum class DragTarget {
        None,
        Center,
        Radius,
        Angle
    };

    bool isInteractiveLinear() const {
        return m_fill.type() == SurfaceFill::Type::LinearGradient;
    }

    bool isInteractiveMesh() const {
        return m_fill.type() == SurfaceFill::Type::MeshGradient;
    }

    bool isInteractiveRadial() const {
        return m_fill.type() == SurfaceFill::Type::RadialGradient;
    }

    bool isInteractiveConical() const {
        return m_fill.type() == SurfaceFill::Type::ConicalGradient;
    }

    bool isInteractiveAurora() const {
        return m_fill.type() == SurfaceFill::Type::AuroraGradient;
    }

    bool isInteractive() const {
        return isInteractiveLinear() || isInteractiveMesh() || isInteractiveRadial()
            || isInteractiveConical() || isInteractiveAurora();
    }

    void linearAxis(QPointF& start, QPointF& end) const {
        const QRectF bounds = canvasBounds();
        constexpr qreal padding = 13.0;
        const QRectF inner = bounds.adjusted(padding, padding, -padding, -padding);
        const QPointF center = bounds.center();
        if (inner.width() <= 2.0 || inner.height() <= 2.0) {
            start = center;
            end = center;
            return;
        }

        const qreal rad = qDegreesToRadians(m_fill.angle());
        const qreal dx = qSin(rad);
        const qreal dy = -qCos(rad);
        const qreal maxX = qAbs(dx) > 1e-6 ? (inner.width() * 0.5) / qAbs(dx) : 1e9;
        const qreal maxY = qAbs(dy) > 1e-6 ? (inner.height() * 0.5) / qAbs(dy) : 1e9;
        const qreal halfLen = qMin(maxX, maxY);
        start = center - QPointF(dx * halfLen, dy * halfLen);
        end = center + QPointF(dx * halfLen, dy * halfLen);
    }

    QPointF stopPoint(int index) const {
        QPointF start;
        QPointF end;
        linearAxis(start, end);
        const qreal t = qBound(0.0, m_stops.at(index).first, 1.0);
        return start + (end - start) * t;
    }

    qreal quantizedLinearPosition(const QPointF& pos) const {
        QPointF start;
        QPointF end;
        linearAxis(start, end);
        const QPointF axis = end - start;
        const qreal lenSq = axis.x() * axis.x() + axis.y() * axis.y();
        const qreal raw = lenSq > 1e-6 ? QPointF::dotProduct(pos - start, axis) / lenSq : 0.5;
        return qBound(0.0, qRound(raw * 100.0) / 100.0, 1.0);
    }

    int hitTestStop(const QPointF& pos) const {
        constexpr qreal hitRadiusSq = 11.0 * 11.0;
        auto matches = [&](int index) {
            const QPointF delta = pos - stopPoint(index);
            return (delta.x() * delta.x() + delta.y() * delta.y()) <= hitRadiusSq;
        };

        if (m_selectedIndex >= 0 && m_selectedIndex < m_stops.size() && matches(m_selectedIndex))
            return m_selectedIndex;
        for (int i = m_stops.size() - 1; i >= 0; --i) {
            if (i != m_selectedIndex && matches(i))
                return i;
        }
        return -1;
    }

    QRectF canvasBounds() const {
        return QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    }

    QRectF pointArea() const {
        const QRectF bounds = canvasBounds();
        constexpr qreal padding = 11.0;
        const QRectF inner = bounds.adjusted(padding, padding, -padding, -padding);
        return (inner.width() > 2.0 && inner.height() > 2.0) ? inner : bounds;
    }

    QPointF meshPointToCanvas(const QPointF& normalized) const {
        const QRectF area = pointArea();
        return QPointF(area.left() + area.width() * qBound(0.0, normalized.x(), 1.0),
                       area.top() + area.height() * qBound(0.0, normalized.y(), 1.0));
    }

    QPointF canvasToMeshPoint(const QPointF& pos) const {
        const QRectF area = pointArea();
        const qreal rawX = area.width() > 1e-6 ? (pos.x() - area.left()) / area.width() : 0.5;
        const qreal rawY = area.height() > 1e-6 ? (pos.y() - area.top()) / area.height() : 0.5;
        return QPointF(qBound(0.0, qRound(rawX * 100.0) / 100.0, 1.0),
                       qBound(0.0, qRound(rawY * 100.0) / 100.0, 1.0));
    }

    QPointF centerToCanvas(const QPointF& normalized) const {
        const QRectF bounds = canvasBounds();
        return QPointF(bounds.left() + bounds.width() * qBound(0.0, normalized.x(), 1.0),
                       bounds.top() + bounds.height() * qBound(0.0, normalized.y(), 1.0));
    }

    QPointF canvasToCenter(const QPointF& pos) const {
        const QRectF bounds = canvasBounds();
        const qreal rawX = bounds.width() > 1e-6 ? (pos.x() - bounds.left()) / bounds.width() : 0.5;
        const qreal rawY = bounds.height() > 1e-6 ? (pos.y() - bounds.top()) / bounds.height() : 0.5;
        return QPointF(qBound(0.0, qRound(rawX * 100.0) / 100.0, 1.0),
                       qBound(0.0, qRound(rawY * 100.0) / 100.0, 1.0));
    }

    QPointF radialRadiusHandlePos(bool* visible = nullptr) const {
        if (visible)
            *visible = false;
        const QRectF bounds = canvasBounds();
        const QRectF safe = bounds.adjusted(8.0, 8.0, -8.0, -8.0);
        const QPointF center = centerToCanvas(m_fill.center());
        const qreal radiusPx = qMax(1.0, qMax(bounds.width(), bounds.height()) * m_fill.radius());
        if (radiusPx < 14.0)
            return center;

        static const qreal preferredAngles[] = {0.0, 180.0, 25.0, -25.0, 155.0, -155.0, 50.0, -50.0, 130.0, -130.0, 90.0, -90.0};
        for (qreal deg : preferredAngles) {
            const qreal rad = qDegreesToRadians(deg);
            const QPointF candidate(center.x() + radiusPx * std::cos(rad), center.y() - radiusPx * std::sin(rad));
            if (safe.contains(candidate)) {
                if (visible)
                    *visible = true;
                return candidate;
            }
        }
        for (int i = 0; i < 36; ++i) {
            const qreal rad = qDegreesToRadians(i * 10.0);
            const QPointF candidate(center.x() + radiusPx * std::cos(rad), center.y() - radiusPx * std::sin(rad));
            if (safe.contains(candidate)) {
                if (visible)
                    *visible = true;
                return candidate;
            }
        }
        return center;
    }

    QPointF conicalAngleHandlePos() const {
        const QRectF bounds = canvasBounds();
        const QRectF safe = bounds.adjusted(8.0, 8.0, -8.0, -8.0);
        const QPointF center = centerToCanvas(m_fill.center());
        const qreal rad = qDegreesToRadians(m_fill.angle());
        const qreal dx = std::cos(rad);
        const qreal dy = -std::sin(rad);

        qreal maxDist = 40.0;
        if (dx > 1e-4)
            maxDist = qMin(maxDist, (safe.right() - center.x()) / dx);
        else if (dx < -1e-4)
            maxDist = qMin(maxDist, (safe.left() - center.x()) / dx);
        if (dy > 1e-4)
            maxDist = qMin(maxDist, (safe.bottom() - center.y()) / dy);
        else if (dy < -1e-4)
            maxDist = qMin(maxDist, (safe.top() - center.y()) / dy);

        const qreal dist = qBound(18.0, maxDist, 40.0);
        return QPointF(qBound(safe.left(), center.x() + dx * dist, safe.right()),
                       qBound(safe.top(), center.y() + dy * dist, safe.bottom()));
    }

    DragTarget hitTestGeometryHandle(const QPointF& pos) const {
        const QPointF center = centerToCanvas(m_fill.center());
        const QPointF deltaCenter = pos - center;
        if (deltaCenter.x() * deltaCenter.x() + deltaCenter.y() * deltaCenter.y() <= 12.0 * 12.0)
            return DragTarget::Center;

        if (isInteractiveRadial()) {
            bool hasHandle = false;
            const QPointF handle = radialRadiusHandlePos(&hasHandle);
            if (hasHandle) {
                const QPointF delta = pos - handle;
                if (delta.x() * delta.x() + delta.y() * delta.y() <= 10.5 * 10.5)
                    return DragTarget::Radius;
            }
        } else if (isInteractiveConical()) {
            const QPointF handle = conicalAngleHandlePos();
            const QPointF delta = pos - handle;
            if (delta.x() * delta.x() + delta.y() * delta.y() <= 10.5 * 10.5)
                return DragTarget::Angle;
        }
        return DragTarget::None;
    }

    int hitTestPoint(const QPointF& pos) const {
        constexpr qreal hitRadiusSq = 11.0 * 11.0;
        auto matches = [&](int index) {
            const QPointF delta = pos - meshPointToCanvas(m_meshPoints.at(index).position);
            return (delta.x() * delta.x() + delta.y() * delta.y()) <= hitRadiusSq;
        };

        if (m_selectedIndex >= 0 && m_selectedIndex < m_meshPoints.size() && matches(m_selectedIndex))
            return m_selectedIndex;
        for (int i = m_meshPoints.size() - 1; i >= 0; --i) {
            if (i != m_selectedIndex && matches(i))
                return i;
        }
        return -1;
    }

    void paintCenterHandle(QPainter& painter, const QPointF& center, bool active) const {
        const qreal radius = active ? 7.5 : 6.5;
        if (active) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(113, 128, 245, 185));
            painter.drawEllipse(center, radius + 3.0, radius + 3.0);
        }

        painter.setPen(QPen(QColor(0, 0, 0, 150), 1.5));
        painter.setBrush(Qt::white);
        painter.drawEllipse(center, radius, radius);

        painter.setPen(QPen(QColor(40, 48, 66, 220), 1.4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(center.x() - 3.2, center.y()), QPointF(center.x() + 3.2, center.y()));
        painter.drawLine(QPointF(center.x(), center.y() - 3.2), QPointF(center.x(), center.y() + 3.2));
    }

    void paintSecondaryHandle(QPainter& painter, const QPointF& pos, bool active) const {
        const qreal radius = active ? 6.0 : 5.0;
        if (active) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(113, 128, 245, 185));
            painter.drawEllipse(pos, radius + 2.8, radius + 2.8);
        }
        painter.setPen(QPen(QColor(0, 0, 0, 150), 1.4));
        painter.setBrush(QColor(113, 128, 245));
        painter.drawEllipse(pos, radius, radius);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawEllipse(pos, 2.0, 2.0);
    }

    void paintRadialOverlay(QPainter& painter) const {
        const QRectF bounds = canvasBounds();
        const QPointF center = centerToCanvas(m_fill.center());
        const qreal radiusPx = qMax(1.0, qMax(bounds.width(), bounds.height()) * m_fill.radius());

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setClipPath(SurfaceFillPainter::shapePath(bounds, 8.0));

        QPen darkRing(QColor(0, 0, 0, 100), 2.4, Qt::DashLine);
        darkRing.setDashPattern({4.0, 4.0});
        painter.setPen(darkRing);
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, radiusPx, radiusPx);

        QPen lightRing(QColor(255, 255, 255, 210), 1.2, Qt::DashLine);
        lightRing.setDashPattern({4.0, 4.0});
        painter.setPen(lightRing);
        painter.drawEllipse(center, radiusPx, radiusPx);

        bool hasRadiusHandle = false;
        const QPointF radiusPos = radialRadiusHandlePos(&hasRadiusHandle);
        if (hasRadiusHandle) {
            painter.setPen(QPen(QColor(0, 0, 0, 110), 2.4, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(center, radiusPos);
            painter.setPen(QPen(QColor(255, 255, 255, 220), 1.2, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(center, radiusPos);
        }
        painter.restore();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        if (hasRadiusHandle)
            paintSecondaryHandle(painter, radiusPos, m_dragTarget == DragTarget::Radius || m_hoverTarget == DragTarget::Radius);
        paintCenterHandle(painter, center, m_dragTarget == DragTarget::Center || m_hoverTarget == DragTarget::Center);
        painter.restore();
    }

    void paintConicalOverlay(QPainter& painter) const {
        const QRectF bounds = canvasBounds();
        const QPointF center = centerToCanvas(m_fill.center());
        const QPointF angleHandle = conicalAngleHandlePos();
        const qreal rad = qDegreesToRadians(m_fill.angle());
        const qreal rayExtent = std::hypot(bounds.width(), bounds.height());
        const QPointF rayEnd(center.x() + std::cos(rad) * rayExtent, center.y() - std::sin(rad) * rayExtent);

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setClipPath(SurfaceFillPainter::shapePath(bounds, 8.0));

        QPen seamShadow(QColor(0, 0, 0, 95), 2.4, Qt::DashLine);
        seamShadow.setDashPattern({4.0, 4.0});
        painter.setPen(seamShadow);
        painter.drawLine(center, rayEnd);

        QPen seamLight(QColor(255, 255, 255, 200), 1.2, Qt::DashLine);
        seamLight.setDashPattern({4.0, 4.0});
        painter.setPen(seamLight);
        painter.drawLine(center, rayEnd);

        painter.setPen(QPen(QColor(0, 0, 0, 115), 2.6, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center, angleHandle);
        painter.setPen(QPen(QColor(255, 255, 255, 230), 1.3, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center, angleHandle);
        painter.restore();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        paintSecondaryHandle(painter, angleHandle, m_dragTarget == DragTarget::Angle || m_hoverTarget == DragTarget::Angle);
        paintCenterHandle(painter, center, m_dragTarget == DragTarget::Center || m_hoverTarget == DragTarget::Center);
        painter.restore();
    }

    void paintLinearStopOverlay(QPainter& painter) const {
        QPointF start;
        QPointF end;
        linearAxis(start, end);

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);

        painter.setPen(QPen(QColor(0, 0, 0, 110), 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(start, end);
        painter.setPen(QPen(QColor(255, 255, 255, 215), 1.4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(start, end);

        const auto drawHandle = [&](int index) {
            const QPointF center = stopPoint(index);
            const bool selected = (index == m_selectedIndex);
            const bool hovered = (index == m_hoveredIndex || index == m_draggingIndex);
            const qreal radius = selected ? 7.5 : (hovered ? 7.0 : 6.0);

            if (selected) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(113, 128, 245, 190));
                painter.drawEllipse(center, radius + 3.0, radius + 3.0);
            }

            painter.setPen(QPen(QColor(0, 0, 0, 145), 1.5));
            painter.setBrush(Qt::white);
            painter.drawEllipse(center, radius + 1.0, radius + 1.0);

            const QColor fillColor = m_stops.at(index).second;
            painter.setPen(Qt::NoPen);
            if (fillColor.alpha() < 255) {
                painter.setBrush(QColor(220, 224, 232));
                painter.drawEllipse(center, radius - 1.2, radius - 1.2);
            }
            painter.setBrush(fillColor);
            painter.drawEllipse(center, radius - 1.2, radius - 1.2);
        };

        for (int i = 0; i < m_stops.size(); ++i) {
            if (i != m_selectedIndex)
                drawHandle(i);
        }
        if (m_selectedIndex >= 0 && m_selectedIndex < m_stops.size())
            drawHandle(m_selectedIndex);

        painter.restore();
    }

    void paintMeshOverlay(QPainter& painter) const {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);

        const auto drawHandle = [&](int index) {
            const QPointF center = meshPointToCanvas(m_meshPoints.at(index).position);
            const bool selected = (index == m_selectedIndex);
            const bool hovered = (index == m_hoveredIndex || index == m_draggingIndex);
            const qreal radius = selected ? 7.5 : (hovered ? 7.0 : 6.0);

            if (selected) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(113, 128, 245, 190));
                painter.drawEllipse(center, radius + 3.0, radius + 3.0);
            }

            painter.setPen(QPen(QColor(0, 0, 0, 145), 1.5));
            painter.setBrush(Qt::white);
            painter.drawEllipse(center, radius + 1.0, radius + 1.0);

            const QColor fillColor = m_meshPoints.at(index).color;
            painter.setPen(Qt::NoPen);
            if (fillColor.alpha() < 255) {
                painter.setBrush(QColor(220, 224, 232));
                painter.drawEllipse(center, radius - 1.2, radius - 1.2);
            }
            painter.setBrush(fillColor);
            painter.drawEllipse(center, radius - 1.2, radius - 1.2);
        };

        for (int i = 0; i < m_meshPoints.size(); ++i) {
            if (i != m_selectedIndex)
                drawHandle(i);
        }
        if (m_selectedIndex >= 0 && m_selectedIndex < m_meshPoints.size())
            drawHandle(m_selectedIndex);

        painter.restore();
    }

    int hitTestAurora(const QPointF& pos) const {
        constexpr qreal hitRadiusSq = 11.0 * 11.0;
        auto matches = [&](int index) {
            const QPointF delta = pos - centerToCanvas(m_auroraRibbons.at(index).center);
            return (delta.x() * delta.x() + delta.y() * delta.y()) <= hitRadiusSq;
        };

        if (m_selectedIndex >= 0 && m_selectedIndex < m_auroraRibbons.size() && matches(m_selectedIndex))
            return m_selectedIndex;
        for (int i = m_auroraRibbons.size() - 1; i >= 0; --i) {
            if (i != m_selectedIndex && matches(i))
                return i;
        }
        return -1;
    }

    void paintAuroraOverlay(QPainter& painter) const {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);

        const auto drawHandle = [&](int index) {
            const QPointF center = centerToCanvas(m_auroraRibbons.at(index).center);
            const bool selected = (index == m_selectedIndex);
            const bool hovered = (index == m_hoveredIndex || index == m_draggingIndex);
            const qreal radius = selected ? 7.5 : (hovered ? 7.0 : 6.0);

            if (selected) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(113, 128, 245, 190));
                painter.drawEllipse(center, radius + 3.0, radius + 3.0);
            }

            painter.setPen(QPen(QColor(0, 0, 0, 145), 1.5));
            painter.setBrush(Qt::white);
            painter.drawEllipse(center, radius + 1.0, radius + 1.0);

            const QColor fillColor = m_auroraRibbons.at(index).color;
            painter.setPen(Qt::NoPen);
            if (fillColor.alpha() < 255) {
                painter.setBrush(QColor(220, 224, 232));
                painter.drawEllipse(center, radius - 1.2, radius - 1.2);
            }
            painter.setBrush(fillColor);
            painter.drawEllipse(center, radius - 1.2, radius - 1.2);
        };

        for (int i = 0; i < m_auroraRibbons.size(); ++i) {
            if (i != m_selectedIndex)
                drawHandle(i);
        }
        if (m_selectedIndex >= 0 && m_selectedIndex < m_auroraRibbons.size())
            drawHandle(m_selectedIndex);

        painter.restore();
    }

    SurfaceFill m_fill;
    QGradientStops m_stops;
    QVector<SurfaceFill::MeshPoint> m_meshPoints;
    QVector<SurfaceFill::AuroraRibbon> m_auroraRibbons;
    SurfaceFillPainter::Cache m_cache;
    int m_selectedIndex = -1;
    int m_hoveredIndex = -1;
    int m_draggingIndex = -1;
    DragTarget m_dragTarget = DragTarget::None;
    DragTarget m_hoverTarget = DragTarget::None;
};

StyleSurfaceFillPopup::StyleSurfaceFillPopup(const QString& title, const QString& currentCss,
                                             const StyleResourceSettings& resources,
                                             const QList<StyleResourceEntry>& entries,
                                             QWidget* parent)
    : StylePopupDialog(parent)
    , m_resources(resources)
    , m_resourceEntries(entries)
{
    createLayout();

    const QString heading = title.trimmed().isEmpty() ? QStringLiteral("Background fill") : title.trimmed();
    setWindowTitle(heading);
    ui.titleLabel->setText(heading);

    loadFromCss(currentCss);

    connect(ui.typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (m_updating)
            return;
        syncModeVisibility();
        rebuildGradientRows();
        refreshPreview();
    });

    connect(this, &StylePopupDialog::finished, this, [this](int result) {
        if (result == 1)
            emit fillAccepted(m_acceptedCss);
    });
}

StyleResourceSettings StyleSurfaceFillPopup::resourceSettings() const {
    return m_resources;
}

void StyleSurfaceFillPopup::createLayout() {
    ui.setupUi(this);

    m_previewCanvas = new PreviewCanvas(ui.previewHost);
    m_previewCanvas->onStopSelected = [this](int index) {
        m_selectedStopIndex = index;
        refreshSelectionStyles();
    };
    m_previewCanvas->onStopAdded = [this](qreal position) -> int {
        const QColor color = sampleGradientStops(m_stops, position);
        m_stops.append({position, color});
        sortStopsKeepingSelection(m_stops.size() - 1);
        rebuildRadialStopRows();
        refreshPreview();
        return m_selectedStopIndex;
    };
    m_previewCanvas->onStopMoved = [this](int index, qreal position) {
        if (index < 0 || index >= m_stops.size())
            return;
        m_stops[index].first = position;
        if (index < m_stopSpinBoxes.size() && m_stopSpinBoxes.at(index)) {
            const QScopedValueRollback<bool> guard(m_updating, true);
            m_stopSpinBoxes.at(index)->setValue(qRound(position * 100.0));
        }
        refreshPreview();
    };
    m_previewCanvas->onStopDragFinished = [this](int index) {
        sortStopsKeepingSelection(index);
        rebuildRadialStopRows();
        refreshPreview();
    };
    m_previewCanvas->onStopDoubleClicked = [this](int index) {
        m_selectedStopIndex = index;
        refreshSelectionStyles();
        editStopColor(index);
    };
    m_previewCanvas->onPointSelected = [this](int index) {
        m_selectedMeshIndex = index;
        refreshSelectionStyles();
    };
    m_previewCanvas->onPointAdded = [this](const QPointF& position) -> int {
        const QColor color = SurfaceFillPainter::sampleMeshColor(m_meshPoints, position);
        m_meshPoints.append({position, color});
        m_selectedMeshIndex = m_meshPoints.size() - 1;
        rebuildMeshPointRows();
        refreshPreview();
        return m_selectedMeshIndex;
    };
    m_previewCanvas->onPointMoved = [this](int index, const QPointF& position) {
        if (index < 0 || index >= m_meshPoints.size())
            return;
        m_meshPoints[index].position = position;
        {
            const QScopedValueRollback<bool> guard(m_updating, true);
            if (index < m_meshXSpinBoxes.size() && m_meshXSpinBoxes.at(index))
                m_meshXSpinBoxes.at(index)->setValue(qRound(position.x() * 100.0));
            if (index < m_meshYSpinBoxes.size() && m_meshYSpinBoxes.at(index))
                m_meshYSpinBoxes.at(index)->setValue(qRound(position.y() * 100.0));
        }
        refreshPreview();
    };
    m_previewCanvas->onPointDoubleClicked = [this](int index) {
        m_selectedMeshIndex = index;
        refreshSelectionStyles();
        editMeshPointColor(index);
    };
    m_previewCanvas->onAuroraSelected = [this](int index) {
        m_selectedAuroraIndex = index;
        refreshSelectionStyles();
    };
    m_previewCanvas->onAuroraAdded = [this](const QPointF& position) -> int {
        SurfaceFill::AuroraRibbon ribbon;
        ribbon.center = position;
        ribbon.radiusX = 0.62;
        ribbon.radiusY = 0.22;
        ribbon.angle = -22.0;
        ribbon.color = QColor(56, 189, 248, 175);
        m_auroraRibbons.append(ribbon);
        m_selectedAuroraIndex = m_auroraRibbons.size() - 1;
        rebuildAuroraRibbonRows();
        refreshPreview();
        return m_selectedAuroraIndex;
    };
    m_previewCanvas->onAuroraMoved = [this](int index, const QPointF& position) {
        if (index < 0 || index >= m_auroraRibbons.size())
            return;
        m_auroraRibbons[index].center = position;
        {
            const QScopedValueRollback<bool> guard(m_updating, true);
            if (index < m_auroraXSpinBoxes.size() && m_auroraXSpinBoxes.at(index))
                m_auroraXSpinBoxes.at(index)->setValue(qRound(position.x() * 100.0));
            if (index < m_auroraYSpinBoxes.size() && m_auroraYSpinBoxes.at(index))
                m_auroraYSpinBoxes.at(index)->setValue(qRound(position.y() * 100.0));
        }
        refreshPreview();
    };
    m_previewCanvas->onAuroraDoubleClicked = [this](int index) {
        m_selectedAuroraIndex = index;
        refreshSelectionStyles();
        editAuroraRibbonColor(index);
    };
    m_previewCanvas->onCenterMoved = [this](const QPointF& center) {
        {
            const QScopedValueRollback<bool> guard(m_updating, true);
            ui.centerXSpin->setValue(qBound(0, qRound(center.x() * 100.0), 100));
            ui.centerYSpin->setValue(qBound(0, qRound(center.y() * 100.0), 100));
        }
        refreshPreview();
    };
    m_previewCanvas->onRadiusChanged = [this](qreal radius) {
        {
            const QScopedValueRollback<bool> guard(m_updating, true);
            ui.radiusSpin->setValue(qBound(5, qRound(radius * 100.0), 200));
        }
        refreshPreview();
    };
    m_previewCanvas->onAngleChanged = [this](qreal angle) {
        {
            const QScopedValueRollback<bool> guard(m_updating, true);
            ui.angleSpin->setValue(qBound(0, qRound(angle), 360));
        }
        refreshPreview();
    };
    ui.previewHostLayout->addWidget(m_previewCanvas);

    for (aw::SpinBox* spin : {ui.linearAngleSpin, ui.centerXSpin, ui.centerYSpin, ui.radiusSpin, ui.angleSpin,
                              ui.marginLeftSpin, ui.marginTopSpin, ui.marginRightSpin, ui.marginBottomSpin}) {
        spin->setStepButtonSize(QSize(14, 10));
        spin->setStepButtonRightMargin(2);
        spin->setStepIconSize(QSize(8, 8));
        spin->setIconHint(true);
    }

    animatedwidgets::ScrollBar::installOn(*ui.stopsScrollArea);
    animatedwidgets::SmoothScrolling::install(ui.stopsScrollArea);
    ui.stopsScrollArea->viewport()->setAutoFillBackground(false);

    const auto bindPreset = [this](aw::OutlineButton* button, int angle) {
        connect(button, &aw::OutlineButton::clicked, this, [this, angle] {
            ui.linearAngleSpin->setValue(angle);
        });
    };
    bindPreset(ui.angle0Button, 0);
    bindPreset(ui.angle45Button, 45);
    bindPreset(ui.angle90Button, 90);
    bindPreset(ui.angle135Button, 135);
    bindPreset(ui.angle180Button, 180);
}

void StyleSurfaceFillPopup::loadFromCss(const QString& css) {
    const QScopedValueRollback<bool> guard(m_updating, true);

    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    const SurfaceFill effective = ok ? fill : SurfaceFill::none();

    switch (effective.type()) {
    case SurfaceFill::Type::None:
        ui.typeCombo->setCurrentIndex(kTypeNone);
        break;
    case SurfaceFill::Type::Solid:
        ui.typeCombo->setCurrentIndex(kTypeSolid);
        if (effective.solidColor().isValid())
            m_solidColor = effective.solidColor();
        break;
    case SurfaceFill::Type::LinearGradient:
        ui.typeCombo->setCurrentIndex(kTypeLinear);
        ui.linearAngleSpin->setValue(qRound(effective.angle()));
        ui.spreadCombo->setCurrentIndex(comboIndexFromSpread(effective.spread()));
        if (effective.stops().size() >= 2)
            m_stops = effective.stops();
        m_selectedStopIndex = m_stops.isEmpty() ? -1 : 0;
        break;
    case SurfaceFill::Type::MeshGradient:
        ui.typeCombo->setCurrentIndex(kTypeMesh);
        if (effective.meshPoints().size() >= 2)
            m_meshPoints = effective.meshPoints();
        m_selectedMeshIndex = m_meshPoints.isEmpty() ? -1 : 0;
        break;
    case SurfaceFill::Type::RadialGradient:
        ui.typeCombo->setCurrentIndex(kTypeRadial);
        ui.centerXSpin->setValue(qRound(effective.center().x() * 100.0));
        ui.centerYSpin->setValue(qRound(effective.center().y() * 100.0));
        ui.radiusSpin->setValue(qRound(effective.radius() * 100.0));
        ui.spreadCombo->setCurrentIndex(comboIndexFromSpread(effective.spread()));
        if (effective.stops().size() >= 2)
            m_stops = effective.stops();
        m_selectedStopIndex = m_stops.isEmpty() ? -1 : 0;
        break;
    case SurfaceFill::Type::ConicalGradient:
        ui.typeCombo->setCurrentIndex(kTypeConical);
        ui.centerXSpin->setValue(qRound(effective.center().x() * 100.0));
        ui.centerYSpin->setValue(qRound(effective.center().y() * 100.0));
        ui.angleSpin->setValue(qRound(effective.angle()));
        if (effective.stops().size() >= 2)
            m_stops = effective.stops();
        m_selectedStopIndex = m_stops.isEmpty() ? -1 : 0;
        break;
    case SurfaceFill::Type::AuroraGradient:
        ui.typeCombo->setCurrentIndex(kTypeAurora);
        if (effective.auroraBaseColor().isValid())
            m_auroraBaseColor = effective.auroraBaseColor();
        if (!effective.auroraRibbons().isEmpty())
            m_auroraRibbons = effective.auroraRibbons();
        m_selectedAuroraIndex = m_auroraRibbons.isEmpty() ? -1 : 0;
        break;
    case SurfaceFill::Type::Image:
        ui.typeCombo->setCurrentIndex(kTypeImage);
        ui.imagePathEdit->setText(effective.imageSource());
        ui.imageFillModeCombo->setCurrentIndex(static_cast<int>(effective.imageFillMode()));
        ui.marginLeftSpin->setValue(effective.ninePatchMargins().left());
        ui.marginTopSpin->setValue(effective.ninePatchMargins().top());
        ui.marginRightSpin->setValue(effective.ninePatchMargins().right());
        ui.marginBottomSpin->setValue(effective.ninePatchMargins().bottom());
        break;
    }

    const int grainPercent = qBound(0, qRound(effective.grainStrength() * 100.0), 100);
    ui.grainSlider->setValue(grainPercent);
    ui.grainValueLabel->setText(QStringLiteral("%1%").arg(grainPercent));

    const int opacityPercent = qBound(0, qRound(effective.opacity() * 100.0), 100);
    ui.opacitySlider->setValue(opacityPercent);
    ui.opacityValueLabel->setText(QStringLiteral("%1%").arg(opacityPercent));

    syncModeVisibility();
    rebuildGradientRows();
    refreshSolidButton();
    refreshAuroraBaseButton();
    refreshPreview();
}

void StyleSurfaceFillPopup::rebuildGradientRows() {
    const int typeIndex = ui.typeCombo->currentIndex();
    if (typeIndex == kTypeMesh)
        rebuildMeshPointRows();
    else if (typeIndex == kTypeAurora)
        rebuildAuroraRibbonRows();
    else if (typeIndex == kTypeLinear || typeIndex == kTypeRadial || typeIndex == kTypeConical)
        rebuildRadialStopRows();
}

void StyleSurfaceFillPopup::rebuildMeshPointRows() {
    m_stopSpinBoxes.clear();
    m_meshXSpinBoxes.clear();
    m_meshYSpinBoxes.clear();
    m_auroraXSpinBoxes.clear();
    m_auroraYSpinBoxes.clear();
    m_rowSwatches.clear();
    while (QLayoutItem* item = ui.stopsLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const int count = m_meshPoints.size();
    if (m_selectedMeshIndex >= count)
        m_selectedMeshIndex = count - 1;
    m_meshXSpinBoxes.reserve(count);
    m_meshYSpinBoxes.reserve(count);
    m_rowSwatches.reserve(count);

    for (int index = 0; index < count; ++index) {
        auto* row = new QWidget(ui.stopsContainer);
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(6);

        auto* swatch = new aw::BorderedButton(row);
        swatch->setFixedSize(44, 24);
        swatch->setCornerRadius(4);
        const QColor pointColor = m_meshPoints.at(index).color;
        swatch->setBackgroundNormal(pointColor);
        swatch->setBackgroundHover(pointColor);
        swatch->setBackgroundPressed(pointColor);
        swatch->setToolTip(pointColor.name(QColor::HexArgb));
        connect(swatch, &aw::BorderedButton::clicked, this, [this, index] {
            m_selectedMeshIndex = index;
            refreshSelectionStyles();
            refreshPreview();
            editMeshPointColor(index);
        });
        layout->addWidget(swatch);
        m_rowSwatches.append(swatch);

        auto* xLabel = new QLabel(QStringLiteral("X"), row);
        layout->addWidget(xLabel);

        auto* xSpin = new aw::SpinBox(row);
        xSpin->setRange(0, 100);
        xSpin->setSuffix(QStringLiteral("%"));
        xSpin->setFixedSize(68, 26);
        xSpin->setStepButtonSize(QSize(14, 10));
        xSpin->setStepButtonRightMargin(2);
        xSpin->setStepIconSize(QSize(8, 8));
        xSpin->setIconHint(true);
        xSpin->setValue(qRound(m_meshPoints.at(index).position.x() * 100.0));
        connect(xSpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_meshPoints.size())
                return;
            m_meshPoints[index].position.setX(qBound(0.0, value / 100.0, 1.0));
            m_selectedMeshIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        layout->addWidget(xSpin);
        m_meshXSpinBoxes.append(xSpin);

        auto* yLabel = new QLabel(QStringLiteral("Y"), row);
        layout->addWidget(yLabel);

        auto* ySpin = new aw::SpinBox(row);
        ySpin->setRange(0, 100);
        ySpin->setSuffix(QStringLiteral("%"));
        ySpin->setFixedSize(68, 26);
        ySpin->setStepButtonSize(QSize(14, 10));
        ySpin->setStepButtonRightMargin(2);
        ySpin->setStepIconSize(QSize(8, 8));
        ySpin->setIconHint(true);
        ySpin->setValue(qRound(m_meshPoints.at(index).position.y() * 100.0));
        connect(ySpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_meshPoints.size())
                return;
            m_meshPoints[index].position.setY(qBound(0.0, value / 100.0, 1.0));
            m_selectedMeshIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        layout->addWidget(ySpin);
        m_meshYSpinBoxes.append(ySpin);
        layout->addStretch(1);

        auto* removeButton = new aw::HoverIconButton(row);
        removeButton->setFixedSize(24, 24);
        removeButton->setIcon(QIcon(QStringLiteral(":/styleeditor/icons/close.svg")));
        removeButton->setIconSize(QSize(12, 12));
        removeButton->setIconHint(true);
        removeButton->setEnabled(count > 2);
        removeButton->setToolTip(QStringLiteral("Remove mesh point"));
        connect(removeButton, &aw::HoverIconButton::clicked, this, [this, index] {
            if (m_meshPoints.size() <= 2 || index < 0 || index >= m_meshPoints.size())
                return;
            m_meshPoints.removeAt(index);
            if (m_selectedMeshIndex == index)
                m_selectedMeshIndex = qMin(index, m_meshPoints.size() - 1);
            else if (m_selectedMeshIndex > index)
                --m_selectedMeshIndex;
            rebuildMeshPointRows();
            refreshPreview();
        });
        layout->addWidget(removeButton);

        StyleThemeManager::prepareWidget(row);
        ui.stopsLayout->addWidget(row);
    }
    ui.stopsLayout->addStretch(1);
    refreshSelectionStyles();
}

void StyleSurfaceFillPopup::rebuildAuroraRibbonRows() {
    m_stopSpinBoxes.clear();
    m_meshXSpinBoxes.clear();
    m_meshYSpinBoxes.clear();
    m_auroraXSpinBoxes.clear();
    m_auroraYSpinBoxes.clear();
    m_rowSwatches.clear();
    while (QLayoutItem* item = ui.stopsLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const int count = m_auroraRibbons.size();
    if (m_selectedAuroraIndex >= count)
        m_selectedAuroraIndex = count - 1;
    m_auroraXSpinBoxes.reserve(count);
    m_auroraYSpinBoxes.reserve(count);
    m_rowSwatches.reserve(count);

    const auto makeSpin = [](QWidget* parent, int minVal, int maxVal, const QString& suffix, int width, int value) {
        auto* spin = new aw::SpinBox(parent);
        spin->setRange(minVal, maxVal);
        spin->setSuffix(suffix);
        spin->setFixedSize(width, 26);
        spin->setStepButtonSize(QSize(14, 10));
        spin->setStepButtonRightMargin(2);
        spin->setStepIconSize(QSize(8, 8));
        spin->setIconHint(true);
        spin->setValue(value);
        return spin;
    };

    for (int index = 0; index < count; ++index) {
        const auto& ribbon = m_auroraRibbons.at(index);
        auto* row = new QWidget(ui.stopsContainer);
        auto* outer = new QVBoxLayout(row);
        outer->setContentsMargins(0, 0, 0, 2);
        outer->setSpacing(4);

        auto* topLine = new QHBoxLayout();
        topLine->setContentsMargins(0, 0, 0, 0);
        topLine->setSpacing(6);

        auto* swatch = new aw::BorderedButton(row);
        swatch->setFixedSize(44, 24);
        swatch->setCornerRadius(4);
        swatch->setBackgroundNormal(ribbon.color);
        swatch->setBackgroundHover(ribbon.color);
        swatch->setBackgroundPressed(ribbon.color);
        swatch->setToolTip(ribbon.color.name(QColor::HexArgb));
        connect(swatch, &aw::BorderedButton::clicked, this, [this, index] {
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
            editAuroraRibbonColor(index);
        });
        topLine->addWidget(swatch);
        m_rowSwatches.append(swatch);

        topLine->addWidget(new QLabel(QStringLiteral("X"), row));
        auto* xSpin = makeSpin(row, 0, 100, QStringLiteral("%"), 64, qRound(ribbon.center.x() * 100.0));
        connect(xSpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons[index].center.setX(qBound(0.0, value / 100.0, 1.0));
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        topLine->addWidget(xSpin);
        m_auroraXSpinBoxes.append(xSpin);

        topLine->addWidget(new QLabel(QStringLiteral("Y"), row));
        auto* ySpin = makeSpin(row, 0, 100, QStringLiteral("%"), 64, qRound(ribbon.center.y() * 100.0));
        connect(ySpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons[index].center.setY(qBound(0.0, value / 100.0, 1.0));
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        topLine->addWidget(ySpin);
        m_auroraYSpinBoxes.append(ySpin);

        topLine->addWidget(new QLabel(QStringLiteral("Angle"), row));
        auto* angleSpin = makeSpin(row, -180, 180, QStringLiteral("°"), 68, qRound(ribbon.angle));
        connect(angleSpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons[index].angle = value;
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        topLine->addWidget(angleSpin);
        topLine->addStretch(1);

        auto* removeButton = new aw::HoverIconButton(row);
        removeButton->setFixedSize(24, 24);
        removeButton->setIcon(QIcon(QStringLiteral(":/styleeditor/icons/close.svg")));
        removeButton->setIconSize(QSize(12, 12));
        removeButton->setIconHint(true);
        removeButton->setEnabled(count > 1);
        removeButton->setToolTip(QStringLiteral("Remove aurora ribbon"));
        connect(removeButton, &aw::HoverIconButton::clicked, this, [this, index] {
            if (m_auroraRibbons.size() <= 1 || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons.removeAt(index);
            if (m_selectedAuroraIndex == index)
                m_selectedAuroraIndex = qMin(index, m_auroraRibbons.size() - 1);
            else if (m_selectedAuroraIndex > index)
                --m_selectedAuroraIndex;
            rebuildAuroraRibbonRows();
            refreshPreview();
        });
        topLine->addWidget(removeButton);
        outer->addLayout(topLine);

        auto* bottomLine = new QHBoxLayout();
        bottomLine->setContentsMargins(50, 0, 0, 0);
        bottomLine->setSpacing(6);

        bottomLine->addWidget(new QLabel(QStringLiteral("W"), row));
        auto* rxSpin = makeSpin(row, 5, 200, QStringLiteral("%"), 64, qRound(ribbon.radiusX * 100.0));
        connect(rxSpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons[index].radiusX = qBound(0.05, value / 100.0, 2.0);
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        bottomLine->addWidget(rxSpin);

        bottomLine->addWidget(new QLabel(QStringLiteral("H"), row));
        auto* rySpin = makeSpin(row, 5, 200, QStringLiteral("%"), 64, qRound(ribbon.radiusY * 100.0));
        connect(rySpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_auroraRibbons.size())
                return;
            m_auroraRibbons[index].radiusY = qBound(0.05, value / 100.0, 2.0);
            m_selectedAuroraIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        bottomLine->addWidget(rySpin);
        bottomLine->addStretch(1);
        outer->addLayout(bottomLine);

        StyleThemeManager::prepareWidget(row);
        ui.stopsLayout->addWidget(row);
    }
    ui.stopsLayout->addStretch(1);
    refreshSelectionStyles();
}

void StyleSurfaceFillPopup::rebuildRadialStopRows() {
    m_stopSpinBoxes.clear();
    m_meshXSpinBoxes.clear();
    m_meshYSpinBoxes.clear();
    m_auroraXSpinBoxes.clear();
    m_auroraYSpinBoxes.clear();
    m_rowSwatches.clear();
    while (QLayoutItem* item = ui.stopsLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const int count = m_stops.size();
    if (m_selectedStopIndex >= count)
        m_selectedStopIndex = count - 1;
    m_stopSpinBoxes.reserve(count);
    m_rowSwatches.reserve(count);

    for (int index = 0; index < count; ++index) {
        auto* row = new QWidget(ui.stopsContainer);
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);

        auto* swatch = new aw::BorderedButton(row);
        swatch->setFixedSize(44, 24);
        swatch->setCornerRadius(4);
        const QColor stopColor = m_stops.at(index).second;
        swatch->setBackgroundNormal(stopColor);
        swatch->setBackgroundHover(stopColor);
        swatch->setBackgroundPressed(stopColor);
        swatch->setToolTip(stopColor.name(QColor::HexArgb));
        connect(swatch, &aw::BorderedButton::clicked, this, [this, index] {
            m_selectedStopIndex = index;
            refreshSelectionStyles();
            refreshPreview();
            editStopColor(index);
        });
        layout->addWidget(swatch);
        m_rowSwatches.append(swatch);

        auto* posSpin = new aw::SpinBox(row);
        posSpin->setRange(0, 100);
        posSpin->setSuffix(QStringLiteral("%"));
        posSpin->setFixedSize(72, 26);
        posSpin->setStepButtonSize(QSize(14, 10));
        posSpin->setStepButtonRightMargin(2);
        posSpin->setStepIconSize(QSize(8, 8));
        posSpin->setIconHint(true);
        posSpin->setValue(qRound(m_stops.at(index).first * 100.0));
        connect(posSpin, QOverload<int>::of(&aw::SpinBox::valueChanged), this, [this, index](int value) {
            if (m_updating || index < 0 || index >= m_stops.size())
                return;
            m_stops[index].first = qBound(0.0, value / 100.0, 1.0);
            m_selectedStopIndex = index;
            refreshSelectionStyles();
            refreshPreview();
        });
        layout->addWidget(posSpin);
        m_stopSpinBoxes.append(posSpin);
        layout->addStretch(1);

        auto* removeButton = new aw::HoverIconButton(row);
        removeButton->setFixedSize(24, 24);
        removeButton->setIcon(QIcon(QStringLiteral(":/styleeditor/icons/close.svg")));
        removeButton->setIconSize(QSize(12, 12));
        removeButton->setIconHint(true);
        removeButton->setEnabled(count > 2);
        removeButton->setToolTip(QStringLiteral("Remove color stop"));
        connect(removeButton, &aw::HoverIconButton::clicked, this, [this, index] {
            if (m_stops.size() <= 2 || index < 0 || index >= m_stops.size())
                return;
            m_stops.removeAt(index);
            if (m_selectedStopIndex == index)
                m_selectedStopIndex = qMin(index, m_stops.size() - 1);
            else if (m_selectedStopIndex > index)
                --m_selectedStopIndex;
            rebuildRadialStopRows();
            refreshPreview();
        });
        layout->addWidget(removeButton);

        StyleThemeManager::prepareWidget(row);
        ui.stopsLayout->addWidget(row);
    }
    ui.stopsLayout->addStretch(1);
    refreshSelectionStyles();
}

void StyleSurfaceFillPopup::refreshSelectionStyles() {
    const bool dark = isDarkThemeWidget(this);
    const QColor normalBorder = dark ? QColor(QStringLiteral("#414d64")) : QColor(QStringLiteral("#cbd3df"));
    const QColor selectedBorder = QColor(QStringLiteral("#7180f5"));
    const int typeIndex = ui.typeCombo->currentIndex();
    const int activeIndex = typeIndex == kTypeMesh ? m_selectedMeshIndex
        : (typeIndex == kTypeAurora ? m_selectedAuroraIndex : m_selectedStopIndex);
    for (int i = 0; i < m_rowSwatches.size(); ++i) {
        aw::BorderedButton* swatch = m_rowSwatches.at(i);
        if (!swatch)
            continue;
        const bool selected = (i == activeIndex);
        swatch->setBorderNormal(selected ? selectedBorder : normalBorder);
        swatch->setBorderWidth(selected ? 2.0 : 1.0);
    }
}

void StyleSurfaceFillPopup::sortStopsKeepingSelection(int trackIndex) {
    if (m_stops.size() < 2) {
        m_selectedStopIndex = m_stops.isEmpty() ? -1 : 0;
        return;
    }

    struct IndexedStop {
        QGradientStop stop;
        int originalIndex = 0;
    };
    QVector<IndexedStop> items;
    items.reserve(m_stops.size());
    for (int i = 0; i < m_stops.size(); ++i)
        items.append({m_stops.at(i), i});
    std::stable_sort(items.begin(), items.end(), [](const IndexedStop& left, const IndexedStop& right) {
        return left.stop.first < right.stop.first;
    });

    int newSelected = m_selectedStopIndex;
    for (int i = 0; i < items.size(); ++i) {
        m_stops[i] = items.at(i).stop;
        if (items.at(i).originalIndex == trackIndex)
            newSelected = i;
    }
    m_selectedStopIndex = newSelected;
}

void StyleSurfaceFillPopup::editMeshPointColor(int index) {
    if (index < 0 || index >= m_meshPoints.size())
        return;
    openColorPicker(m_meshPoints.at(index).color, [this, index](const QColor& picked) {
        if (index < 0 || index >= m_meshPoints.size() || !picked.isValid())
            return;
        m_meshPoints[index].color = picked;
        rebuildMeshPointRows();
        refreshPreview();
    });
}

void StyleSurfaceFillPopup::editAuroraRibbonColor(int index) {
    if (index < 0 || index >= m_auroraRibbons.size())
        return;
    openColorPicker(m_auroraRibbons.at(index).color, [this, index](const QColor& picked) {
        if (index < 0 || index >= m_auroraRibbons.size() || !picked.isValid())
            return;
        m_auroraRibbons[index].color = picked;
        rebuildAuroraRibbonRows();
        refreshPreview();
    });
}

void StyleSurfaceFillPopup::editStopColor(int index) {
    if (index < 0 || index >= m_stops.size())
        return;
    openColorPicker(m_stops.at(index).second, [this, index](const QColor& picked) {
        if (index < 0 || index >= m_stops.size() || !picked.isValid())
            return;
        m_stops[index].second = picked;
        rebuildRadialStopRows();
        refreshPreview();
    });
}

void StyleSurfaceFillPopup::refreshSolidButton() {
    ui.solidColorButton->setBackgroundNormal(m_solidColor);
    ui.solidColorButton->setBackgroundHover(m_solidColor);
    ui.solidColorButton->setBackgroundPressed(m_solidColor);
    ui.solidColorButton->setToolTip(m_solidColor.name(QColor::HexArgb));
}

void StyleSurfaceFillPopup::refreshAuroraBaseButton() {
    ui.auroraBaseColorButton->setBackgroundNormal(m_auroraBaseColor);
    ui.auroraBaseColorButton->setBackgroundHover(m_auroraBaseColor);
    ui.auroraBaseColorButton->setBackgroundPressed(m_auroraBaseColor);
    ui.auroraBaseColorButton->setToolTip(m_auroraBaseColor.name(QColor::HexArgb));
}

void StyleSurfaceFillPopup::syncModeVisibility() {
    const int typeIndex = ui.typeCombo->currentIndex();
    const bool isLinear = typeIndex == kTypeLinear;
    const bool isMesh = typeIndex == kTypeMesh;
    const bool isRadial = typeIndex == kTypeRadial;
    const bool isConical = typeIndex == kTypeConical;
    const bool isAurora = typeIndex == kTypeAurora;
    const bool isGradient = isLinear || isMesh || isRadial || isConical || isAurora;

    // Hide inactive controls before showing newly active ones so sibling controls
    // in the same row are never visible simultaneously and never inflate SetMinimumSize.
    if (!isLinear)
        ui.linearControls->hide();
    if (!isRadial) {
        ui.radiusLabel->hide();
        ui.radiusSpin->hide();
    }
    if (!isConical) {
        ui.angleLabel->hide();
        ui.angleSpin->hide();
    }
    if (!isRadial && !isConical)
        ui.radialControls->hide();
    if (!isAurora)
        ui.auroraBaseControls->hide();
    if (!isLinear && !isRadial)
        ui.spreadControls->hide();

    ui.linearControls->setVisible(isLinear);
    ui.radialControls->setVisible(isRadial || isConical);
    ui.radiusLabel->setVisible(isRadial);
    ui.radiusSpin->setVisible(isRadial);
    ui.angleLabel->setVisible(isConical);
    ui.angleSpin->setVisible(isConical);
    ui.auroraBaseControls->setVisible(isAurora);
    ui.spreadControls->setVisible(isLinear || isRadial);
    ui.ninePatchGroup->setVisible(typeIndex == kTypeImage
        && ui.imageFillModeCombo->currentIndex() == static_cast<int>(SurfaceFill::ImageFillMode::NinePatch));

    if (typeIndex == kTypeNone) {
        ui.modeStack->setCurrentWidget(ui.pageNone);
    } else if (typeIndex == kTypeSolid) {
        ui.modeStack->setCurrentWidget(ui.pageSolid);
    } else if (isGradient) {
        ui.modeStack->setCurrentWidget(ui.pageGradient);
        if (isMesh) {
            ui.stopsLabel->setText(QStringLiteral("Mesh points"));
            ui.addStopButton->setText(QStringLiteral("Add point"));
        } else if (isAurora) {
            ui.stopsLabel->setText(QStringLiteral("Aurora ribbons"));
            ui.addStopButton->setText(QStringLiteral("Add ribbon"));
        } else {
            ui.stopsLabel->setText(QStringLiteral("Color stops"));
            ui.addStopButton->setText(QStringLiteral("Add stop"));
        }
    } else {
        ui.modeStack->setCurrentWidget(ui.pageImage);
    }

    if (isLinear) {
        ui.hintLabel->setText(QStringLiteral("Click the preview axis to add a stop, drag stops to adjust, or double-click a stop to change its color."));
    } else if (isMesh) {
        ui.hintLabel->setText(QStringLiteral("Click anywhere on the preview to add a mesh point, drag points freely, or double-click a point to change its color."));
    } else if (isRadial) {
        ui.hintLabel->setText(QStringLiteral("Drag or click on the preview to move the center, or drag the ring handle to adjust radius."));
    } else if (isConical) {
        ui.hintLabel->setText(QStringLiteral("Drag or click on the preview to move the center, or drag the angle handle to rotate."));
    } else if (isAurora) {
        ui.hintLabel->setText(QStringLiteral("Click on the preview to add an aurora ribbon, drag handles to reposition, or double-click to edit color."));
    } else {
        ui.hintLabel->setText(QStringLiteral("Configure a solid color, gradient, or image fill."));
    }

    ui.grainRow->setVisible(typeIndex != kTypeNone);
    ui.opacityRow->setVisible(typeIndex != kTypeNone);
    ui.clearButton->setEnabled(typeIndex != kTypeNone);
}

SurfaceFill StyleSurfaceFillPopup::buildFill(bool resolveImageForPreview) const {
    const qreal opacity = ui.opacitySlider->value() / 100.0;
    const qreal grain = ui.grainSlider->value() / 100.0;
    const auto withGrain = [&](SurfaceFill fill) -> SurfaceFill {
        if (grain > 1e-4 && !fill.isEmpty())
            fill.setGrainStrength(grain);
        return fill;
    };

    const int typeIndex = ui.typeCombo->currentIndex();
    const QGradient::Spread spread = spreadFromComboIndex(ui.spreadCombo->currentIndex());
    if (typeIndex == kTypeSolid)
        return withGrain(SurfaceFill::solid(m_solidColor, opacity));
    if (typeIndex == kTypeLinear)
        return withGrain(SurfaceFill::linearGradient(ui.linearAngleSpin->value(), m_stops, opacity, spread));
    if (typeIndex == kTypeMesh)
        return withGrain(SurfaceFill::meshGradient(m_meshPoints, opacity));
    if (typeIndex == kTypeRadial) {
        return withGrain(SurfaceFill::radialGradient(m_stops,
                                                     QPointF(ui.centerXSpin->value() / 100.0, ui.centerYSpin->value() / 100.0),
                                                     ui.radiusSpin->value() / 100.0, opacity, spread));
    }
    if (typeIndex == kTypeConical) {
        return withGrain(SurfaceFill::conicalGradient(m_stops,
                                                      QPointF(ui.centerXSpin->value() / 100.0, ui.centerYSpin->value() / 100.0),
                                                      ui.angleSpin->value(), opacity));
    }
    if (typeIndex == kTypeAurora)
        return withGrain(SurfaceFill::auroraGradient(m_auroraBaseColor, m_auroraRibbons, opacity));
    if (typeIndex == kTypeImage) {
        const QString source = ui.imagePathEdit->text().trimmed();
        if (source.isEmpty())
            return SurfaceFill::none();
        const auto mode = static_cast<SurfaceFill::ImageFillMode>(qBound(0, ui.imageFillModeCombo->currentIndex(), 3));
        const QMargins margins(ui.marginLeftSpin->value(), ui.marginTopSpin->value(),
                               ui.marginRightSpin->value(), ui.marginBottomSpin->value());
        SurfaceFill fill = SurfaceFill::fromImage(source, mode, margins, opacity);
        if (resolveImageForPreview) {
            const QString resolved = StyleResourceUtils::resolve(m_resources, m_resourceEntries, source);
            if (!resolved.isEmpty())
                fill = fill.withResolvedImageFile(resolved);
        }
        return withGrain(fill);
    }
    return SurfaceFill::none();
}

void StyleSurfaceFillPopup::refreshPreview() {
    if (m_previewCanvas) {
        const int typeIndex = ui.typeCombo->currentIndex();
        const int selectedIndex = typeIndex == kTypeMesh ? m_selectedMeshIndex
            : (typeIndex == kTypeAurora ? m_selectedAuroraIndex : m_selectedStopIndex);
        m_previewCanvas->setFill(buildFill(true), m_stops, m_meshPoints, m_auroraRibbons, selectedIndex);
    }
}

void StyleSurfaceFillPopup::openColorPicker(const QColor& initial, std::function<void(const QColor&)> onAccepted) {
    if (m_colorPopup)
        return;
    auto* popup = new ColorPickerDialog(initial, this);
    m_colorPopup = popup;
    connect(popup, &ColorPickerDialog::colorAccepted, this, [callback = std::move(onAccepted)](const QColor& picked) {
        if (callback)
            callback(picked);
    });
    popup->showDialog();
}

void StyleSurfaceFillPopup::on_solidColorButton_clicked() {
    openColorPicker(m_solidColor, [this](const QColor& picked) {
        if (!picked.isValid())
            return;
        m_solidColor = picked;
        refreshSolidButton();
        refreshPreview();
    });
}

void StyleSurfaceFillPopup::on_auroraBaseColorButton_clicked() {
    openColorPicker(m_auroraBaseColor, [this](const QColor& picked) {
        if (!picked.isValid())
            return;
        m_auroraBaseColor = picked;
        refreshAuroraBaseButton();
        refreshPreview();
    });
}

void StyleSurfaceFillPopup::on_linearAngleSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_centerXSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_centerYSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_radiusSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_angleSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_spreadCombo_currentIndexChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_addStopButton_clicked() {
    if (ui.typeCombo->currentIndex() == kTypeMesh) {
        const QPointF pos = nextAvailableMeshPosition(m_meshPoints);
        const QColor color = SurfaceFillPainter::sampleMeshColor(m_meshPoints, pos);
        m_meshPoints.append({pos, color});
        m_selectedMeshIndex = m_meshPoints.size() - 1;
        rebuildMeshPointRows();
        refreshPreview();
        return;
    }
    if (ui.typeCombo->currentIndex() == kTypeAurora) {
        SurfaceFill::AuroraRibbon ribbon;
        const int count = m_auroraRibbons.size();
        ribbon.center = QPointF(qBound(0.15, 0.35 + (count % 3) * 0.16, 0.85),
                                qBound(0.2, 0.4 + ((count / 3) % 2) * 0.2, 0.8));
        ribbon.radiusX = 0.62;
        ribbon.radiusY = 0.22;
        ribbon.angle = -22.0;
        ribbon.color = QColor(56, 189, 248, 175);
        m_auroraRibbons.append(ribbon);
        m_selectedAuroraIndex = m_auroraRibbons.size() - 1;
        rebuildAuroraRibbonRows();
        refreshPreview();
        return;
    }

    qreal position = 0.5;
    QColor color = QColor(QStringLiteral("#60a5fa"));
    if (m_stops.size() >= 2) {
        const auto& a = m_stops.at(m_stops.size() - 2);
        const auto& b = m_stops.last();
        position = qRound((a.first + b.first) * 50.0) / 100.0;
        color = sampleGradientStops(m_stops, position);
    }
    m_stops.append({position, color});
    sortStopsKeepingSelection(m_stops.size() - 1);
    rebuildRadialStopRows();
    refreshPreview();
}

void StyleSurfaceFillPopup::on_imagePathEdit_textChanged(const QString&) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_chooseResourceButton_clicked() {
    if (m_resourcePopup)
        return;
    auto* popup = new StyleIconResourcePopup(m_resources, ui.imagePathEdit->text().trimmed(), this);
    m_resourcePopup = popup;
    connect(popup, &StyleIconResourcePopup::iconAccepted, this, [this, popup](const QString& selected) {
        m_resources = popup->settings();
        QString error;
        m_resourceEntries = StyleResourceUtils::scanAll(m_resources, error);
        ui.imagePathEdit->setText(selected);
        refreshPreview();
    });
    popup->showDialog();
}

void StyleSurfaceFillPopup::on_browseFileButton_clicked() {
    const QString current = ui.imagePathEdit->text().trimmed();
    const QString initialDir = !current.isEmpty() && QFileInfo::exists(current)
        ? QFileInfo(current).absolutePath()
        : (!m_resources.projectDirectory.isEmpty()
               ? m_resources.projectDirectory
               : QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Choose background image"),
        initialDir,
        QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.webp *.gif *.svg);;All files (*.*)"));
    if (path.isEmpty() || !QImageReader(path).canRead())
        return;
    const QString normalized = !m_resources.projectDirectory.isEmpty()
        ? StyleResourceUtils::relativePath(m_resources.projectDirectory, path)
        : path;
    ui.imagePathEdit->setText(normalized.isEmpty() ? path : normalized);
    refreshPreview();
}

void StyleSurfaceFillPopup::on_imageFillModeCombo_currentIndexChanged(int) {
    if (m_updating)
        return;
    syncModeVisibility();
    refreshPreview();
}

void StyleSurfaceFillPopup::on_marginLeftSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_marginTopSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_marginRightSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_marginBottomSpin_valueChanged(int) {
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_grainSlider_valueChanged(int value) {
    ui.grainValueLabel->setText(QStringLiteral("%1%").arg(value));
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_opacitySlider_valueChanged(int value) {
    ui.opacityValueLabel->setText(QStringLiteral("%1%").arg(value));
    if (!m_updating)
        refreshPreview();
}

void StyleSurfaceFillPopup::on_clearButton_clicked() {
    ui.typeCombo->setCurrentIndex(0);
}

void StyleSurfaceFillPopup::on_cancelButton_clicked() {
    finish(0);
}

void StyleSurfaceFillPopup::on_acceptButton_clicked() {
    m_acceptedCss = buildFill(false).toCssString();
    finish(1);
}

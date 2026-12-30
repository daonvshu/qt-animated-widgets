#pragma once

#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/surfacefilltransition.h"

#include <QColor>
#include <QPainterPath>
#include <QRectF>
#include <QString>

#include <array>
#include <functional>

class QPainter;
class QWidget;

namespace animatedwidgets {

class InputSurfaceFillState final {
public:
    enum class State {
        Normal,
        Hover,
        Focus,
        Error,
        Disabled
    };

    explicit InputSurfaceFillState(QWidget* owner, std::function<void()> onUpdated = {});

    QString css(State state) const;
    QColor color(State state) const;
    SurfaceFill fill(State state) const;

    bool setCss(State state, const QString& css);
    bool setColor(State state, const QColor& color);
    bool setFill(State state, const SurfaceFill& fill);

    void setAnimationDuration(int duration);
    void setEasingCurve(QEasingCurve::Type curve);
    SurfaceFill resolve(bool enabled, bool hasError, bool focused, bool hovered) const;
    void refresh(bool enabled, bool hasError, bool focused, bool hovered, bool immediate = false);
    void setTargetFill(const SurfaceFill& fill, bool immediate = false);
    void paint(QPainter& painter, const QRectF& rect, qreal cornerRadius);
    void paint(QPainter& painter, const QPainterPath& shapePath, const QRectF& bounds);

    QColor currentSolidColor() const;
    bool isOpaqueSolid() const;

private:
    static constexpr std::size_t indexOf(State state) {
        return static_cast<std::size_t>(state);
    }

    QWidget* m_owner = nullptr;
    SurfaceFillTransition m_transition;
    std::array<SurfaceFill, 5> m_fills;
};

} // namespace animatedwidgets

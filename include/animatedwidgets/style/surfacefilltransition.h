#pragma once

#include "animatedwidgets/style/surfacefill.h"

#include <QEasingCurve>
#include <QObject>
#include <QPainterPath>
#include <QRectF>
#include <QScopedPointer>
#include <QSizeF>

class QPainter;

namespace animatedwidgets {

class SurfaceFillTransition final : public QObject {
    Q_OBJECT

public:
    explicit SurfaceFillTransition(QObject* parent = nullptr);
    ~SurfaceFillTransition() override;

    int duration() const;
    void setDuration(int duration);
    QEasingCurve easingCurve() const;
    void setEasingCurve(const QEasingCurve& easingCurve);

    void setTarget(const SurfaceFill& target, bool immediate = false,
                   const QSizeF& snapshotSize = QSizeF(), qreal devicePixelRatio = 1.0);
    SurfaceFill target() const;
    SurfaceFill currentFill() const;
    qreal progress() const;
    bool isActive() const;
    bool isRunning() const;

    void paint(QPainter& painter, const QRectF& rect, qreal cornerRadius = 0.0, bool circle = false);
    void paint(QPainter& painter, const QPainterPath& shapePath, const QRectF& bounds);

signals:
    void updated();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

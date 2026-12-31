#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopedPointer>
#include <QEasingCurve>
#include <QSlider>

class QPainter;
class QStyleOptionSlider;

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

class Slider : public QSlider {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool animationEnabled READ animationEnabled WRITE setAnimationEnabled)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type animationEasingCurve READ animationEasingCurve WRITE setAnimationEasingCurve)

public:
    explicit Slider(QWidget* parent = nullptr);
    explicit Slider(Qt::Orientation orientation, QWidget* parent = nullptr);
    ~Slider() override;

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;
    void resetThemeOverrides();
    void clearAnimationDurationOverride();

    bool animationEnabled() const;
    void setAnimationEnabled(bool enabled);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type animationEasingCurve() const;
    void setAnimationEasingCurve(QEasingCurve::Type type);

protected:
    void paintEvent(QPaintEvent* event) override;
    virtual void drawSlider(QPainter& painter, const QStyleOptionSlider& option);
    virtual void drawTicks(QPainter& painter, const QStyleOptionSlider& option);
    double animatedPosition() const;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void initializeAnimation();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using Slider = animatedwidgets::Slider;
#endif

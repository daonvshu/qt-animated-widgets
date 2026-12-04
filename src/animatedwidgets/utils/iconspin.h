#pragma once

#include <QScopedPointer>

class QWidget;

namespace animatedwidgets {

class IconSpin final {
public:
    IconSpin();
    ~IconSpin();

    bool isEnabled() const;
    void setEnabled(QWidget& widget, bool enabled, bool iconVisible);
    void setIconVisible(bool visible);
    double speed() const;
    void setSpeed(double revolutionsPerSecond);
    double angle(double initialAngle) const;

private:
    class Driver;
    QScopedPointer<Driver> m_driver;
    double m_speed = 1.0;
};

} // namespace animatedwidgets

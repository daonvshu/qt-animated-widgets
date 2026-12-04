#include "animatedwidgets/utils/iconspin.h"

#include <QElapsedTimer>
#include <QEvent>
#include <QPointer>
#include <QVariantAnimation>
#include <QWidget>

#include <cmath>

namespace animatedwidgets {

class IconSpin::Driver final : public QObject {
public:
    explicit Driver(QWidget& widget)
        : m_widget(&widget)
    {
        m_animation.setDuration(1000);
        m_animation.setLoopCount(-1);
        m_animation.setStartValue(0.0);
        m_animation.setEndValue(360.0);
        connect(&m_animation, &QVariantAnimation::valueChanged, &widget, [&widget] { widget.update(); });
        connect(&widget, &QObject::destroyed, this, [this] { m_animation.stop(); });
        widget.installEventFilter(this);
    }

    QWidget* widget() const {
        return m_widget.data();
    }

    void setIconVisible(bool visible) {
        if (m_iconVisible == visible)
            return;
        m_iconVisible = visible;
        updateRunningState();
    }

    double angle() const {
        if (m_animation.state() != QAbstractAnimation::Running)
            return 0.0;
        const double elapsedSeconds = double(m_elapsed.nsecsElapsed()) / 1e9;
        const double turns = std::fmod(elapsedSeconds, 1.0 / m_speed) * m_speed;
        return std::fmod(m_phase + turns * 360.0, 360.0);
    }

    void setSpeed(double speed) {
        if (m_speed == speed)
            return;
        m_phase = angle();
        m_elapsed.start();
        m_speed = speed;
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == m_widget) {
            if (event->type() == QEvent::Show)
                updateRunningState();
            else if (event->type() == QEvent::Hide)
                m_animation.stop();
        }
        return false;
    }

private:
    void updateRunningState() {
        if (m_iconVisible && m_widget && m_widget->isVisible()) {
            if (m_animation.state() != QAbstractAnimation::Running) {
                m_phase = 0.0;
                m_elapsed.start();
                m_animation.start();
            }
        } else {
            m_animation.stop();
        }
    }

    QPointer<QWidget> m_widget;
    QVariantAnimation m_animation;
    QElapsedTimer m_elapsed;
    double m_phase = 0.0;
    double m_speed = 1.0;
    bool m_iconVisible = false;
};

IconSpin::IconSpin() = default;
IconSpin::~IconSpin() = default;

bool IconSpin::isEnabled() const {
    return !m_driver.isNull();
}

void IconSpin::setEnabled(QWidget& widget, bool enabled, bool iconVisible) {
    if (!enabled) {
        if (m_driver) {
            m_driver.reset();
            widget.update();
        }
        return;
    }

    if (!m_driver || m_driver->widget() != &widget)
        m_driver.reset(new Driver(widget));
    m_driver->setSpeed(m_speed);
    m_driver->setIconVisible(iconVisible);
    widget.update();
}

void IconSpin::setIconVisible(bool visible) {
    if (m_driver)
        m_driver->setIconVisible(visible);
}

double IconSpin::speed() const {
    return m_speed;
}

void IconSpin::setSpeed(double revolutionsPerSecond) {
    if (!std::isfinite(revolutionsPerSecond) || revolutionsPerSecond <= 0.0 || m_speed == revolutionsPerSecond)
        return;
    m_speed = revolutionsPerSecond;
    if (m_driver)
        m_driver->setSpeed(m_speed);
}

double IconSpin::angle(double initialAngle) const {
    return initialAngle + (m_driver ? m_driver->angle() : 0.0);
}

} // namespace animatedwidgets

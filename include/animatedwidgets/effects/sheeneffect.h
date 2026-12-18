#pragma once

#include "animatedwidgets/effects/visualeffect.h"

#include <QColor>
#include <QMetaType>
#include <QScopedPointer>

namespace animatedwidgets {

class SheenEffect final : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(animatedwidgets::SheenEffect::Trigger trigger READ trigger WRITE setTrigger NOTIFY changed)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(qreal angle READ angle WRITE setAngle NOTIFY changed)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY changed)
    Q_PROPERTY(int duration READ duration WRITE setDuration NOTIFY changed)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY changed)

public:
    enum class Trigger {
        Manual,
        OnHover,
        Loop,
    };
    Q_ENUM(Trigger)

    explicit SheenEffect(QObject* parent = nullptr);
    ~SheenEffect() override;

    static QString staticEffectId();
    static Trigger defaultTrigger();
    static QColor defaultColor();
    static qreal defaultAngle();
    static qreal defaultWidth();
    static int defaultDuration();
    static int defaultInterval();

    QString effectId() const override;
    RenderPasses renderPasses() const override;
    bool wantsHoverEvents() const override;
    bool isActive() const override;

    Trigger trigger() const;
    void setTrigger(Trigger trigger);
    QColor color() const;
    void setColor(const QColor& color);
    qreal angle() const;
    void setAngle(qreal degrees);
    qreal width() const;
    void setWidth(qreal normalizedWidth);
    int duration() const;
    void setDuration(int milliseconds);
    int interval() const;
    void setInterval(int milliseconds);

    qreal progress() const;
    bool isRunning() const;
    void setProgress(qreal progress);

    void attachHost(QWidget* host) override;
    void detachHost(QWidget* host) override;
    void handleHostEvent(QWidget* host, QEvent* event) override;
    void paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const override;

public slots:
    void play();
    void stop();

protected:
    void onEnabledChanged(bool enabled) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::SheenEffect::Trigger)

#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"

#include <QFlags>
#include <QObject>
#include <QScopedPointer>
#include <QString>

class QEvent;
class QPainter;
class QWidget;

namespace animatedwidgets {

class VisualEffect : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(int zOrder READ zOrder WRITE setZOrder NOTIFY changed)

public:
    enum class RenderPass : unsigned int {
        None = 0,
        BehindSurface = 1u << 0,
        Backdrop = 1u << 1,
        FillOverlay = 1u << 2,
        InnerOverlay = 1u << 3,
        Border = 1u << 4,
        Foreground = 1u << 5,
    };
    Q_ENUM(RenderPass)
    Q_DECLARE_FLAGS(RenderPasses, RenderPass)
    Q_FLAG(RenderPasses)

    explicit VisualEffect(QObject* parent = nullptr);
    ~VisualEffect() override;

    virtual QString effectId() const = 0;
    virtual RenderPasses renderPasses() const = 0;
    virtual bool wantsHoverEvents() const;

    bool isEnabled() const;
    void setEnabled(bool enabled);
    virtual bool isActive() const;

    int zOrder() const;
    void setZOrder(int order);

    QWidget* hostWidget() const;
    virtual void attachHost(QWidget* host);
    virtual void detachHost(QWidget* host);
    virtual void handleHostEvent(QWidget* host, QEvent* event);

    virtual void paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const = 0;

signals:
    void changed();
    void updated();

protected:
    virtual void onEnabledChanged(bool enabled);
    void notifyPropertyChanged();
    void requestRepaint();

private:
    struct Private;
    QScopedPointer<Private> d;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(VisualEffect::RenderPasses)

} // namespace animatedwidgets

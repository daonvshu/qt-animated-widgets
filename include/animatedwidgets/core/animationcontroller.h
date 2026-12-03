#pragma once

#include "animationspec.h"

#include <QScopedPointer>
#include <QByteArray>
#include <QObject>
#include <QVariant>

class QPropertyAnimation;

namespace animatedwidgets {

class AnimationController final : public QObject {
    Q_OBJECT

public:
    explicit AnimationController(QObject* parent = nullptr);
    ~AnimationController() override;

    AnimationSpec spec() const;
    void setSpec(const AnimationSpec& spec);

    void animate(QObject* target, const QByteArray& property, const QVariant& endValue, const QVariant& startValue = QVariant());
    void stop();
    bool isRunning() const;

signals:
    void finished();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

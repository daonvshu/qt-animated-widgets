#pragma once

#include <QScopedPointer>
#include <QEasingCurve>
#include <QObject>
#include <QVariant>

#include <functional>

namespace animatedwidgets {

class ValueTransition final : public QObject {
    Q_OBJECT

public:
    using Interpolator = std::function<QVariant(const QVariant&, const QVariant&, qreal)>;

    explicit ValueTransition(QObject* parent = nullptr);
    ~ValueTransition() override;

    int duration() const;
    void setDuration(int duration);
    QEasingCurve easingCurve() const;
    void setEasingCurve(const QEasingCurve& easingCurve);
    void setInterpolator(Interpolator interpolator);

    QVariant current() const;
    QVariant target() const;
    bool isRunning() const;

    void setTarget(const QVariant& target, bool immediate = false);

signals:
    void valueChanged();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/popups/popupanimation.h"

#include <QScopedPointer>
#include <QPoint>

namespace animatedwidgets {

class FadeSlidePopupAnimation final : public PopupAnimation {
    Q_OBJECT

public:
    explicit FadeSlidePopupAnimation(QObject* parent = nullptr);
    ~FadeSlidePopupAnimation() override;

    QRect startGeometry(const QWidget* popup, Qt::Edge edge, const QRect& target) const override;
    void prepareShow(QWidget* popup, Qt::Edge edge, const QRect& target) override;
    void show(QWidget* popup, Qt::Edge edge, const QRect& target, std::function<void()> finished) override;
    void hide(QWidget* popup, Qt::Edge edge, std::function<void()> finished) override;
    void stop() override;

    int duration() const;
    void setDuration(int duration);
    int slideDistance() const;
    void setSlideDistance(int distance);

private:
    static QPoint slideOffset(Qt::Edge edge, int distance);

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

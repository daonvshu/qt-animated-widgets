#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>
#include <QCheckBox>
#include <QColor>
#include <QIcon>

class QPainter;

namespace animatedwidgets {

class Switch : public QCheckBox {
    Q_OBJECT
    Q_PROPERTY(QColor uncheckedTrackColor READ uncheckedTrackColor WRITE setUncheckedTrackColor)
    Q_PROPERTY(QColor checkedTrackColor READ checkedTrackColor WRITE setCheckedTrackColor)
    Q_PROPERTY(QColor disabledTrackColor READ disabledTrackColor WRITE setDisabledTrackColor)
    Q_PROPERTY(QColor uncheckedThumbColor READ uncheckedThumbColor WRITE setUncheckedThumbColor)
    Q_PROPERTY(QColor checkedThumbColor READ checkedThumbColor WRITE setCheckedThumbColor)
    Q_PROPERTY(QColor disabledThumbColor READ disabledThumbColor WRITE setDisabledThumbColor)
    Q_PROPERTY(QSize trackSize READ trackSize WRITE setTrackSize)
    Q_PROPERTY(int thumbMargin READ thumbMargin WRITE setThumbMargin)
    Q_PROPERTY(int handleRadius READ handleRadius WRITE setHandleRadius)
    Q_PROPERTY(QIcon handleIcon READ handleIcon WRITE setHandleIcon)
    Q_PROPERTY(bool handleIconVisible READ handleIconVisible WRITE setHandleIconVisible)
    Q_PROPERTY(double handleIconRotation READ handleIconRotation WRITE setHandleIconRotation)
    Q_PROPERTY(bool handleIconRotating READ handleIconRotating WRITE setHandleIconRotating)
    Q_PROPERTY(double handleIconRotationSpeed READ handleIconRotationSpeed WRITE setHandleIconRotationSpeed)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(int textSpacing READ textSpacing WRITE setTextSpacing)
    Q_PROPERTY(Qt::Alignment contentAlignment READ contentAlignment WRITE setContentAlignment)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)

public:
    explicit Switch(QWidget* parent = nullptr);
    ~Switch() override;

    QColor uncheckedTrackColor() const;
    void setUncheckedTrackColor(const QColor& color);
    QColor checkedTrackColor() const;
    void setCheckedTrackColor(const QColor& color);
    QColor disabledTrackColor() const;
    void setDisabledTrackColor(const QColor& color);
    QColor uncheckedThumbColor() const;
    void setUncheckedThumbColor(const QColor& color);
    QColor checkedThumbColor() const;
    void setCheckedThumbColor(const QColor& color);
    QColor disabledThumbColor() const;
    void setDisabledThumbColor(const QColor& color);
    QSize trackSize() const;
    void setTrackSize(const QSize& size);
    int thumbMargin() const;
    void setThumbMargin(int margin);
    int handleRadius() const;
    void setHandleRadius(int radius);
    QIcon handleIcon() const;
    void setHandleIcon(const QIcon& icon);
    bool handleIconVisible() const;
    void setHandleIconVisible(bool visible);
    double handleIconRotation() const;
    void setHandleIconRotation(double degrees);
    bool handleIconRotating() const;
    void setHandleIconRotating(bool rotating);
    double handleIconRotationSpeed() const;
    void setHandleIconRotationSpeed(double revolutionsPerSecond);
    bool iconHint() const;
    void setIconHint(bool enabled);
    int textSpacing() const;
    void setTextSpacing(int spacing);
    Qt::Alignment contentAlignment() const;
    void setContentAlignment(Qt::Alignment alignment);
    int animationDuration() const;
    void setAnimationDuration(int duration);

    QSize sizeHint() const override;

protected:
    bool hitButton(const QPoint& pos) const override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawTrack(QPainter& painter, const QRectF& trackRect);
    virtual void drawHandle(QPainter& painter, const QRectF& handleRect);
    virtual void drawText(QPainter& painter, const QRectF& textRect);
    virtual void drawFocusFrame(QPainter& painter, const QRectF& trackRect);
    QColor animatedTrackColor() const;
    QColor animatedThumbColor() const;
    qreal animatedPosition() const;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void checkStateSet() override;
    void nextCheckState() override;

private:
    void updateTargets(bool immediate = false);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using Switch = animatedwidgets::Switch;
#endif

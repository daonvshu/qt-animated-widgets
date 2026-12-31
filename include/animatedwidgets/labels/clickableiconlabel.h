#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/buttons/buttonstate.h"
#include "animatedwidgets/labels/labelbase.h"

class QPainter;

namespace animatedwidgets {

class ClickableIconLabel : public LabelBase {
    Q_OBJECT
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(bool iconVisible READ iconVisible WRITE setIconVisible)
    Q_PROPERTY(double iconRotation READ iconRotation WRITE setIconRotation)
    Q_PROPERTY(bool iconRotating READ iconRotating WRITE setIconRotating)
    Q_PROPERTY(double iconRotationSpeed READ iconRotationSpeed WRITE setIconRotationSpeed)
    Q_PROPERTY(int iconSpacing READ iconSpacing WRITE setIconSpacing)
    Q_PROPERTY(IconPlacement iconPlacement READ iconPlacement WRITE setIconPlacement)
    Q_PROPERTY(Qt::Alignment contentAlignment READ contentAlignment WRITE setContentAlignment)
    Q_PROPERTY(int contentHorizontalPadding READ contentHorizontalPadding WRITE setContentHorizontalPadding)
    Q_PROPERTY(int contentVerticalPadding READ contentVerticalPadding WRITE setContentVerticalPadding)
    Q_PROPERTY(QColor contentNormal READ contentNormal WRITE setContentNormal)
    Q_PROPERTY(QColor contentHover READ contentHover WRITE setContentHover)
    Q_PROPERTY(QColor contentPressed READ contentPressed WRITE setContentPressed)
    Q_PROPERTY(QColor contentDisabled READ contentDisabled WRITE setContentDisabled)
    Q_PROPERTY(QColor contentChecked READ contentChecked WRITE setContentChecked)
    Q_PROPERTY(bool underlineOnFocus READ underlineOnFocus WRITE setUnderlineOnFocus)
    Q_PROPERTY(bool animateContentColor READ animateContentColor WRITE setAnimateContentColor)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(int darkerStep READ darkerStep WRITE setDarkerStep)

public:
    enum IconPlacement { BeforeText, AfterText, AboveText, BelowText };
    Q_ENUM(IconPlacement)

    explicit ClickableIconLabel(QWidget* parent = nullptr);
    ~ClickableIconLabel() override;

    bool iconVisible() const;
    void setIconVisible(bool visible);
    double iconRotation() const;
    void setIconRotation(double degrees);
    bool iconRotating() const;
    void setIconRotating(bool rotating);
    double iconRotationSpeed() const;
    void setIconRotationSpeed(double revolutionsPerSecond);

    bool iconHint() const;
    void setIconHint(bool iconHint);
    int iconSpacing() const;
    void setIconSpacing(int iconSpacing);
    IconPlacement iconPlacement() const;
    void setIconPlacement(IconPlacement iconPlacement);
    Qt::Alignment contentAlignment() const;
    void setContentAlignment(Qt::Alignment contentAlignment);
    int contentHorizontalPadding() const;
    void setContentHorizontalPadding(int contentHorizontalPadding);
    int contentVerticalPadding() const;
    void setContentVerticalPadding(int contentVerticalPadding);

    QColor contentNormal() const;
    void setContentNormal(const QColor& color);
    QColor contentHover() const;
    void setContentHover(const QColor& color);
    QColor contentPressed() const;
    void setContentPressed(const QColor& color);
    QColor contentDisabled() const;
    void setContentDisabled(const QColor& color);
    QColor contentChecked() const;
    void setContentChecked(const QColor& color);

    bool underlineOnFocus() const;
    void setUnderlineOnFocus(bool enabled);

    bool animateContentColor() const;
    void setAnimateContentColor(bool enabled);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    int darkerStep() const;
    void setDarkerStep(int step);

    QSize sizeHint() const override;

protected:
    void onLabelStyleChanged() override;
    virtual ButtonState contentState() const;
    void refreshContentColor(bool immediate = false);
    QColor animatedContentColor() const;

    void paintEvent(QPaintEvent* event) override;
    virtual void drawContent(QPainter& painter, const QRectF& contentRect);
    bool event(QEvent* event) override;

private:
    QColor targetContentColor() const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ClickableIconLabel = animatedwidgets::ClickableIconLabel;
#endif

#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/buttons/buttonstate.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/labels/labelbase.h"
#include "animatedwidgets/utils/iconlabelcontent.h"

namespace animatedwidgets {

class ClickableIconLabel : public LabelBase {
    Q_OBJECT
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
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
    virtual ButtonState contentState() const;
    void refreshContentColor(bool immediate = false);

    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;

private:
    QColor targetContentColor() const;

    IconLabelContent m_content;
    QColor m_contentNormal;
    QColor m_contentHover;
    QColor m_contentPressed;
    QColor m_contentDisabled;
    QColor m_contentChecked;
    ValueTransition m_contentTransition;
    bool m_underlineOnFocus = false;
    bool m_animateContentColor = true;
    int m_darkerStep = 15;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ClickableIconLabel = animatedwidgets::ClickableIconLabel;
#endif

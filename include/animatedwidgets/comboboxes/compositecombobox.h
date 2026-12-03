#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/popups/popupmenu.h"

namespace animatedwidgets {

class ComboBox;

class CompositeComboBox : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentText READ currentText WRITE setCurrentText NOTIFY currentTextChanged)
    Q_PROPERTY(bool editable READ isEditable WRITE setEditable)
    Q_PROPERTY(bool popupOnEdit READ popupOnEdit WRITE setPopupOnEdit)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool itemIconHint READ itemIconHint WRITE setItemIconHint)
    Q_PROPERTY(bool arrowIconHint READ arrowIconHint WRITE setArrowIconHint)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)

    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)
    Q_PROPERTY(QColor popupScrollBarHandleNormal READ popupScrollBarHandleNormal WRITE setPopupScrollBarHandleNormal)
    Q_PROPERTY(QColor popupScrollBarHandleHover READ popupScrollBarHandleHover WRITE setPopupScrollBarHandleHover)
    Q_PROPERTY(QColor popupScrollBarHandlePressed READ popupScrollBarHandlePressed WRITE setPopupScrollBarHandlePressed)
    Q_PROPERTY(QColor popupScrollBarHandleDisabled READ popupScrollBarHandleDisabled WRITE setPopupScrollBarHandleDisabled)
    Q_PROPERTY(int popupScrollBarExtent READ popupScrollBarExtent WRITE setPopupScrollBarExtent)
    Q_PROPERTY(int popupScrollBarHandleThickness READ popupScrollBarHandleThickness WRITE setPopupScrollBarHandleThickness)
    Q_PROPERTY(int popupScrollBarMinimumHandleLength READ popupScrollBarMinimumHandleLength WRITE setPopupScrollBarMinimumHandleLength)
    Q_PROPERTY(int popupScrollBarCornerRadius READ popupScrollBarCornerRadius WRITE setPopupScrollBarCornerRadius)
    Q_PROPERTY(int popupScrollBarEndInset READ popupScrollBarEndInset WRITE setPopupScrollBarEndInset)
    Q_PROPERTY(int popupScrollBarAnimationDuration READ popupScrollBarAnimationDuration WRITE setPopupScrollBarAnimationDuration)
    Q_PROPERTY(bool popupScrollBarAutoHideEnabled READ popupScrollBarAutoHideEnabled WRITE setPopupScrollBarAutoHideEnabled)
    Q_PROPERTY(int popupScrollBarAutoHideDelay READ popupScrollBarAutoHideDelay WRITE setPopupScrollBarAutoHideDelay)
    Q_PROPERTY(int popupScrollBarAutoHideAnimationDuration READ popupScrollBarAutoHideAnimationDuration WRITE setPopupScrollBarAutoHideAnimationDuration)
    Q_PROPERTY(double popupScrollBarIdleOpacity READ popupScrollBarIdleOpacity WRITE setPopupScrollBarIdleOpacity)

public:
    explicit CompositeComboBox(QWidget* parent = nullptr);
    ~CompositeComboBox() override;

    ComboBox* editor() const;

    int currentIndex() const;
    void setCurrentIndex(int index);
    QString currentText() const;
    void setCurrentText(const QString& text);
    bool isEditable() const;
    void setEditable(bool editable);
    bool popupOnEdit() const;
    void setPopupOnEdit(bool enabled);
    bool arrowVisible() const;
    void setArrowVisible(bool visible);
    bool iconHint() const;
    void setIconHint(bool enabled);
    bool itemIconHint() const;
    void setItemIconHint(bool enabled);
    bool arrowIconHint() const;
    void setArrowIconHint(bool enabled);
    int contentPadding() const;
    void setContentPadding(int padding);

    ScrollBarStyle popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarStyle& style);

    QColor popupScrollBarHandleNormal() const;
    void setPopupScrollBarHandleNormal(const QColor& value);
    QColor popupScrollBarHandleHover() const;
    void setPopupScrollBarHandleHover(const QColor& value);
    QColor popupScrollBarHandlePressed() const;
    void setPopupScrollBarHandlePressed(const QColor& value);
    QColor popupScrollBarHandleDisabled() const;
    void setPopupScrollBarHandleDisabled(const QColor& value);

    int popupScrollBarExtent() const;
    void setPopupScrollBarExtent(int value);
    int popupScrollBarHandleThickness() const;
    void setPopupScrollBarHandleThickness(int value);
    int popupScrollBarMinimumHandleLength() const;
    void setPopupScrollBarMinimumHandleLength(int value);
    int popupScrollBarCornerRadius() const;
    void setPopupScrollBarCornerRadius(int value);
    int popupScrollBarEndInset() const;
    void setPopupScrollBarEndInset(int value);

    int popupScrollBarAnimationDuration() const;
    void setPopupScrollBarAnimationDuration(int value);

    bool popupScrollBarAutoHideEnabled() const;
    void setPopupScrollBarAutoHideEnabled(bool value);
    int popupScrollBarAutoHideDelay() const;
    void setPopupScrollBarAutoHideDelay(int value);
    int popupScrollBarAutoHideAnimationDuration() const;
    void setPopupScrollBarAutoHideAnimationDuration(int value);
    double popupScrollBarIdleOpacity() const;
    void setPopupScrollBarIdleOpacity(double value);

    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

signals:
    void currentIndexChanged(int index);
    void currentTextChanged(const QString& text);
    void popupAboutToShow(PopupMenu* popup);

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CompositeComboBox = animatedwidgets::CompositeComboBox;
#endif

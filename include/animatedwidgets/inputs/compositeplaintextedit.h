#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"

namespace animatedwidgets {

class PlainTextEdit;

class CompositePlainTextEdit : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(QString plainText READ plainText WRITE setPlainText NOTIFY textChanged)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(bool readOnly READ isReadOnly WRITE setReadOnly)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor)
    Q_PROPERTY(QColor disabledTextColor READ disabledTextColor WRITE setDisabledTextColor)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)

    Q_PROPERTY(QColor scrollBarHandleNormal READ scrollBarHandleNormal WRITE setScrollBarHandleNormal)
    Q_PROPERTY(QColor scrollBarHandleHover READ scrollBarHandleHover WRITE setScrollBarHandleHover)
    Q_PROPERTY(QColor scrollBarHandlePressed READ scrollBarHandlePressed WRITE setScrollBarHandlePressed)
    Q_PROPERTY(QColor scrollBarHandleDisabled READ scrollBarHandleDisabled WRITE setScrollBarHandleDisabled)
    Q_PROPERTY(int scrollBarExtent READ scrollBarExtent WRITE setScrollBarExtent)
    Q_PROPERTY(int scrollBarHandleThickness READ scrollBarHandleThickness WRITE setScrollBarHandleThickness)
    Q_PROPERTY(int scrollBarMinimumHandleLength READ scrollBarMinimumHandleLength WRITE setScrollBarMinimumHandleLength)
    Q_PROPERTY(int scrollBarCornerRadius READ scrollBarCornerRadius WRITE setScrollBarCornerRadius)
    Q_PROPERTY(int scrollBarEndInset READ scrollBarEndInset WRITE setScrollBarEndInset)
    Q_PROPERTY(int scrollBarAnimationDuration READ scrollBarAnimationDuration WRITE setScrollBarAnimationDuration)
    Q_PROPERTY(bool scrollBarAutoHideEnabled READ scrollBarAutoHideEnabled WRITE setScrollBarAutoHideEnabled)
    Q_PROPERTY(int scrollBarAutoHideDelay READ scrollBarAutoHideDelay WRITE setScrollBarAutoHideDelay)
    Q_PROPERTY(int scrollBarAutoHideAnimationDuration READ scrollBarAutoHideAnimationDuration WRITE setScrollBarAutoHideAnimationDuration)
    Q_PROPERTY(double scrollBarIdleOpacity READ scrollBarIdleOpacity WRITE setScrollBarIdleOpacity)

public:
    explicit CompositePlainTextEdit(QWidget* parent = nullptr);
    ~CompositePlainTextEdit() override;

    PlainTextEdit* editor() const;
    QWidget* footerWidget() const;
    void setFooterWidget(QWidget* widget);

    QString plainText() const;
    void setPlainText(const QString& text);
    QString placeholderText() const;
    void setPlaceholderText(const QString& text);
    bool isReadOnly() const;
    void setReadOnly(bool readOnly);

    QColor textColor() const;
    void setTextColor(const QColor& color);
    QColor disabledTextColor() const;
    void setDisabledTextColor(const QColor& color);

    int contentPadding() const;
    void setContentPadding(int padding);

    const ScrollBarStyle& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarStyle& style);

    QColor scrollBarHandleNormal() const;
    void setScrollBarHandleNormal(const QColor& value);
    QColor scrollBarHandleHover() const;
    void setScrollBarHandleHover(const QColor& value);
    QColor scrollBarHandlePressed() const;
    void setScrollBarHandlePressed(const QColor& value);
    QColor scrollBarHandleDisabled() const;
    void setScrollBarHandleDisabled(const QColor& value);

    int scrollBarExtent() const;
    void setScrollBarExtent(int value);
    int scrollBarHandleThickness() const;
    void setScrollBarHandleThickness(int value);
    int scrollBarMinimumHandleLength() const;
    void setScrollBarMinimumHandleLength(int value);
    int scrollBarCornerRadius() const;
    void setScrollBarCornerRadius(int value);
    int scrollBarEndInset() const;
    void setScrollBarEndInset(int value);

    int scrollBarAnimationDuration() const;
    void setScrollBarAnimationDuration(int value);

    bool scrollBarAutoHideEnabled() const;
    void setScrollBarAutoHideEnabled(bool value);
    int scrollBarAutoHideDelay() const;
    void setScrollBarAutoHideDelay(int value);
    int scrollBarAutoHideAnimationDuration() const;
    void setScrollBarAutoHideAnimationDuration(int value);
    double scrollBarIdleOpacity() const;
    void setScrollBarIdleOpacity(double value);

signals:
    void textChanged();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CompositePlainTextEdit = animatedwidgets::CompositePlainTextEdit;
#endif

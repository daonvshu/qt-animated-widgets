#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopedPointer>
#include <QColor>
#include <QEasingCurve>
#include <QProgressBar>

class QPainter;
class QStyleOptionProgressBar;

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

class ProgressBar : public QProgressBar {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool animationEnabled READ animationEnabled WRITE setAnimationEnabled)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type animationEasingCurve READ animationEasingCurve WRITE setAnimationEasingCurve)
    Q_PROPERTY(double realValue READ realValue WRITE setRealValue NOTIFY realValueChanged)
    Q_PROPERTY(int valueDecimals READ valueDecimals WRITE setValueDecimals)
    Q_PROPERTY(QColor trackColor READ trackColor WRITE setTrackColor)
    Q_PROPERTY(QColor progressColor READ progressColor WRITE setProgressColor)
    Q_PROPERTY(QColor border READ border WRITE setBorder)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)

public:
    explicit ProgressBar(QWidget* parent = nullptr);
    ~ProgressBar() override;

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;
    void resetThemeOverrides();
    void clearTrackColorOverride();
    void clearProgressColorOverride();
    void clearBorderOverride();
    void clearTextColorOverride();
    void clearBorderWidthOverride();
    void clearCornerRadiusOverride();
    void clearAnimationDurationOverride();

    bool animationEnabled() const;
    void setAnimationEnabled(bool enabled);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type animationEasingCurve() const;
    void setAnimationEasingCurve(QEasingCurve::Type type);
    double realValue() const;
    void setRealValue(double value);
    int valueDecimals() const;
    void setValueDecimals(int decimals);
    QColor trackColor() const;
    void setTrackColor(const QColor& color);
    QColor progressColor() const;
    void setProgressColor(const QColor& color);
    QColor border() const;
    void setBorder(const QColor& color);
    QColor textColor() const;
    void setTextColor(const QColor& color);
    int borderWidth() const;
    void setBorderWidth(int width);
    int cornerRadius() const;
    void setCornerRadius(int radius);

signals:
    void realValueChanged(double value);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawProgressBar(QPainter& painter, const QStyleOptionProgressBar& option);
    double animatedValue() const;

private:
    void synchronizeRange();
    QString displayText(double displayedValue) const;
    void scheduleStyleUpdate();
    void updateStyleSheet();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ProgressBar = animatedwidgets::ProgressBar;
#endif

#pragma once

#include "animatedwidgets/style/resolvedstylev2.h"

#include <QAbstractButton>
#include <QScopedPointer>

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

class LabelBase : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)

public:
    ~LabelBase() override;
    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;
    void resetThemeOverrides();
    void clearTextColorOverride(StateSet states = {});

protected:
    explicit LabelBase(QWidget* parent);
    void initializeLabelTheme(const QString& type);
    void setLabelTextColor(StateSet states, const QColor& color);
    void setLabelAnimationDuration(int duration);
    bool drawThemeBackground(QPainter& painter) const;
    QColor labelTextColor() const;
    virtual void onLabelStyleChanged();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

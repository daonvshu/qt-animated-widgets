#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"

#include <QScrollBar>

class QAbstractScrollArea;

namespace animatedwidgets {

class MultilineInputAppearance;

class ScrollBar : public QScrollBar {
    Q_OBJECT
    Q_PROPERTY(QColor handleNormal READ handleNormal WRITE setHandleNormal NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QColor handleHover READ handleHover WRITE setHandleHover NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QColor handlePressed READ handlePressed WRITE setHandlePressed NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QColor handleDisabled READ handleDisabled WRITE setHandleDisabled NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int extent READ extent WRITE setExtent NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int handleThickness READ handleThickness WRITE setHandleThickness NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int minimumHandleLength READ minimumHandleLength WRITE setMinimumHandleLength NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int endInset READ endInset WRITE setEndInset NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(bool autoHideEnabled READ isAutoHideEnabled WRITE setAutoHideEnabled NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int autoHideDelay READ autoHideDelay WRITE setAutoHideDelay NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int autoHideAnimationDuration READ autoHideAnimationDuration WRITE setAutoHideAnimationDuration NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(double idleOpacity READ idleOpacity WRITE setIdleOpacity NOTIFY scrollBarStyleChanged)

public:
    explicit ScrollBar(QWidget* parent);
    explicit ScrollBar(Qt::Orientation orientation = Qt::Vertical, QWidget* parent = nullptr);

    const ScrollBarStyle& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarStyle& style);

    QColor handleNormal() const;
    void setHandleNormal(const QColor& color);
    QColor handleHover() const;
    void setHandleHover(const QColor& color);
    QColor handlePressed() const;
    void setHandlePressed(const QColor& color);
    QColor handleDisabled() const;
    void setHandleDisabled(const QColor& color);
    int extent() const;
    void setExtent(int value);
    int handleThickness() const;
    void setHandleThickness(int value);
    int minimumHandleLength() const;
    void setMinimumHandleLength(int value);
    int cornerRadius() const;
    void setCornerRadius(int value);
    int endInset() const;
    void setEndInset(int value);

    int animationDuration() const;
    void setAnimationDuration(int duration);

    bool isAutoHideEnabled() const;
    void setAutoHideEnabled(bool enabled);
    int autoHideDelay() const;
    void setAutoHideDelay(int delay);
    int autoHideAnimationDuration() const;
    void setAutoHideAnimationDuration(int duration);
    double idleOpacity() const;
    void setIdleOpacity(double opacity);

    void setCustomStyleSheet(const QString& styleSheet);

    static void installOn(QAbstractScrollArea& area, Qt::Orientations orientations = Qt::Horizontal | Qt::Vertical);
    static void applyStyle(QScrollBar& bar, const ScrollBarStyle& style);

signals:
    void scrollBarStyleChanged();

protected:
    bool event(QEvent* event) override;

private:
    friend class MultilineInputAppearance;

    static void applyStyleSheet(QScrollBar& bar, const ScrollBarStyle& style);
    void scheduleStyleUpdate();

    template <typename T>
    void setStyleValue(T& field, const T& value) {
        if (field == value)
            return;

        field = value;
        scheduleStyleUpdate();
    }

    ScrollBarStyle m_scrollBarStyle;
    QString m_customStyleSheet;
    QString m_generatedStyleSheet;

    bool m_managedByMultilineInput = false;
    bool m_styleUpdatePending = false;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"

#include <QObject>
#include <QRect>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>

#include <functional>

class QAbstractScrollArea;
class QPoint;
class QWidget;

namespace animatedwidgets {

class ScrollBar;
class ThemeContext;

class OverlayScrollBar : public QObject {
    Q_OBJECT

public:
    using BoundsProvider = std::function<QRect()>;
    using RendererPtr = QSharedPointer<const ScrollBarRenderer>;

    static OverlayScrollBar* installOn(QAbstractScrollArea& area,
                                       Qt::Orientations orientations = Qt::Horizontal | Qt::Vertical,
                                       QWidget* host = nullptr,
                                       BoundsProvider boundsProvider = {});
    static OverlayScrollBar* find(const QAbstractScrollArea& area);

    ~OverlayScrollBar() override;

    Qt::Orientations orientations() const;
    ScrollBar* verticalScrollBar() const;
    ScrollBar* horizontalScrollBar() const;

    void setScrollBarStyle(const ScrollBarAppearance& style);
    void setScrollBarRenderer(const RendererPtr& renderer);
    RendererPtr scrollBarRenderer() const;
    void resetScrollBarRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    void resetThemeOverrides();

    void setCustomStyleSheet(const QString& styleSheet);
    void setBoundsProvider(BoundsProvider boundsProvider);

    void updateGeometry();
    bool containsGlobal(const QPoint& globalPos) const;
    bool isDragging() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    OverlayScrollBar(QAbstractScrollArea& area,
                     Qt::Orientations orientations,
                     QWidget& host,
                     BoundsProvider boundsProvider);

    void enableOrientations(Qt::Orientations orientations);

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using OverlayScrollBar = animatedwidgets::OverlayScrollBar;
#endif

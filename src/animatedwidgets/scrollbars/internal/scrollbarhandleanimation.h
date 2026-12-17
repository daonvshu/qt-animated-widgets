#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"
#include "animatedwidgets/style/surfacefilltransition.h"

#include <QTimer>

class QScrollBar;

namespace animatedwidgets {

class ScrollBarHandleAnimation final : public QObject {
    Q_OBJECT

public:
    static void apply(QScrollBar& bar, const ScrollBarStyle& style, bool useNativeHandle);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit ScrollBarHandleAnimation(QScrollBar& bar);

    void setStyle(const ScrollBarStyle& style, bool enabled);
    void revealHandle();
    void scheduleHandleHide();
    bool canHideHandle() const;

    void paintScrollBar();
    SurfaceFill targetFill(bool hovered) const;

    QScrollBar& m_bar;
    ScrollBarStyle m_style;
    SurfaceFillTransition m_fill;
    ValueTransition m_opacity;
    QTimer m_hideTimer;

    bool m_enabled = false;
};

} // namespace animatedwidgets

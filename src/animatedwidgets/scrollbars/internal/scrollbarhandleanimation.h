#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"
#include "animatedwidgets/style/surfacefilltransition.h"

#include <QPointer>
#include <QSharedPointer>
#include <QTimer>

class QScrollBar;

namespace animatedwidgets {

class ScrollBar;
class SurfacePipeline;

class ScrollBarHandleAnimation final : public QObject {
    Q_OBJECT

public:
    using RendererPtr = QSharedPointer<const ScrollBarRenderer>;

    static void apply(QScrollBar& bar, const ScrollBarAppearance& style, bool useNativeHandle,
                      const RendererPtr& renderer = {}, SurfacePipeline* pipeline = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit ScrollBarHandleAnimation(QScrollBar& bar);

    void setStyle(const ScrollBarAppearance& style, bool enabled, const RendererPtr& renderer, SurfacePipeline* pipeline);
    void revealHandle();
    void scheduleHandleHide();
    bool canHideHandle() const;

    void paintScrollBar();
    SurfaceFill targetFill(bool hovered) const;

    QScrollBar& m_bar;
    QPointer<ScrollBar> m_scrollBar;
    ScrollBarAppearance m_style;
    RendererPtr m_renderer;
    QPointer<SurfacePipeline> m_pipeline;
    SurfaceFillTransition m_fill;
    ValueTransition m_opacity;
    QTimer m_hideTimer;

    bool m_enabled = false;
};

} // namespace animatedwidgets

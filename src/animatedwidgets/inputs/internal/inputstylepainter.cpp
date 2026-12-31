#include "animatedwidgets/inputs/internal/inputstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

InputStylePainter::RendererPtr InputStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<InputRenderer>::create();
    return renderer;
}

InputState InputStylePainter::resolveState(bool enabled, bool hasError, bool focused, bool hovered) {
    if (!enabled)
        return InputState::Disabled;
    if (hasError)
        return InputState::Error;
    if (focused)
        return InputState::Focus;
    if (hovered)
        return InputState::Hover;
    return InputState::Normal;
}

QMarginsF InputStylePainter::contentInsets(const InputLayoutOption& option, const InputRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QMargins InputStylePainter::roundedInsets(const QMarginsF& insets) {
    return QMargins(qCeil(qMax(0.0, insets.left())), qCeil(qMax(0.0, insets.top())),
                    qCeil(qMax(0.0, insets.right())), qCeil(qMax(0.0, insets.bottom())));
}

std::optional<QLineF> InputStylePainter::compositeDividerLine(CompositeDividerSlot slot,
                                                              const CompositeDividerRects& rects) {
    switch (slot) {
        case CompositeDividerSlot::Leading:
        case CompositeDividerSlot::Trailing: {
            if (rects.middleHostRect.height() <= 0.0)
                return std::nullopt;
            qreal x = 0.0;
            if (rects.spacerVisible && rects.spacerRect.width() > 0.0) {
                x = rects.spacerRect.left() + rects.spacerRect.width() / 2.0;
            } else {
                if (rects.slotHostRect.isEmpty() || rects.editorHostRect.isEmpty())
                    return std::nullopt;
                const bool slotOnLeft = (slot == CompositeDividerSlot::Leading) ? rects.leftToRight : !rects.leftToRight;
                x = slotOnLeft
                    ? (rects.slotHostRect.right() + rects.editorHostRect.left()) / 2.0
                    : (rects.editorHostRect.right() + rects.slotHostRect.left()) / 2.0;
            }
            return QLineF(x, rects.middleHostRect.top(), x, rects.middleHostRect.bottom());
        }
        case CompositeDividerSlot::Top:
        case CompositeDividerSlot::Bottom: {
            if (rects.spacerVisible && rects.spacerRect.height() > 0.0) {
                if (rects.spacerRect.width() <= 0.0)
                    return std::nullopt;
                const qreal y = rects.spacerRect.top() + rects.spacerRect.height() / 2.0;
                return QLineF(rects.spacerRect.left(), y, rects.spacerRect.right(), y);
            }
            if (rects.slotHostRect.isEmpty() || rects.middleHostRect.isEmpty())
                return std::nullopt;
            const qreal y = (slot == CompositeDividerSlot::Top)
                ? (rects.slotHostRect.bottom() + rects.middleHostRect.top()) / 2.0
                : (rects.middleHostRect.bottom() + rects.slotHostRect.top()) / 2.0;
            return QLineF(rects.middleHostRect.left(), y, rects.middleHostRect.right(), y);
        }
    }
    return std::nullopt;
}

InputGeometry InputStylePainter::layout(const QPainter& painter, const InputPaintOption& option) {
    const qreal width = (option.surface.drawBorder && option.borderVisible) ? qMax(0.0, qreal(option.borderWidth)) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, option.rect, option.surface.border, width);

    InputGeometry geometry;
    geometry.surface = SurfaceGeometry::fromRect(option.rect, option.cornerRadius, false, width, border.rect);
    geometry.borderPen = border.pen;
    geometry.borderPath = geometry.surface.fillClipPath();
    const QColor dividerColor = option.surface.divider.isValid() ? option.surface.divider : option.surface.border;
    if (width > 0.0 && dividerColor.isValid() && dividerColor.alpha() > 0)
        geometry.dividerPen = QPen(dividerColor, width);
    else
        geometry.dividerPen = Qt::NoPen;
    return geometry;
}

InputGeometry InputStylePainter::drawBeforeContent(QPainter& painter, const InputPaintOption& option,
                                                   const InputRenderer& renderer, const InputPaintResources& resources) {
    if (option.rect.isEmpty())
        return {};

    const InputGeometry geometry = layout(painter, option);
    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto background = [&](QPainter& target) {
        target.save();
        const auto restoreBackground = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawBackground(InputPaintContext(target, option, geometry, resources));
    };
    const auto border = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawBorder(InputPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.surface, background, border);
    return geometry;
}

void InputStylePainter::drawAfterContent(QPainter& painter, const InputPaintOption& option, const InputGeometry& geometry,
                                         const InputRenderer& renderer, const InputPaintResources& resources) {
    if (geometry.surface.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    resources.pipeline.paintAfterContent(painter, geometry.surface);

    const InputPaintContext ctx(painter, option, geometry, resources);
    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

void InputStylePainter::draw(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer,
                             const InputPaintResources& resources) {
    if (option.rect.isEmpty())
        return;

    const InputGeometry geometry = drawBeforeContent(painter, option, renderer, resources);
    if (geometry.surface.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    const InputPaintContext ctx(painter, option, geometry, resources);
    if (!option.dividers.isEmpty() && geometry.dividerPen.style() != Qt::NoPen) {
        painter.save();
        const auto restoreDividers = qScopeGuard([&] { painter.restore(); });
        renderer.drawDividers(ctx);
    }

    resources.pipeline.paintAfterContent(painter, geometry.surface);

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets

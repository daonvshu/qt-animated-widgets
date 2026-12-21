#include "animatedwidgets/comboboxes/internal/comboboxstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QFontMetricsF>
#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

ComboBoxStylePainter::RendererPtr ComboBoxStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<ComboBoxRenderer>::create();
    return renderer;
}

InputState ComboBoxStylePainter::resolveState(bool enabled, bool hasError, bool focused, bool hovered) {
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

QMarginsF ComboBoxStylePainter::contentInsets(const ComboBoxLayoutOption& option, const ComboBoxRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QMargins ComboBoxStylePainter::roundedInsets(const QMarginsF& insets) {
    return QMargins(qCeil(qMax(0.0, insets.left())), qCeil(qMax(0.0, insets.top())),
                    qCeil(qMax(0.0, insets.right())), qCeil(qMax(0.0, insets.bottom())));
}

ComboBoxGeometry ComboBoxStylePainter::layout(const QPainter& painter, const ComboBoxPaintOption& option) {
    const qreal width = (option.surface.drawBorder && option.borderVisible) ? qMax(0.0, qreal(option.borderWidth)) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, option.rect, option.surface.border, width);

    ComboBoxGeometry geometry;
    geometry.surface = SurfaceGeometry::fromRect(option.rect, option.cornerRadius, false, width, border.rect);
    geometry.borderPen = border.pen;
    geometry.borderPath = geometry.surface.fillClipPath();

    const QRectF inner = option.contentRect.adjusted(option.contentInsets.left(), option.contentInsets.top(),
                                                     -option.contentInsets.right(), -option.contentInsets.bottom());
    if (inner.width() <= 0.0 || inner.height() <= 0.0)
        return geometry;

    const bool rightToLeft = option.direction == Qt::RightToLeft;
    if (option.arrowVisible) {
        const qreal arrowX = rightToLeft
            ? inner.left() + option.arrowRightMargin
            : inner.right() - option.arrowRightMargin - option.arrowIconSize.width();
        geometry.arrowRect = QRectF(arrowX, inner.center().y() - option.arrowIconSize.height() / 2.0,
                                    option.arrowIconSize.width(), option.arrowIconSize.height());
    }

    if (option.editable)
        return geometry;

    const qreal arrowSpace = option.arrowVisible ? qreal(option.arrowIconSize.width() + option.arrowRightMargin) : 0.0;
    QRectF textRect = inner.adjusted(option.contentPadding, 0, -option.contentPadding, 0);
    if (rightToLeft)
        textRect.setLeft(textRect.left() + arrowSpace);
    else
        textRect.setRight(textRect.right() - arrowSpace);

    if (textRect.width() <= 0.0 || textRect.height() <= 0.0)
        return geometry;

    geometry.contentClipRect = textRect;
    if (!option.content.icon.isNull()) {
        const QSizeF itemSize = QSizeF(option.iconSize).boundedTo(textRect.size());
        const qreal iconX = rightToLeft ? textRect.right() - itemSize.width() : textRect.left();
        geometry.iconRect = QRectF(QPointF(iconX, textRect.center().y() - itemSize.height() / 2.0), itemSize);
        if (rightToLeft)
            textRect.setRight(iconX - 6.0);
        else
            textRect.setLeft(iconX + itemSize.width() + 6.0);
    }

    if (textRect.width() > 0.0 && textRect.height() > 0.0) {
        geometry.textRect = textRect;
        geometry.displayText = QFontMetricsF(option.font).elidedText(option.content.text, Qt::ElideRight,
                                                                     qMax(qreal(0.0), textRect.width()));
    }
    return geometry;
}

void ComboBoxStylePainter::draw(QPainter& painter, const ComboBoxPaintOption& option, const ComboBoxRenderer& renderer,
                                const ComboBoxPaintResources& resources) {
    if (option.rect.isEmpty())
        return;

    const ComboBoxGeometry geometry = layout(painter, option);
    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto background = [&](QPainter& target) {
        target.save();
        const auto restoreBackground = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawBackground(ComboBoxPaintContext(target, option, geometry, resources));
    };
    const auto border = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawBorder(ComboBoxPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.surface, background, border);

    const ComboBoxPaintContext ctx(painter, option, geometry, resources);
    if (!option.editable && !geometry.contentClipRect.isEmpty()) {
        if (!option.content.icon.isNull() && !geometry.iconRect.isEmpty()) {
            painter.save();
            const auto restoreIcon = qScopeGuard([&] { painter.restore(); });
            painter.setClipRect(geometry.contentClipRect, Qt::IntersectClip);
            renderer.drawIcon(ctx);
        }

        if (!geometry.textRect.isEmpty()) {
            painter.save();
            const auto restoreText = qScopeGuard([&] { painter.restore(); });
            painter.setClipRect(geometry.contentClipRect, Qt::IntersectClip);
            renderer.drawText(ctx);
        }
    }

    if (option.arrowVisible && !geometry.arrowRect.isEmpty()) {
        painter.save();
        const auto restoreArrow = qScopeGuard([&] { painter.restore(); });
        renderer.drawArrow(ctx);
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

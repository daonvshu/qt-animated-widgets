#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/icontextlayout.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QStyle>
#include <QWidget>
#include <QtMath>

namespace animatedwidgets {
namespace {

void drawSurfaceShape(QPainter& painter, const QRectF& rect, int cornerRadius, bool circle) {
    if (circle) {
        const qreal side = qMin(rect.width(), rect.height());
        painter.drawEllipse(QRectF(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0, side, side));
    } else {
        painter.drawRoundedRect(rect, cornerRadius, cornerRadius);
    }
}

void drawContentIcon(QPainter& painter, const QRectF& rect, const ButtonContentOptions& options) {
    if (rect.isEmpty())
        return;

    IconPaintOptions iconOptions;
    iconOptions.icon = options.icon;
    iconOptions.color = options.iconHint ? options.color : QColor();
    iconOptions.mode = options.enabled ? QIcon::Normal : QIcon::Disabled;
    iconOptions.state = QIcon::Off;
    iconOptions.rotation = options.iconRotation;
    IconPainter::draw(painter, rect, iconOptions);
}

void drawContentText(QPainter& painter, const IconTextGeometry& geometry, const ButtonContentOptions& options) {
    if (geometry.textRect.isEmpty() || geometry.displayText.isEmpty())
        return;

    painter.setPen(options.color);
    painter.setFont(options.font);
    painter.drawText(geometry.textRect, Qt::AlignCenter, geometry.displayText);
}

} // namespace

ButtonContentOptions::Placement ButtonPainter::contentPlacement(AnimatedButtonBase::IconPlacement placement) {
    switch (placement) {
        case AnimatedButtonBase::AfterText:
            return ButtonContentOptions::Placement::AfterText;
        case AnimatedButtonBase::AboveText:
            return ButtonContentOptions::Placement::AboveText;
        case AnimatedButtonBase::BelowText:
            return ButtonContentOptions::Placement::BelowText;
        case AnimatedButtonBase::BeforeText:
            break;
    }
    return ButtonContentOptions::Placement::BeforeText;
}

QSize ButtonPainter::contentSize(const ButtonContentOptions& options) {
    return IconTextLayout::sizeHint(options);
}

QMargins ButtonPainter::contentMargins(const QWidget& button) {
    return WidgetMarginUtils::contentMargins(button);
}

QRectF ButtonPainter::contentRect(const QWidget& button) {
    return WidgetMarginUtils::contentRectF(button);
}

QSize ButtonPainter::textSizeHint(const QWidget& button, const QSize& contentSize, int horizontalPadding, int verticalPadding) {
    const QMargins margins = contentMargins(button);
    const int margin = qMax(0, button.style()->pixelMetric(QStyle::PM_ButtonMargin, nullptr, &button));
    return contentSize + QSize(qMax(margin, 2 * qMax(0, horizontalPadding)) + margins.left() + margins.right(),
                               qMax(margin, 2 * qMax(0, verticalPadding)) + margins.top() + margins.bottom());
}

QSize ButtonPainter::iconSizeHint(const QWidget& button, const QSize& iconSize) {
    const QMargins margins = contentMargins(button);
    const int margin = qMax(0, button.style()->pixelMetric(QStyle::PM_ButtonMargin, nullptr, &button));
    const int side = qMax(iconSize.width(), iconSize.height()) + 2 * margin;
    return QSize(side + margins.left() + margins.right(), side + margins.top() + margins.bottom());
}

QSize ButtonPainter::checkableSizeHint(const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text) {
    const QFontMetricsF metrics(fontMetrics);
    const bool hasText = !text.isEmpty();
    const int gap = hasText ? qMax(0, spacing) : 0;
    const int textWidth = hasText ? qCeil(metrics.horizontalAdvance(text)) : 0;
    const int textHeight = hasText ? qCeil(metrics.height()) : 0;
    return QSize(indicatorSize.width() + gap + textWidth, qMax(indicatorSize.height(), textHeight));
}

ButtonPainter::CheckableLayout ButtonPainter::checkableLayout(const QRectF& bounds, const CheckableLayoutOptions& options) {
    return checkableLayout(bounds, options.indicatorSize, options.spacing, QFontMetrics(options.font),
                           options.text, options.direction, options.alignment);
}

ButtonPainter::CheckableLayout ButtonPainter::checkableLayout(const QRectF& bounds, const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics,
                                                              const QString& text, Qt::LayoutDirection direction, Qt::Alignment alignment) {
    if (bounds.isEmpty())
        return {};

    const QSize content = checkableSizeHint(indicatorSize, spacing, fontMetrics, text);
    const qreal usedWidth = qMin(bounds.width(), qreal(content.width()));
    const qreal usedHeight = qMin(bounds.height(), qreal(content.height()));
    if (usedWidth <= 0.0 || usedHeight <= 0.0)
        return {};

    const Qt::Alignment visual = QStyle::visualAlignment(direction, alignment);
    qreal x = bounds.left();
    if (visual.testFlag(Qt::AlignRight))
        x = bounds.right() - usedWidth;
    else if (visual.testFlag(Qt::AlignHCenter))
        x = bounds.left() + (bounds.width() - usedWidth) / 2.0;

    qreal y = bounds.top() + (bounds.height() - usedHeight) / 2.0;
    if (visual.testFlag(Qt::AlignTop))
        y = bounds.top();
    else if (visual.testFlag(Qt::AlignBottom))
        y = bounds.bottom() - usedHeight;

    const QRectF contentRect(x, y, usedWidth, usedHeight);
    const int gap = !text.isEmpty() ? qMax(0, spacing) : 0;
    const QRectF indicatorRect = checkableIndicatorRect(contentRect, indicatorSize, direction);
    const QRectF textRect = text.isEmpty() ? QRectF() : checkableTextRect(contentRect, indicatorSize, gap, direction);
    return {contentRect, indicatorRect, textRect};
}

QRectF ButtonPainter::checkableIndicatorRect(const QRectF& bounds, const QSize& indicatorSize, Qt::LayoutDirection direction) {
    const qreal x = direction == Qt::RightToLeft ? bounds.right() - indicatorSize.width() : bounds.left();
    return QRectF(x, bounds.center().y() - indicatorSize.height() / 2.0, indicatorSize.width(), indicatorSize.height());
}

QRectF ButtonPainter::checkableTextRect(const QRectF& bounds, const QSize& indicatorSize, int spacing, Qt::LayoutDirection direction) {
    const qreal x = direction == Qt::RightToLeft ? bounds.left() : bounds.left() + indicatorSize.width() + spacing;
    const qreal width = qMax(qreal(0), bounds.width() - indicatorSize.width() - spacing);
    return QRectF(x, bounds.top(), width, bounds.height());
}

QRectF ButtonPainter::checkableHitRect(const QRectF& bounds, const CheckableLayoutOptions& options) {
    return checkableLayout(bounds, options).contentRect;
}

QRectF ButtonPainter::checkableHitRect(const QRectF& bounds, const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text,
                                       Qt::LayoutDirection direction, Qt::Alignment alignment) {
    return checkableLayout(bounds, indicatorSize, spacing, fontMetrics, text, direction, alignment).contentRect;
}

SurfaceGeometry ButtonPainter::surfaceGeometry(const QPainter& painter, const QRectF& rect, const ButtonSurfaceOptions& options) {
    if (rect.isEmpty())
        return {};
    const qreal strokeWidth = options.drawBorder ? qMax<qreal>(0.0, options.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, rect, options.border, strokeWidth);
    return SurfaceGeometry::fromRect(rect, options.cornerRadius, options.circle, strokeWidth, border.rect);
}

void ButtonPainter::drawSurface(QPainter& painter, const QRectF& rect, const ButtonSurfaceOptions& options) {
    drawSurface(painter, surfaceGeometry(painter, rect, options), options);
}

void ButtonPainter::drawSurface(QPainter& painter, const SurfaceGeometry& geometry, const ButtonSurfaceOptions& options) {
    if (geometry.isEmpty())
        return;

    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = geometry.outerRect();
    const QRectF fillRect = geometry.effectiveFillRect();
    const qreal strokeWidth = options.drawBorder ? qMax<qreal>(0.0, geometry.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, rect, options.border, strokeWidth);

    auto paintFill = [&options, &fillRect](QPainter& targetPainter) {
        const bool useSurfaceFill = options.backgroundFill && options.backgroundFill->isActive();
        if (useSurfaceFill)
            options.backgroundFill->paint(targetPainter, fillRect, options.cornerRadius, options.circle);

        const bool drawSolidBackground = !useSurfaceFill && options.drawBackground
            && options.background.isValid() && options.background.alpha() > 0;
        if (drawSolidBackground) {
            targetPainter.setPen(Qt::NoPen);
            targetPainter.setBrush(QBrush(options.background));
            drawSurfaceShape(targetPainter, fillRect, options.cornerRadius, options.circle);
        }
    };

    auto paintBorder = [&options, &border, &fillRect](QPainter& targetPainter) {
        if (options.drawBorder && border.pen.style() != Qt::NoPen) {
            targetPainter.setPen(border.pen);
            targetPainter.setBrush(Qt::NoBrush);
            drawSurfaceShape(targetPainter, fillRect, options.cornerRadius, options.circle);
        }
    };

    if (options.surfacePipeline) {
        options.surfacePipeline->paintBeforeContent(painter, geometry, paintFill, paintBorder);
        return;
    }

    paintFill(painter);
    paintBorder(painter);
}

void ButtonPainter::drawContent(QPainter& painter, const QRectF& bounds, const ButtonContentOptions& options) {
    const IconTextGeometry geometry = IconTextLayout::calculate(bounds, options);
    if (geometry.clipRect.isEmpty())
        return;

    painter.save();
    painter.setClipRect(geometry.clipRect, Qt::IntersectClip);

    drawContentIcon(painter, geometry.iconRect, options);
    drawContentText(painter, geometry, options);

    painter.restore();
}

} // namespace animatedwidgets

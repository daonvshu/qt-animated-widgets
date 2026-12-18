#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QStyle>
#include <QWidget>

#include "animatedwidgets/utils/paintutils.h"
#include <QtMath>

namespace animatedwidgets {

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
    const bool hasIcon = options.iconVisible && !options.icon.isNull();
    const bool hasText = !options.iconOnly && !options.text.isEmpty();
    const QFontMetricsF metrics(options.font);
    const int textWidth = hasText ? qCeil(metrics.horizontalAdvance(options.text)) : 0;
    const int textHeight = hasText ? qCeil(metrics.height()) : 0;
    const int iconWidth = hasIcon ? options.iconSize.width() : 0;
    const int iconHeight = hasIcon ? options.iconSize.height() : 0;
    const bool vertical = options.placement == ButtonContentOptions::Placement::AboveText || options.placement == ButtonContentOptions::Placement::BelowText;
    const int gap = hasIcon && hasText ? options.spacing : 0;
    return vertical ? QSize(qMax(textWidth, iconWidth), textHeight + iconHeight + gap) : QSize(textWidth + iconWidth + gap, qMax(textHeight, iconHeight));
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

        const bool drawSolidBackground = !useSurfaceFill && options.drawBackground && options.background.isValid() && options.background.alpha() > 0;
        if (drawSolidBackground) {
            targetPainter.setPen(Qt::NoPen);
            targetPainter.setBrush(QBrush(options.background));
            if (options.circle) {
                const qreal side = qMin(fillRect.width(), fillRect.height());
                targetPainter.drawEllipse(QRectF(fillRect.center().x() - side / 2, fillRect.center().y() - side / 2, side, side));
            } else {
                targetPainter.drawRoundedRect(fillRect, options.cornerRadius, options.cornerRadius);
            }
        }
    };

    auto paintBorder = [&options, &border, &fillRect](QPainter& targetPainter) {
        if (options.drawBorder && border.pen.style() != Qt::NoPen) {
            targetPainter.setPen(border.pen);
            targetPainter.setBrush(Qt::NoBrush);
            if (options.circle) {
                const qreal side = qMin(fillRect.width(), fillRect.height());
                targetPainter.drawEllipse(QRectF(fillRect.center().x() - side / 2, fillRect.center().y() - side / 2, side, side));
            } else {
                targetPainter.drawRoundedRect(fillRect, options.cornerRadius, options.cornerRadius);
            }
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
    const qreal horizontalPadding = qMax(0, options.horizontalPadding);
    const qreal verticalPadding = qMax(0, options.verticalPadding);
    const QRectF available = bounds.adjusted(horizontalPadding, verticalPadding, -horizontalPadding, -verticalPadding);
    if (available.isEmpty())
        return;

    const bool hasIcon = options.iconVisible && !options.icon.isNull();
    const bool hasText = !options.iconOnly && !options.text.isEmpty();
    const QFontMetricsF metrics(options.font);
    const qreal textHeight = hasText ? metrics.height() : 0.0;
    const qreal iconWidth = hasIcon ? options.iconSize.width() : 0.0;
    const qreal iconHeight = hasIcon ? options.iconSize.height() : 0.0;
    const qreal gap = hasIcon && hasText ? options.spacing : 0.0;
    const bool vertical = options.placement == ButtonContentOptions::Placement::AboveText || options.placement == ButtonContentOptions::Placement::BelowText;
    const bool iconFirst = options.placement == ButtonContentOptions::Placement::BeforeText || options.placement == ButtonContentOptions::Placement::AboveText;
    const qreal textSpace = vertical ? available.width() : qMax(qreal(0), available.width() - iconWidth - gap);
    const QString displayText = hasText ? metrics.elidedText(options.text, Qt::ElideRight, textSpace) : QString();
    const qreal textWidth = hasText ? qMin(metrics.horizontalAdvance(displayText), textSpace) : 0.0;
    const qreal contentWidth = vertical ? qMax(textWidth, iconWidth) : textWidth + iconWidth + gap;
    const qreal contentHeight = vertical ? textHeight + iconHeight + gap : qMax(textHeight, iconHeight);
    const Qt::Alignment alignment = QStyle::visualAlignment(options.direction, options.alignment);
    qreal contentX = available.left() + (available.width() - contentWidth) / 2.0;
    if (alignment.testFlag(Qt::AlignLeft))
        contentX = available.left();
    else if (alignment.testFlag(Qt::AlignRight))
        contentX = available.right() - contentWidth;

    qreal contentY = available.top() + (available.height() - contentHeight) / 2.0;
    if (alignment.testFlag(Qt::AlignTop))
        contentY = available.top();
    else if (alignment.testFlag(Qt::AlignBottom))
        contentY = available.bottom() - contentHeight;

    const QRectF content(contentX, contentY, contentWidth, contentHeight);
    const QRectF iconRect(
            vertical ? QRectF(content.left() + (content.width() - iconWidth) / 2.0, content.top() + (iconFirst ? 0.0 : textHeight + gap), iconWidth, iconHeight)
                     : QRectF(content.left() + (iconFirst ? 0.0 : textWidth + gap), content.top() + (content.height() - iconHeight) / 2.0, iconWidth, iconHeight));
    const QRectF textRect(vertical ? QRectF(content.left(), content.top() + (iconFirst ? iconHeight + gap : 0.0), content.width(), textHeight)
                                   : QRectF(content.left() + (iconFirst ? iconWidth + gap : 0.0), content.top(), textWidth, contentHeight));

    painter.save();
    painter.setClipRect(available, Qt::IntersectClip);

    if (hasIcon) {
        IconPainter::draw(painter, iconRect, options.icon, options.iconHint ? options.color : QColor(),
                          options.enabled ? QIcon::Normal : QIcon::Disabled, QIcon::Off, options.iconRotation);
    }
    if (hasText) {
        painter.setPen(options.color);
        painter.setFont(options.font);
        painter.drawText(textRect, Qt::AlignCenter, displayText);
    }
    painter.restore();
}

} // namespace animatedwidgets

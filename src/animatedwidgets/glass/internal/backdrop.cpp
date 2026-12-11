#include "animatedwidgets/glass/internal/backdrop.h"

#include "animatedwidgets/glass/glasssurface.h"

#include <QCoreApplication>
#include <QPainter>
#include <QRegion>
#include <QScopedValueRollback>
#include <QtMath>

#include <algorithm>

namespace animatedwidgets::glassdetail {
namespace {

thread_local bool renderingBackdrop = false;

QRect globalRect(const QWidget& widget) {
    return QRect(widget.mapToGlobal(QPoint()), widget.size());
}

BackdropFrame emptyFrame(const QRect& rect, qreal dpr) {
    QImage image(QSize(qMax(1, qCeil(rect.width() * dpr)), qMax(1, qCeil(rect.height() * dpr))),
                 QImage::Format_ARGB32_Premultiplied);
    if (image.isNull())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "Cannot allocate the capture image.")};
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);
    return {image, rect, {}};
}

void renderTree(QWidget& widget, const QWidget& target, const QPoint& offset,
                const QRegion& parentClip, QPainter& painter, bool root, bool skipGlass) {
    if (&widget == &target || (skipGlass && GlassSurface::isActiveGlassWidget(&widget)))
        return;

    QRegion clip = parentClip & QRect(offset, widget.size());
    if (!widget.mask().isEmpty())
        clip &= widget.mask().translated(offset);
    if (clip.isEmpty())
        return;

    const QRegion sourceRegion = clip.translated(-offset);
    const bool drawBackground = root
        || widget.autoFillBackground()
        || widget.testAttribute(Qt::WA_StyledBackground);
    const auto flags = drawBackground ? QWidget::RenderFlags(QWidget::DrawWindowBackground)
                                      : QWidget::RenderFlags();
    widget.render(&painter, clip.boundingRect().topLeft(), sourceRegion, flags);

    const auto children = widget.children();
    for (QObject* object : children) {
        auto* child = qobject_cast<QWidget*>(object);
        if (!child || child->isWindow() || child->isHidden())
            continue;
        if (child == &target)
            break;
        renderTree(*child, target, offset + child->pos(), clip, painter, false, skipGlass);
        if (child->isAncestorOf(&target))
            break;
    }
}

BackdropFrame renderRegion(QWidget& source, const BackdropRequest& request, bool skipGlass) {
    const QRect sourceBounds = globalRect(source);
    const QRect capture = sourceBounds.intersected(request.globalRect);
    if (capture.isEmpty())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "The source does not cover the capture region.")};

    auto frame = emptyFrame(capture, request.devicePixelRatio);
    if (!frame.image.isNull()) {
        QPainter painter(&frame.image);
        renderTree(source, request.target, sourceBounds.topLeft() - capture.topLeft(),
                   QRect(QPoint(), capture.size()), painter, true, skipGlass);
    }
    return frame;
}

QList<int> stackingPath(QWidget& widget) {
    QList<int> path;
    for (auto* child = &widget; !child->isWindow() && child->parentWidget(); child = child->parentWidget())
        path.prepend(child->parentWidget()->children().indexOf(child));
    return path;
}

bool stacksBelow(const QList<int>& left, const QList<int>& right) {
    return std::lexicographical_compare(left.cbegin(), left.cend(), right.cbegin(), right.cend());
}

QRegion visibleClip(const QWidget& widget, const QRect& request) {
    QRegion clip(request);
    for (auto* part = &widget; part && !clip.isEmpty(); part = part->parentWidget()) {
        const QRect bounds = globalRect(*part);
        clip &= bounds;
        if (!part->mask().isEmpty())
            clip &= part->mask().translated(bounds.topLeft());
        if (part->isWindow())
            break;
    }
    return clip;
}

} // namespace

bool BackdropUtils::isRenderingBackdrop() {
    return renderingBackdrop;
}

bool BackdropUtils::stacksBelowTarget(QWidget& widget, QWidget& target) {
    return widget.window() != target.window() || stacksBelow(stackingPath(widget), stackingPath(target));
}

WidgetBackdrop::WidgetBackdrop(QWidget* source)
    : m_source(source)
{
}

void WidgetBackdrop::setSourceWidget(QWidget* source) {
    m_source = source;
}

QWidget* WidgetBackdrop::sourceWidget() const {
    return m_source;
}

bool WidgetBackdrop::addOverlayWidget(QWidget* widget) {
    m_overlays.removeAll(QPointer<QWidget>());
    if (!widget || widget->isWindow() || m_overlays.contains(widget))
        return false;
    m_overlays.append(widget);
    return true;
}

bool WidgetBackdrop::removeOverlayWidget(QWidget* widget) {
    return widget && m_overlays.removeAll(widget) > 0;
}

BackdropFrame WidgetBackdrop::capture(const BackdropRequest& request) {
    if (!m_source || GlassSurface::isActiveGlassSubtree(m_source) || !m_source->isVisible())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "Select a visible background widget outside the glass.")};

    struct Layer {
        QWidget* widget;
        QList<int> path;
        QRegion clip;
    };
    const auto targetPath = stackingPath(request.target);
    const auto* host = request.target.window();
    QList<Layer> layers;
    const auto sourcePath = m_source->window() == host ? stackingPath(*m_source) : QList<int>();
    if (m_source->window() != host || stacksBelow(sourcePath, targetPath))
        layers.append({m_source, sourcePath, visibleClip(*m_source, request.globalRect)});
    for (const auto& overlay : m_overlays) {
        if (!overlay || !overlay->isVisible() || overlay->isWindow() || overlay->window() != host
            || GlassSurface::isActiveGlassSubtree(overlay) || overlay->isAncestorOf(&request.target)
            || overlay == m_source || m_source->isAncestorOf(overlay) || overlay->isAncestorOf(m_source)) {
            continue;
        }
        const auto path = stackingPath(*overlay);
        if (stacksBelow(path, targetPath))
            layers.append({overlay, path, visibleClip(*overlay, request.globalRect)});
    }
    std::sort(layers.begin(), layers.end(), [](const Layer& left, const Layer& right) {
        return stacksBelow(left.path, right.path);
    });

    QList<Layer> selected;
    QRect capture;
    for (const auto& layer : layers) {
        if (layer.clip.isEmpty())
            continue;
        if (std::any_of(selected.cbegin(), selected.cend(), [&layer](const Layer& parent) {
                return parent.widget->isAncestorOf(layer.widget);
            })) {
            continue;
        }
        selected.append(layer);
        capture |= layer.clip.boundingRect();
    }
    if (capture.isEmpty())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "No background widget covers the capture region.")};

    auto frame = emptyFrame(capture, request.devicePixelRatio);
    if (!frame.image.isNull()) {
        QScopedValueRollback<bool> renderGuard(renderingBackdrop, true);
        QPainter painter(&frame.image);
        for (const auto& layer : selected) {
            const QPoint offset = globalRect(*layer.widget).topLeft() - capture.topLeft();
            renderTree(*layer.widget, request.target, offset, layer.clip.translated(-capture.topLeft()),
                       painter, layer.widget == m_source, true);
        }
    }
    return frame;
}

BackdropFrame WindowBackdrop::capture(const BackdropRequest& request) {
    QWidget* window = request.target.window();
    if (window == &request.target) {
        // Top-level popups sample from the owner window positioned behind them.
        QWidget* externalHost = request.hostWindow;
        if (!externalHost || externalHost == &request.target || !externalHost->isVisible() || externalHost->isMinimized())
            return {{}, {}, QCoreApplication::translate("GlassBackdrop", "A visible host window is required.")};
        QScopedValueRollback<bool> renderGuard(renderingBackdrop, true);
        return renderRegion(*externalHost, request, false);
    }

    if (GlassSurface::isActiveGlassSubtree(window) || !window->isVisible() || window->isMinimized())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "A visible host window is required.")};
    QScopedValueRollback<bool> renderGuard(renderingBackdrop, true);
    return renderRegion(*window, request, true);
}

ImageBackdrop::ImageBackdrop(QWidget* anchor, QPoint originInAnchor)
{
    setAnchor(anchor, originInAnchor);
}

void ImageBackdrop::setAnchor(QWidget* anchor, const QPoint& originInAnchor) {
    m_anchor = anchor;
    m_hasAnchor = anchor != nullptr;
    m_origin = originInAnchor;
}

QWidget* ImageBackdrop::anchorWidget() const {
    return m_anchor.data();
}

bool ImageBackdrop::setImage(const QImage& image) {
    if (m_image.cacheKey() == image.cacheKey())
        return false;
    m_image = image;
    return true;
}

BackdropFrame ImageBackdrop::capture(const BackdropRequest& request) {
    if (m_image.isNull() || (m_hasAnchor && !m_anchor))
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "The background image or its anchor is unavailable.")};

    const QPoint origin = m_anchor ? m_anchor->mapToGlobal(m_origin) : m_origin;
    const qreal dpr = m_image.devicePixelRatio();
    const QSize logical(qFloor(m_image.width() / dpr), qFloor(m_image.height() / dpr));
    const QRect capture = request.globalRect.intersected(QRect(origin, logical));
    if (capture.isEmpty())
        return {{}, {}, QCoreApplication::translate("GlassBackdrop", "The image does not cover the capture region.")};

    auto frame = emptyFrame(capture, dpr);
    if (!frame.image.isNull()) {
        const QRect area = capture.translated(-origin);
        const QRectF pixels(area.x() * dpr, area.y() * dpr, area.width() * dpr, area.height() * dpr);
        QPainter painter(&frame.image);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QRect(QPoint(), capture.size()), m_image, pixels);
    }
    return frame;
}

} // namespace animatedwidgets::glassdetail

#include "animatedwidgets/glass/glasssurface.h"

#include "animatedwidgets/glass/internal/backdrop.h"
#include "animatedwidgets/glass/internal/blurprocessor.h"

#include <QApplication>
#include <QChildEvent>
#include <QElapsedTimer>
#include <QEvent>
#include <QHash>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QScopedValueRollback>
#include <QScreen>
#include <QSet>
#include <QTimer>
#include <QWidget>
#include <QWindow>
#include <QtMath>

#include <memory>
#include <utility>

namespace animatedwidgets {
namespace {

QSet<const QWidget*>& activeGlassSet() {
    static QSet<const QWidget*> set;
    return set;
}

QSet<GlassSurface*>& activeGlassSurfaces() {
    static QSet<GlassSurface*> set;
    return set;
}

QPainterPath surfaceShapePath(const QRectF& rect, qreal cornerRadius, bool circle) {
    QPainterPath path;
    if (rect.isEmpty())
        return path;
    if (circle) {
        const qreal side = qMin(rect.width(), rect.height());
        path.addEllipse(QRectF(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0, side, side));
    } else {
        const qreal radius = qBound(0.0, cornerRadius, qMin(rect.width(), rect.height()) / 2.0);
        path.addRoundedRect(rect, radius, radius);
    }
    return path;
}

GlassStyle sanitizedStyle(GlassStyle style) {
    style.blurRadius = qBound(GlassConstraints::minBlurRadius, style.blurRadius, GlassConstraints::maxBlurRadius);
    style.downsampleRatio =
        qBound(GlassConstraints::minDownsampleRatio, style.downsampleRatio, GlassConstraints::maxDownsampleRatio);
    style.saturation = qBound(GlassConstraints::minSaturation, style.saturation, GlassConstraints::maxSaturation);
    style.brightness = qBound(GlassConstraints::minBrightness, style.brightness, GlassConstraints::maxBrightness);
    style.hueDegrees = qBound(GlassConstraints::minHueDegrees, style.hueDegrees, GlassConstraints::maxHueDegrees);
    return style;
}

} // namespace

struct GlassSurface::Private {
    struct Watch {
        QPointer<QWidget> widget;
        QRect geometry;
        bool paintsBackground = false;
        bool tracksCaptureGeometry = false;
    };

    explicit Private(GlassSurface* owner, QWidget* target)
        : q(owner)
        , m_target(target)
        , m_targetKey(target)
    {
    }

    ~Private() {
        deactivate();
    }

    QRectF targetRect() const {
        if (!m_target)
            return {};
        return m_targetRectProvider ? m_targetRectProvider() : QRectF(m_target->rect());
    }

    QRect captureBounds() const {
        if (!m_target)
            return {};
        const QRectF face = targetRect();
        if (face.isEmpty())
            return {};
        const int padding = capturePadding();
        return face.toRect().translated(m_target->mapToGlobal(QPoint())).adjusted(-padding, -padding, padding, padding);
    }

    int capturePadding() const {
        if (m_style.blurRadius <= 0.0 || !m_target)
            return 0;
        const qreal dpr = qMax<qreal>(1.0, m_target->devicePixelRatioF());
        const qreal ratio = qBound(0.125, m_style.downsampleRatio, 1.0);
        const qreal scale = dpr * ratio;
        const int sampledRadius = qRound(qBound(1.0, m_style.blurRadius * scale, 256.0));
        // Reserve one sampled pixel for down/upsample filtering and one extra for 3-pass box blur rounding.
        const int sampledMargin = m_style.blurAlgorithm == GlassStyle::BlurAlgorithm::BoxGaussian ? 2 : 1;
        return qCeil((sampledRadius + sampledMargin) / scale);
    }

    QWidget* resolveHostWindow() const {
        if (!m_target)
            return nullptr;
        if (!m_target->isWindow())
            return m_target->window();

        QWidget* probe = m_backdropOwner ? m_backdropOwner.data() : m_target->parentWidget();
        while (probe) {
            QWidget* candidate = probe->window();
            if (candidate && candidate != m_target) {
                if (!candidate->windowFlags().testFlag(Qt::Popup) && !candidate->windowFlags().testFlag(Qt::Tool))
                    return candidate;
                if (!candidate->parentWidget())
                    return candidate;
                probe = candidate->parentWidget();
                continue;
            }
            probe = probe->parentWidget();
        }
        if (QWidget* active = QApplication::activeWindow()) {
            if (active != m_target && !active->windowFlags().testFlag(Qt::Popup))
                return active;
        }
        return nullptr;
    }

    void ensureRuntime() {
        if (m_processor)
            return;
        m_processor = std::make_unique<glassdetail::CpuGaussianBlur>();
        m_workTimer.setSingleShot(true);
        m_workTimer.setTimerType(Qt::PreciseTimer);
        m_refreshTimer.setInterval(m_refreshIntervalMs);
        QObject::connect(&m_workTimer, &QTimer::timeout, q, [this] { processPending(); });
        QObject::connect(&m_refreshTimer, &QTimer::timeout, q, [this] {
            m_capturePending = true;
            queueProcessing();
        });
    }

    void activate() {
        if (!m_target || m_active)
            return;
        ensureRuntime();
        m_active = true;
        activeGlassSet().insert(m_targetKey);
        activeGlassSurfaces().insert(q);
        m_target->installEventFilter(q);
        watchBackdrop();
        m_capturePending = true;
        queueProcessing();
        m_target->update();
    }

    void deactivate() {
        activeGlassSet().remove(m_targetKey);
        activeGlassSurfaces().remove(q);
        if (!m_active)
            return;
        m_active = false;
        m_workTimer.stop();
        m_refreshTimer.stop();
        QObject::disconnect(m_screenChanged);
        if (m_target)
            m_target->removeEventFilter(q);
        for (auto it = m_watched.cbegin(); it != m_watched.cend(); ++it) {
            if (it->widget)
                it->widget->removeEventFilter(q);
        }
        m_watched.clear();
        m_capturePending = false;
        m_paintPending = false;
        m_watchPending = false;
        m_imagePending = false;
        m_blurPending = false;
        m_colorPending = false;
        m_raw = {};
        m_blurred = {};
        m_display = {};
        m_frameRect = {};
        m_desktopBackdrop = {};
        m_desktopBackdropRect = {};
        m_status = Status::Idle;
        m_message.clear();
        if (m_target)
            m_target->update();
    }

    void clearCache() {
        m_raw = {};
        m_blurred = {};
        m_display = {};
        m_frameRect = {};
        if (m_target)
            m_target->update();
    }

    bool canProcess() const {
        if (!m_active || !m_target || !m_target->isVisible() || m_processing)
            return false;
        if (QWidget* win = m_target->window(); win && win->isMinimized())
            return false;
        return true;
    }

    void queueProcessing() {
        if (!canProcess())
            return;
        const bool immediate = m_capturePending || m_paintPending || m_watchPending || m_blurPending || m_colorPending;
        if (!immediate && !m_imagePending)
            return;
        int delay = 0;
        if (!immediate && m_style.realtime && m_imageCaptureClock.isValid()) {
            delay = int(qMax<qint64>(0, m_refreshTimer.interval() - m_imageCaptureClock.elapsed()));
        }
        if (!m_workTimer.isActive() || m_workTimer.remainingTime() > delay)
            m_workTimer.start(delay);
    }

    glassdetail::BackdropFrame captureFrame(const glassdetail::BackdropRequest& request) {
        switch (m_mode) {
        case GlassStyle::BackdropMode::Widget:
            return m_widgetSource.capture(request);
        case GlassStyle::BackdropMode::Window:
            return glassdetail::WindowBackdrop().capture(request);
        case GlassStyle::BackdropMode::Image:
            return m_imageSource.capture(request);
        }
        return {};
    }

    bool watchBackdrop() {
        if (!m_active || !m_target)
            return false;

        QHash<QObject*, Watch> next;
        const bool isPopup = m_target->isWindow();
        QWidget* hostWindow = resolveHostWindow();

        const auto watchChain = [&next](QWidget* widget, bool tracksGeometry = true) {
            for (; widget; widget = widget->parentWidget()) {
                if (!GlassSurface::isActiveGlassSubtree(widget)) {
                    auto& watch = next[widget];
                    watch.widget = widget;
                    watch.geometry = widget->geometry();
                    watch.tracksCaptureGeometry |= tracksGeometry;
                }
                if (widget->isWindow())
                    break;
                tracksGeometry = true;
            }
        };

        const auto watchTree = [&next](auto& visit, QWidget* root, bool skipGlass) -> void {
            if (!root || (skipGlass && GlassSurface::isActiveGlassWidget(root)))
                return;
            auto& watch = next[root];
            watch.widget = root;
            watch.geometry = root->geometry();
            watch.paintsBackground = true;
            for (auto* object : root->children()) {
                auto* child = qobject_cast<QWidget*>(object);
                if (child && !child->isWindow())
                    visit(visit, child, skipGlass);
            }
        };

        if (!isPopup)
            watchChain(m_target->parentWidget());

        if (m_mode == GlassStyle::BackdropMode::Widget) {
            auto* source = m_widgetSource.sourceWidget();
            if (source && !GlassSurface::isActiveGlassSubtree(source))
                watchChain(source, false);
            for (const auto& overlay : m_widgetSource.overlayWidgets()) {
                if (overlay && !GlassSurface::isActiveGlassSubtree(overlay))
                    watchChain(overlay, false);
            }
            if (source && !GlassSurface::isActiveGlassSubtree(source))
                watchTree(watchTree, source, true);
            for (const auto& overlay : m_widgetSource.overlayWidgets()) {
                if (overlay && !GlassSurface::isActiveGlassSubtree(overlay)
                    && !overlay->isWindow() && overlay->window() == m_target->window())
                    watchTree(watchTree, overlay, true);
            }
        } else if (m_mode == GlassStyle::BackdropMode::Window) {
            if (isPopup) {
                if (hostWindow && hostWindow != m_target) {
                    watchChain(hostWindow, false);
                    watchTree(watchTree, hostWindow, false);
                }
            } else if (hostWindow && !GlassSurface::isActiveGlassSubtree(hostWindow)) {
                watchTree(watchTree, hostWindow, true);
            }
        } else if (m_mode == GlassStyle::BackdropMode::Image) {
            watchChain(m_imageSource.anchorWidget());
        }

        bool backgroundChanged = false;
        for (auto old = m_watched.cbegin(); old != m_watched.cend(); ++old) {
            const auto updated = next.constFind(old.key());
            if (updated == next.cend() || old->widget != updated->widget) {
                if (old->widget)
                    old->widget->removeEventFilter(q);
                backgroundChanged |= old->paintsBackground;
            } else {
                backgroundChanged |= old->paintsBackground != updated->paintsBackground;
            }
        }
        for (auto updated = next.cbegin(); updated != next.cend(); ++updated) {
            const auto old = m_watched.constFind(updated.key());
            if (old == m_watched.cend() || old->widget != updated->widget) {
                if (updated->widget && updated->widget != m_target)
                    updated->widget->installEventFilter(q);
                backgroundChanged |= updated->paintsBackground;
            }
        }
        m_watched.swap(next);

        QObject::disconnect(m_screenChanged);
        if (QWidget* win = m_target->window(); win && win->windowHandle()) {
            m_screenChanged = QObject::connect(win->windowHandle(), &QWindow::screenChanged, q, [this] {
                m_capturePending = true;
                queueProcessing();
            });
        }
        return backgroundChanged;
    }

    void processPending(bool forceImmediate = false) {
        if (!m_active || !m_target || m_processing)
            return;
        if (!forceImmediate && !canProcess())
            return;
        if (targetRect().isEmpty())
            return;

        m_workTimer.stop();
        if (std::exchange(m_watchPending, false) && watchBackdrop())
            m_capturePending = true;
        const bool paintPending = std::exchange(m_paintPending, false);
        const bool takeImage = m_imagePending && (!m_style.realtime || !m_imageCaptureClock.isValid()
            || m_imageCaptureClock.elapsed() >= m_refreshTimer.interval());
        const bool capturePending = std::exchange(m_capturePending, false);
        const bool capture = forceImmediate || capturePending || paintPending || takeImage;
        if (!capture && !m_blurPending && !m_colorPending) {
            queueProcessing();
            return;
        }

        ensureRuntime();
        {
            QScopedValueRollback<bool> processing(m_processing, true);
            QElapsedTimer total;
            total.start();
            QElapsedTimer stage;
            m_stats.lastCaptureNs = 0;
            m_stats.lastBlurNs = 0;
            m_stats.lastColorNs = 0;
            bool repaint = false;

            if (capture) {
                if (m_mode == GlassStyle::BackdropMode::Image) {
                    m_imagePending = false;
                    m_imageCaptureClock.start();
                }
                stage.start();
                QWidget* hostWindow = resolveHostWindow();
                auto frame = captureFrame({*m_target, captureBounds(), m_target->devicePixelRatioF(),
                                           hostWindow, m_desktopBackdrop, m_desktopBackdropRect});
                m_stats.lastCaptureNs = stage.nsecsElapsed();
                ++m_stats.captures;
                m_message = std::move(frame.error);
                if (frame.image.isNull()) {
                    m_status = Status::Failed;
                    ++m_stats.failures;
                    clearCache();
                } else {
                    const bool samePixels = qFuzzyCompare(frame.image.devicePixelRatio(), m_raw.devicePixelRatio())
                        && frame.image == m_raw;
                    repaint = m_frameRect != frame.globalRect;
                    m_frameRect = frame.globalRect;
                    m_status = samePixels ? Status::Unchanged : Status::Updated;
                    if (samePixels) {
                        if (!m_blurPending)
                            ++m_stats.cacheHits;
                    } else {
                        m_raw = std::move(frame.image);
                        m_blurPending = true;
                    }
                }
            }

            if (std::exchange(m_blurPending, false) && !m_raw.isNull()) {
                glassdetail::BlurOptions options;
                options.radius = m_style.blurRadius;
                options.downsampleRatio = m_style.downsampleRatio;
                options.algorithm = m_style.blurAlgorithm;
                options.output = m_style.blurOutput;
                glassdetail::BlurTimings timings;
                m_blurred = m_processor->processProfiled(m_raw, options, timings);
                m_stats.lastBlurNs = timings.totalNs;
                ++m_stats.blurs;
                m_colorPending = true;
            }

            if (std::exchange(m_colorPending, false)) {
                stage.start();
                m_display = glassdetail::GlassColorProcessor::adjustColor(
                    m_blurred, m_style.saturation, m_style.brightness, m_style.hueDegrees);
                m_stats.lastColorNs = stage.nsecsElapsed();
                repaint = true;
            }

            m_stats.lastTotalNs = total.nsecsElapsed();
            if (repaint && m_target)
                m_target->update();
        }
        queueProcessing();
        emit q->refreshed();
    }

    GlassSurface* q = nullptr;
    QPointer<QWidget> m_target;
    const QWidget* m_targetKey = nullptr;
    QPointer<QWidget> m_backdropOwner;
    std::function<QRectF()> m_targetRectProvider;

    GlassStyle m_style;
    GlassStyle::BackdropMode m_mode = GlassStyle::BackdropMode::Window;
    glassdetail::WidgetBackdrop m_widgetSource;
    glassdetail::ImageBackdrop m_imageSource;
    std::unique_ptr<glassdetail::BlurProcessor> m_processor;

    QTimer m_workTimer;
    QTimer m_refreshTimer;
    QElapsedTimer m_imageCaptureClock;
    QHash<QObject*, Watch> m_watched;
    QMetaObject::Connection m_screenChanged;
    int m_refreshIntervalMs = 60;

    QImage m_raw;
    QImage m_blurred;
    QImage m_display;
    QRect m_frameRect;
    QImage m_desktopBackdrop;
    QRect m_desktopBackdropRect;
    bool m_desktopCaptureEnabled = true;

    Status m_status = Status::Idle;
    QString m_message;
    Stats m_stats;

    bool m_active = false;
    bool m_processing = false;
    bool m_capturePending = false;
    bool m_paintPending = false;
    bool m_watchPending = false;
    bool m_imagePending = false;
    bool m_blurPending = false;
    bool m_colorPending = false;
};

GlassSurface::GlassSurface(QWidget* target, QObject* parent)
    : QObject(parent)
    , d(new Private(this, target))
{
}

GlassSurface::~GlassSurface() = default;

const GlassStyle& GlassSurface::glassStyle() const {
    return d->m_style;
}

void GlassSurface::setGlassStyle(const GlassStyle& style) {
    const GlassStyle next = sanitizedStyle(style);
    const GlassStyle prev = d->m_style;
    if (next == prev)
        return;

    const int prevPadding = d->capturePadding();
    d->m_style = next;
    if (!next.enabled) {
        d->deactivate();
        return;
    }

    if (!prev.enabled) {
        d->activate();
        return;
    }

    const bool paddingChanged = d->capturePadding() != prevPadding;
    const bool blurChanged = !qFuzzyCompare(prev.blurRadius + 1.0, next.blurRadius + 1.0)
        || !qFuzzyCompare(prev.downsampleRatio + 1.0, next.downsampleRatio + 1.0)
        || prev.blurAlgorithm != next.blurAlgorithm
        || prev.blurOutput != next.blurOutput;
    const bool colorChanged = !qFuzzyCompare(prev.saturation + 1.0, next.saturation + 1.0)
        || !qFuzzyCompare(prev.brightness + 1.0, next.brightness + 1.0)
        || !qFuzzyCompare(prev.hueDegrees + 1.0, next.hueDegrees + 1.0);

    if (prev.realtime != next.realtime) {
        if (!next.realtime)
            d->m_paintPending = false;
        else
            d->m_capturePending = true;
    }
    if (blurChanged)
        d->m_blurPending = true;
    // The capture padding follows the blur footprint, so a changed padding requires a fresh capture.
    if (paddingChanged)
        d->m_capturePending = true;
    if (colorChanged)
        d->m_colorPending = true;

    if (d->m_capturePending || d->m_blurPending || d->m_colorPending)
        d->queueProcessing();
    if (d->m_target)
        d->m_target->update();
}

bool GlassSurface::isEnabled() const {
    return d->m_style.enabled;
}

void GlassSurface::setEnabled(bool enabled) {
    GlassStyle style = d->m_style;
    style.enabled = enabled;
    setGlassStyle(style);
}

qreal GlassSurface::blurRadius() const {
    return d->m_style.blurRadius;
}

void GlassSurface::setBlurRadius(qreal radius) {
    GlassStyle style = d->m_style;
    style.blurRadius = radius;
    setGlassStyle(style);
}

qreal GlassSurface::downsampleRatio() const {
    return d->m_style.downsampleRatio;
}

void GlassSurface::setDownsampleRatio(qreal ratio) {
    GlassStyle style = d->m_style;
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor GlassSurface::tint() const {
    return d->m_style.tint;
}

void GlassSurface::setTint(const QColor& color) {
    GlassStyle style = d->m_style;
    style.tint = color;
    setGlassStyle(style);
}

qreal GlassSurface::saturation() const {
    return d->m_style.saturation;
}

void GlassSurface::setSaturation(qreal saturation) {
    GlassStyle style = d->m_style;
    style.saturation = saturation;
    setGlassStyle(style);
}

qreal GlassSurface::brightness() const {
    return d->m_style.brightness;
}

void GlassSurface::setBrightness(qreal brightness) {
    GlassStyle style = d->m_style;
    style.brightness = brightness;
    setGlassStyle(style);
}

qreal GlassSurface::hueDegrees() const {
    return d->m_style.hueDegrees;
}

void GlassSurface::setHueDegrees(qreal degrees) {
    GlassStyle style = d->m_style;
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool GlassSurface::edgeHighlight() const {
    return d->m_style.edgeHighlight;
}

void GlassSurface::setEdgeHighlight(bool enabled) {
    GlassStyle style = d->m_style;
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor GlassSurface::edgeHighlightColor() const {
    return d->m_style.edgeHighlightColor;
}

void GlassSurface::setEdgeHighlightColor(const QColor& color) {
    GlassStyle style = d->m_style;
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool GlassSurface::isRealtime() const {
    return d->m_style.realtime;
}

void GlassSurface::setRealtime(bool realtime) {
    GlassStyle style = d->m_style;
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassStyle::BlurAlgorithm GlassSurface::blurAlgorithm() const {
    return d->m_style.blurAlgorithm;
}

void GlassSurface::setBlurAlgorithm(GlassStyle::BlurAlgorithm algorithm) {
    GlassStyle style = d->m_style;
    style.blurAlgorithm = algorithm;
    setGlassStyle(style);
}

GlassStyle::BlurOutput GlassSurface::blurOutput() const {
    return d->m_style.blurOutput;
}

void GlassSurface::setBlurOutput(GlassStyle::BlurOutput output) {
    GlassStyle style = d->m_style;
    style.blurOutput = output;
    setGlassStyle(style);
}

GlassStyle::BackdropMode GlassSurface::backdropMode() const {
    return d->m_mode;
}

void GlassSurface::setBackdropMode(GlassStyle::BackdropMode mode) {
    if (d->m_mode == mode)
        return;
    d->m_mode = mode;
    if (d->m_active) {
        d->m_imagePending = false;
        d->m_paintPending = false;
        d->clearCache();
        d->watchBackdrop();
        refreshBackdrop();
    }
}

QWidget* GlassSurface::sourceWidget() const {
    return d->m_widgetSource.sourceWidget();
}

void GlassSurface::setSourceWidget(QWidget* source) {
    if (d->m_widgetSource.sourceWidget() == source)
        return;
    d->m_widgetSource.setSourceWidget(source);
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Widget) {
        d->clearCache();
        d->watchBackdrop();
        refreshBackdrop();
    }
}

bool GlassSurface::addOverlayWidget(QWidget* widget) {
    if (!widget || widget == d->m_target || (d->m_target && d->m_target->isAncestorOf(widget))
        || !d->m_widgetSource.addOverlayWidget(widget))
        return false;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Widget) {
        d->watchBackdrop();
        refreshBackdrop();
    }
    return true;
}

bool GlassSurface::removeOverlayWidget(QWidget* widget) {
    if (!d->m_widgetSource.removeOverlayWidget(widget))
        return false;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Widget) {
        d->watchBackdrop();
        refreshBackdrop();
    }
    return true;
}

void GlassSurface::setBackgroundImage(const QImage& image) {
    if (!d->m_imageSource.setImage(image))
        return;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Image) {
        d->m_imagePending = true;
        d->queueProcessing();
    }
}

void GlassSurface::setBackgroundImage(const QPixmap& pixmap) {
    setBackgroundImage(pixmap.toImage());
}

void GlassSurface::setImageAnchor(QWidget* anchor, const QPoint& origin) {
    d->m_imageSource.setAnchor(anchor, origin);
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Image) {
        d->watchBackdrop();
        refreshBackdrop();
    }
}

QWidget* GlassSurface::backdropOwner() const {
    return d->m_backdropOwner;
}

void GlassSurface::setBackdropOwner(QWidget* owner) {
    if (d->m_backdropOwner == owner)
        return;
    d->m_backdropOwner = owner;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Window) {
        d->watchBackdrop();
        refreshBackdrop();
    }
}

bool GlassSurface::isDesktopCaptureEnabled() const {
    return d->m_desktopCaptureEnabled;
}

void GlassSurface::setDesktopCaptureEnabled(bool enabled) {
    if (d->m_desktopCaptureEnabled == enabled)
        return;
    d->m_desktopCaptureEnabled = enabled;
    if (!enabled)
        clearPopupDesktopBackdrop();
}

bool GlassSurface::preparePopupBackdrop(const QRect& sweptGlobalRect) {
    if (!d->m_target || !d->m_target->isWindow()) {
        clearPopupDesktopBackdrop();
        return false;
    }

    const int padding = d->capturePadding();
    const QRect captureArea = sweptGlobalRect.isEmpty()
        ? d->captureBounds()
        : sweptGlobalRect.adjusted(-padding, -padding, padding, padding);
    if (captureArea.isEmpty()) {
        clearPopupDesktopBackdrop();
        return false;
    }

    QWidget* hostWindow = d->resolveHostWindow();
    if (hostWindow && hostWindow != d->m_target && hostWindow->isVisible() && !hostWindow->isMinimized()) {
        const QRect hostBounds(hostWindow->mapToGlobal(QPoint()), hostWindow->size());
        if (hostBounds.contains(captureArea)) {
            clearPopupDesktopBackdrop();
            return false;
        }
    }

    if (!d->m_desktopCaptureEnabled) {
        clearPopupDesktopBackdrop();
        return false;
    }

    const QImage snapshot = glassdetail::BackdropUtils::captureDesktopRegion(captureArea, d->m_target->devicePixelRatioF());
    if (snapshot.isNull()) {
        clearPopupDesktopBackdrop();
        return false;
    }

    d->m_desktopBackdrop = snapshot;
    d->m_desktopBackdropRect = captureArea;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Window)
        refreshBackdrop();
    return true;
}

void GlassSurface::setPopupDesktopBackdrop(const QImage& image, const QRect& globalRect) {
    if (image.isNull() || globalRect.isEmpty()) {
        clearPopupDesktopBackdrop();
        return;
    }
    d->m_desktopBackdrop = image;
    d->m_desktopBackdropRect = globalRect;
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Window)
        refreshBackdrop();
}

void GlassSurface::clearPopupDesktopBackdrop() {
    if (d->m_desktopBackdrop.isNull() && d->m_desktopBackdropRect.isEmpty())
        return;
    d->m_desktopBackdrop = {};
    d->m_desktopBackdropRect = {};
    if (d->m_active && d->m_mode == GlassStyle::BackdropMode::Window)
        refreshBackdrop();
}

void GlassSurface::setTargetRectProvider(std::function<QRectF()> provider) {
    d->m_targetRectProvider = std::move(provider);
    if (d->m_active)
        refreshBackdrop();
}

void GlassSurface::setRefreshInterval(int milliseconds) {
    const int interval = qBound(16, milliseconds, 60000);
    if (interval == d->m_refreshIntervalMs)
        return;
    d->m_refreshIntervalMs = interval;
    d->m_refreshTimer.setInterval(interval);
    if (d->m_imagePending)
        d->queueProcessing();
}

void GlassSurface::refreshBackdrop() {
    if (!d->m_active)
        return;
    d->m_capturePending = true;
    d->queueProcessing();
}

void GlassSurface::refreshBackdropNow() {
    if (!d->m_active)
        return;
    d->watchBackdrop();
    d->processPending(true);
}

void GlassSurface::paintBackdrop(QPainter& painter, const QRectF& rect, qreal cornerRadius, bool circle) const {
    if (!d->m_style.enabled || rect.isEmpty())
        return;
    paintBackdrop(painter, surfaceShapePath(rect, cornerRadius, circle));
}

void GlassSurface::paintBackdrop(QPainter& painter, const QPainterPath& clipPath) const {
    if (!d->m_style.enabled || !d->m_target || clipPath.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setClipPath(clipPath, Qt::IntersectClip);

    if (!d->m_display.isNull()) {
        const QRect localRect = d->m_frameRect.translated(-d->m_target->mapToGlobal(QPoint()));
        painter.drawImage(localRect, d->m_display, d->m_display.rect());
    }
    if (d->m_style.tint.isValid() && d->m_style.tint.alpha() > 0)
        painter.fillPath(clipPath, d->m_style.tint);

    painter.restore();
}

void GlassSurface::paintEdgeHighlight(QPainter& painter, const QRectF& rect, qreal cornerRadius, qreal borderWidth, bool circle) const {
    if (!d->m_style.enabled || !d->m_style.edgeHighlight
        || !d->m_style.edgeHighlightColor.isValid() || d->m_style.edgeHighlightColor.alpha() <= 0
        || rect.isEmpty())
        return;

    const qreal strokeWidth = borderWidth > 0.0 ? borderWidth : 1.0;
    const qreal inset = strokeWidth / 2.0;
    const QRectF insetRect = rect.adjusted(inset, inset, -inset, -inset);
    if (insetRect.isEmpty())
        return;
    const QPainterPath outline = surfaceShapePath(insetRect, qMax(0.0, cornerRadius - inset), circle);
    paintEdgeHighlight(painter, outline, rect, strokeWidth);
}

void GlassSurface::paintEdgeHighlight(QPainter& painter, const QPainterPath& strokePath, const QRectF& bounds, qreal borderWidth) const {
    if (!d->m_style.enabled || !d->m_style.edgeHighlight
        || !d->m_style.edgeHighlightColor.isValid() || d->m_style.edgeHighlightColor.alpha() <= 0
        || strokePath.isEmpty() || bounds.isEmpty())
        return;

    const qreal strokeWidth = borderWidth > 0.0 ? borderWidth : 1.0;
    QLinearGradient highlight(bounds.topLeft(), bounds.bottomLeft());
    highlight.setColorAt(0.0, d->m_style.edgeHighlightColor);
    highlight.setColorAt(0.55, Qt::transparent);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QBrush(highlight), strokeWidth));
    painter.drawPath(strokePath);
    painter.restore();
}

GlassSurface::Status GlassSurface::status() const {
    return d->m_status;
}

QString GlassSurface::statusMessage() const {
    return d->m_message;
}

QImage GlassSurface::rawBackdrop() const {
    return d->m_raw;
}

QImage GlassSurface::blurredBackdrop() const {
    return d->m_blurred;
}

QImage GlassSurface::displayBackdrop() const {
    return d->m_display;
}

QRect GlassSurface::backdropGlobalRect() const {
    return d->m_frameRect;
}

GlassSurface::Stats GlassSurface::stats() const {
    Stats result = d->m_stats;
    result.cacheBytes = d->m_raw.sizeInBytes();
    if (!d->m_blurred.isNull() && d->m_raw.cacheKey() != d->m_blurred.cacheKey())
        result.cacheBytes += d->m_blurred.sizeInBytes();
    if (!d->m_display.isNull() && d->m_display.cacheKey() != d->m_blurred.cacheKey()
        && d->m_display.cacheKey() != d->m_raw.cacheKey()) {
        result.cacheBytes += d->m_display.sizeInBytes();
    }
    return result;
}

void GlassSurface::resetStats() {
    d->m_stats = {};
}

bool GlassSurface::isActiveGlassWidget(const QWidget* widget) {
    return widget && activeGlassSet().contains(widget);
}

bool GlassSurface::isActiveGlassSubtree(const QWidget* widget) {
    for (; widget; widget = widget->parentWidget()) {
        if (activeGlassSet().contains(widget))
            return true;
        if (widget->isWindow())
            break;
    }
    return false;
}

bool GlassSurface::isRenderingBackdrop() {
    return glassdetail::BackdropUtils::isRenderingBackdrop();
}

void GlassSurface::refreshWindowBackdrops(const QWidget* window) {
    if (!window)
        return;

    const QList<GlassSurface*> surfaces = activeGlassSurfaces().values();
    for (GlassSurface* surface : surfaces) {
        if (!surface || !surface->d || !surface->d->m_active || !surface->d->m_target)
            continue;
        if (surface->d->m_target->window() == window || surface->d->resolveHostWindow() == window)
            surface->refreshBackdrop();
    }
}

bool GlassSurface::eventFilter(QObject* watched, QEvent* event) {
    if (!d->m_active || !d->m_target)
        return QObject::eventFilter(watched, event);

    if (watched == d->m_target) {
        switch (event->type()) {
        case QEvent::Show:
        case QEvent::ParentChange:
            d->watchBackdrop();
            refreshBackdrop();
            break;
        case QEvent::Move:
        case QEvent::Resize:
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        case QEvent::DevicePixelRatioChange:
#endif
            refreshBackdrop();
            break;
        case QEvent::ZOrderChange:
            if (d->m_mode == GlassStyle::BackdropMode::Widget || d->m_mode == GlassStyle::BackdropMode::Window)
                refreshBackdrop();
            break;
        case QEvent::Hide:
            d->m_workTimer.stop();
            break;
        default:
            break;
        }
        return QObject::eventFilter(watched, event);
    }

    const auto entry = d->m_watched.find(watched);
    if (entry == d->m_watched.end() || !entry->widget)
        return QObject::eventFilter(watched, event);

    auto& widget = *entry->widget;
    switch (event->type()) {
    case QEvent::Paint:
        if (d->m_style.realtime && !d->m_paintPending && !d->m_capturePending && entry->paintsBackground
            && !d->m_processing && !glassdetail::BackdropUtils::isRenderingBackdrop()) {
            const QRect dirty = static_cast<QPaintEvent*>(event)->region().boundingRect();
            if (!dirty.isEmpty() && glassdetail::BackdropUtils::stacksBelowTarget(widget, *d->m_target)
                && d->captureBounds().intersects(QRect(widget.mapToGlobal(dirty.topLeft()), dirty.size()))) {
                d->m_paintPending = true;
                d->queueProcessing();
            }
        }
        break;
    case QEvent::ChildAdded:
    case QEvent::ChildPolished:
    case QEvent::ChildRemoved: {
        auto* child = static_cast<QChildEvent*>(event)->child();
        if (entry->paintsBackground && (child->isWidgetType() || d->m_watched.contains(child))) {
            d->m_watchPending = true;
            d->queueProcessing();
        }
        break;
    }
    case QEvent::ParentChange:
    case QEvent::WinIdChange:
        d->m_watchPending = true;
        refreshBackdrop();
        break;
    case QEvent::Move:
    case QEvent::Resize:
    case QEvent::Show:
    case QEvent::Hide:
    case QEvent::ZOrderChange: {
        const auto type = event->type();
        const QRect current = widget.geometry();
        const QRect previous = std::exchange(entry->geometry, current);
        if (type == QEvent::ZOrderChange && d->m_mode == GlassStyle::BackdropMode::Image)
            break;
        if (!entry->paintsBackground || entry->tracksCaptureGeometry) {
            refreshBackdrop();
            break;
        }
        const QPoint offset = widget.mapToGlobal(QPoint()) - current.topLeft();
        const QRect bounds = d->captureBounds();
        const bool checkPrevious = type == QEvent::Move || type == QEvent::Resize || type == QEvent::Hide;
        const bool checkCurrent = type != QEvent::Hide && (type != QEvent::ZOrderChange || widget.isVisible());
        if ((checkPrevious && bounds.intersects(previous.translated(offset)))
            || (checkCurrent && bounds.intersects(current.translated(offset)))) {
            refreshBackdrop();
        }
        break;
    }
    case QEvent::Destroy:
        refreshBackdrop();
        break;
    case QEvent::LayoutRequest:
        if (!widget.layout())
            break;
        [[fallthrough]];
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
        if (entry->paintsBackground && !glassdetail::BackdropUtils::isRenderingBackdrop()
            && glassdetail::BackdropUtils::stacksBelowTarget(widget, *d->m_target)
            && d->captureBounds().intersects(QRect(widget.mapToGlobal(QPoint()), widget.size()))) {
            refreshBackdrop();
        }
        break;
    case QEvent::WindowStateChange:
        refreshBackdrop();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

} // namespace animatedwidgets

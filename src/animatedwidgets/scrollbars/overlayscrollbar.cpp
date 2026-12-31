#include "animatedwidgets/scrollbars/overlayscrollbar.h"

#include "animatedwidgets/scrollbars/internal/scrollbarstylepainter.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QPoint>
#include <QPointer>
#include <QScrollBar>
#include <QWidget>

#include <optional>

namespace animatedwidgets {

struct OverlayScrollBar::Private {
    struct Axis {
        explicit Axis(Qt::Orientation axisOrientation)
            : orientation(axisOrientation)
        {
        }

        Qt::Orientation orientation = Qt::Vertical;
        QPointer<QScrollBar> sourceBar;
        QPointer<ScrollBar> overlayBar;
        bool enabled = false;
        bool hasCustomStyleSheet = false;
        bool syncing = false;
    };

    Private(QAbstractScrollArea& areaWidget, QWidget& hostWidget, BoundsProvider provider)
        : m_area(&areaWidget)
        , m_viewport(areaWidget.viewport())
        , m_host(&hostWidget)
        , m_boundsProvider(std::move(provider))
        , m_vertical(Qt::Vertical)
        , m_horizontal(Qt::Horizontal)
    {
    }

    void attachAxis(OverlayScrollBar* owner, Axis& axis);
    void syncViewportWatcher(OverlayScrollBar* owner);
    void syncAxis(Axis& axis);
    bool isAxisScrollable(const Axis& axis) const;
    int measureBarExtent(const Axis& axis, int maximumExtent) const;
    void applyAxisVisibility(OverlayScrollBar* owner, Axis& axis, quint64 serial, bool visible, const QRect& geometry);
    QRect viewportRectInHost() const;

    QPointer<QAbstractScrollArea> m_area;
    QPointer<QWidget> m_viewport;
    QPointer<QWidget> m_host;
    BoundsProvider m_boundsProvider;

    std::optional<ScrollBarAppearance> m_style;
    RendererPtr m_renderer;
    QString m_customStyleSheet;
    QString m_styleRole;
    QPointer<ThemeManager> m_explicitThemeManager;
    quint64 m_geometrySerial = 0;

    Axis m_vertical;
    Axis m_horizontal;
};

void OverlayScrollBar::Private::attachAxis(OverlayScrollBar* owner, Axis& axis) {
    if (axis.enabled || !m_area || !m_host)
        return;

    const bool vertical = axis.orientation == Qt::Vertical;
    QScrollBar* source = vertical ? m_area->verticalScrollBar() : m_area->horizontalScrollBar();
    if (!source)
        return;

    axis.sourceBar = source;
    if (vertical)
        m_area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    else
        m_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    axis.overlayBar = new ScrollBar(axis.orientation, m_host);
    axis.overlayBar->setFocusPolicy(Qt::NoFocus);
    axis.overlayBar->hide();
    if (ThemeBinding* binding = ThemeBinding::find(axis.overlayBar))
        binding->setAnchorWidget(m_area);

    const QPointer<OverlayScrollBar> ownerGuard(owner);
    if (m_explicitThemeManager)
        axis.overlayBar->setThemeContext(&m_explicitThemeManager->context());
    if (!m_styleRole.isEmpty())
        axis.overlayBar->setStyleRole(m_styleRole);
    if (!ownerGuard || !axis.overlayBar)
        return;

    if (m_style) {
        axis.overlayBar->applyHostAppearance(*m_style);
        if (!ownerGuard || !axis.overlayBar)
            return;
    } else if (auto* styledSource = qobject_cast<ScrollBar*>(source)) {
        axis.overlayBar->applyInheritedBaseStyle(*styledSource);
        if (!ownerGuard || !axis.overlayBar)
            return;
    }
    if (m_renderer) {
        axis.overlayBar->setInheritedBaseRenderer(m_renderer);
    } else if (auto* styledSource = qobject_cast<ScrollBar*>(source)) {
        axis.overlayBar->setInheritedBaseRenderer(styledSource->explicitScrollBarRenderer());
    }
    if (!ownerGuard || !axis.overlayBar)
        return;
    if (!m_customStyleSheet.isNull()) {
        axis.overlayBar->setCustomStyleSheet(m_customStyleSheet);
        axis.hasCustomStyleSheet = !m_customStyleSheet.isEmpty();
    }

    if (auto* styledSource = qobject_cast<ScrollBar*>(source)) {
        QObject::connect(styledSource, &ScrollBar::scrollBarStyleChanged, owner, [owner, this, &axis, styledSource] {
            const QPointer<OverlayScrollBar> guard(owner);
            if (!axis.overlayBar)
                return;
            if (!m_style) {
                axis.overlayBar->applyInheritedBaseStyle(*styledSource);
                if (!guard || !axis.overlayBar)
                    return;
            }
            if (!m_renderer)
                axis.overlayBar->setInheritedBaseRenderer(styledSource->explicitScrollBarRenderer());
            if (guard)
                owner->updateGeometry();
        });
    }

    axis.overlayBar->installEventFilter(owner);

    QObject::connect(source, &QScrollBar::rangeChanged, owner, &OverlayScrollBar::updateGeometry);
    QObject::connect(source, &QScrollBar::valueChanged, owner, [&axis](int value) {
        if (axis.syncing || !axis.overlayBar)
            return;
        axis.syncing = true;
        axis.overlayBar->setValue(value);
        axis.syncing = false;
    });
    QObject::connect(source, &QObject::destroyed, owner, &OverlayScrollBar::updateGeometry);

    QObject::connect(axis.overlayBar, &QScrollBar::valueChanged, owner, [&axis](int value) {
        if (axis.syncing || !axis.sourceBar)
            return;
        axis.syncing = true;
        axis.sourceBar->setValue(value);
        axis.syncing = false;
    });
    QObject::connect(axis.overlayBar, &QScrollBar::sliderPressed, owner, [&axis] {
        if (axis.sourceBar)
            axis.sourceBar->setSliderDown(true);
    });
    QObject::connect(axis.overlayBar, &QScrollBar::sliderReleased, owner, [&axis] {
        if (axis.sourceBar)
            axis.sourceBar->setSliderDown(false);
    });
    QObject::connect(axis.overlayBar, &ScrollBar::scrollBarStyleChanged, owner, &OverlayScrollBar::updateGeometry);

    axis.enabled = true;
}

void OverlayScrollBar::Private::syncAxis(Axis& axis) {
    if (!axis.enabled || !axis.sourceBar || !axis.overlayBar || axis.syncing)
        return;

    axis.syncing = true;
    axis.overlayBar->setRange(axis.sourceBar->minimum(), axis.sourceBar->maximum());
    axis.overlayBar->setPageStep(axis.sourceBar->pageStep());
    axis.overlayBar->setSingleStep(axis.sourceBar->singleStep());
    axis.overlayBar->setInvertedAppearance(axis.sourceBar->invertedAppearance());
    axis.overlayBar->setInvertedControls(axis.sourceBar->invertedControls());
    axis.overlayBar->setValue(axis.sourceBar->value());
    axis.syncing = false;
}

bool OverlayScrollBar::Private::isAxisScrollable(const Axis& axis) const {
    return axis.enabled && axis.sourceBar && axis.overlayBar
        && axis.sourceBar->maximum() > axis.sourceBar->minimum();
}

int OverlayScrollBar::Private::measureBarExtent(const Axis& axis, int maximumExtent) const {
    if (!axis.overlayBar || maximumExtent <= 0)
        return 0;

    axis.overlayBar->ensurePolished();
    int extent = axis.overlayBar->extent();
    if (axis.hasCustomStyleSheet) {
        const QSize hint = axis.overlayBar->sizeHint();
        const int customExtent = axis.orientation == Qt::Vertical ? hint.width() : hint.height();
        if (customExtent > 0)
            extent = customExtent;
    }
    return qBound(1, extent, maximumExtent);
}

void OverlayScrollBar::Private::syncViewportWatcher(OverlayScrollBar* owner) {
    QWidget* liveViewport = m_area ? m_area->viewport() : nullptr;
    if (m_viewport.data() == liveViewport)
        return;
    if (m_viewport && owner)
        m_viewport->removeEventFilter(owner);
    m_viewport = liveViewport;
    if (m_viewport && owner)
        m_viewport->installEventFilter(owner);
}

void OverlayScrollBar::Private::applyAxisVisibility(OverlayScrollBar* owner,
                                                    Axis& axis,
                                                    quint64 serial,
                                                    bool visible,
                                                    const QRect& geometry) {
    const QPointer<OverlayScrollBar> ownerGuard(owner);
    const QPointer<ScrollBar> barGuard(axis.overlayBar);
    if (!ownerGuard || !barGuard)
        return;

    if (visible && geometry.isValid() && !geometry.isEmpty()) {
        if (barGuard->isHidden()) {
            ThemeBinding::ensureCurrent(barGuard.data(), m_area, true);
            if (!ownerGuard || !barGuard)
                return;
            if (m_geometrySerial != serial || axis.overlayBar.data() != barGuard.data())
                return;
        }
        barGuard->setGeometry(geometry);
        if (!ownerGuard || !barGuard)
            return;
        if (m_geometrySerial != serial || axis.overlayBar.data() != barGuard.data())
            return;
        if (barGuard->isHidden()) {
            barGuard->show();
            if (!ownerGuard || !barGuard)
                return;
            if (m_geometrySerial != serial || axis.overlayBar.data() != barGuard.data())
                return;
        }
        barGuard->raise();
    } else if (!barGuard->isHidden()) {
        barGuard->hide();
    }
}

QRect OverlayScrollBar::Private::viewportRectInHost() const {
    if (!m_area || !m_host)
        return QRect();

    QWidget* viewport = m_area->viewport();
    if (viewport && !viewport->size().isEmpty()) {
        if (m_host == m_area)
            return viewport->geometry();
        return QRect(viewport->mapTo(m_host, QPoint(0, 0)), viewport->size());
    }

    if (m_host == m_area)
        return m_area->contentsRect();
    return QRect(m_area->mapTo(m_host, QPoint(0, 0)), m_area->size());
}

OverlayScrollBar* OverlayScrollBar::installOn(QAbstractScrollArea& area,
                                              Qt::Orientations orientations,
                                              QWidget* host,
                                              BoundsProvider boundsProvider) {
    if (auto* existing = find(area)) {
        if (boundsProvider)
            existing->setBoundsProvider(std::move(boundsProvider));
        existing->enableOrientations(orientations);
        existing->updateGeometry();
        return existing;
    }

    if (!(orientations & (Qt::Vertical | Qt::Horizontal)))
        return nullptr;

    return new OverlayScrollBar(area, orientations, host ? *host : area, std::move(boundsProvider));
}

OverlayScrollBar* OverlayScrollBar::find(const QAbstractScrollArea& area) {
    return area.findChild<OverlayScrollBar*>(QString(), Qt::FindDirectChildrenOnly);
}

OverlayScrollBar::OverlayScrollBar(QAbstractScrollArea& area,
                                   Qt::Orientations orientations,
                                   QWidget& host,
                                   BoundsProvider boundsProvider)
    : QObject(&area)
    , d(new Private(area, host, std::move(boundsProvider)))
{
    area.installEventFilter(this);
    if (d->m_viewport)
        d->m_viewport->installEventFilter(this);
    if (&host != &area)
        host.installEventFilter(this);

    enableOrientations(orientations);
    updateGeometry();
}

OverlayScrollBar::~OverlayScrollBar() {
    if (d->m_area)
        d->m_area->removeEventFilter(this);
    if (d->m_viewport)
        d->m_viewport->removeEventFilter(this);
    if (d->m_host && d->m_host != d->m_area)
        d->m_host->removeEventFilter(this);

    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar) {
            axis->overlayBar->removeEventFilter(this);
            delete axis->overlayBar;
        }
    }
}

Qt::Orientations OverlayScrollBar::orientations() const {
    Qt::Orientations result;
    if (d->m_vertical.enabled)
        result |= Qt::Vertical;
    if (d->m_horizontal.enabled)
        result |= Qt::Horizontal;
    return result;
}

ScrollBar* OverlayScrollBar::verticalScrollBar() const {
    return d->m_vertical.overlayBar;
}

ScrollBar* OverlayScrollBar::horizontalScrollBar() const {
    return d->m_horizontal.overlayBar;
}

void OverlayScrollBar::setScrollBarStyle(const ScrollBarAppearance& style) {
    d->m_style = style;
    const QPointer<OverlayScrollBar> selfGuard(this);
    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar)
            axis->overlayBar->applyHostAppearance(style);
        if (!selfGuard)
            return;
    }
    updateGeometry();
}

void OverlayScrollBar::setScrollBarRenderer(const RendererPtr& renderer) {
    d->m_renderer = renderer;
    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar)
            axis->overlayBar->setInheritedBaseRenderer(renderer);
    }
}

OverlayScrollBar::RendererPtr OverlayScrollBar::scrollBarRenderer() const {
    return d->m_renderer ? d->m_renderer : ScrollBarStylePainter::defaultRenderer();
}

void OverlayScrollBar::resetScrollBarRenderer() {
    d->m_renderer.clear();
    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar)
            axis->overlayBar->setInheritedBaseRenderer({});
    }
}

QString OverlayScrollBar::styleRole() const {
    return d->m_styleRole;
}

void OverlayScrollBar::setStyleRole(const QString& role) {
    if (d->m_styleRole == role)
        return;
    d->m_styleRole = role;
    const QPointer<OverlayScrollBar> selfGuard(this);
    if (d->m_vertical.overlayBar) {
        d->m_vertical.overlayBar->setStyleRole(d->m_styleRole);
        if (!selfGuard)
            return;
    }
    if (d->m_horizontal.overlayBar)
        d->m_horizontal.overlayBar->setStyleRole(d->m_styleRole);
}

ThemeContext* OverlayScrollBar::themeContext() const {
    if (d->m_explicitThemeManager)
        return &d->m_explicitThemeManager->context();
    if (d->m_vertical.overlayBar)
        return d->m_vertical.overlayBar->themeContext();
    if (d->m_horizontal.overlayBar)
        return d->m_horizontal.overlayBar->themeContext();
    return &ThemeContext::defaultContext();
}

void OverlayScrollBar::setThemeContext(ThemeContext* context) {
    d->m_explicitThemeManager = context ? &context->themeManager() : nullptr;
    const QPointer<OverlayScrollBar> selfGuard(this);
    auto currentContext = [this]() -> ThemeContext* {
        return d->m_explicitThemeManager ? &d->m_explicitThemeManager->context() : nullptr;
    };
    if (d->m_vertical.overlayBar) {
        d->m_vertical.overlayBar->setThemeContext(currentContext());
        if (!selfGuard)
            return;
    }
    if (d->m_horizontal.overlayBar)
        d->m_horizontal.overlayBar->setThemeContext(currentContext());
}

void OverlayScrollBar::resetThemeOverrides() {
    d->m_style.reset();
    d->m_renderer.clear();
    const QPointer<OverlayScrollBar> selfGuard(this);
    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (!axis->overlayBar)
            continue;
        axis->overlayBar->applyHostAppearance(ScrollBarAppearance{});
        if (!selfGuard)
            return;
        if (!axis->overlayBar)
            continue;
        if (auto* styledSource = qobject_cast<ScrollBar*>(axis->sourceBar)) {
            axis->overlayBar->applyInheritedBaseStyle(*styledSource);
            if (!selfGuard)
                return;
            if (!axis->overlayBar)
                continue;
            axis->overlayBar->setInheritedBaseRenderer(styledSource->explicitScrollBarRenderer());
        } else {
            axis->overlayBar->setInheritedBaseRenderer({});
        }
    }
    if (selfGuard)
        updateGeometry();
}

void OverlayScrollBar::setCustomStyleSheet(const QString& styleSheet) {
    d->m_customStyleSheet = styleSheet.isNull() ? QStringLiteral("") : styleSheet;
    for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar) {
            axis->overlayBar->setCustomStyleSheet(d->m_customStyleSheet);
            axis->hasCustomStyleSheet = !d->m_customStyleSheet.isEmpty();
        }
    }
    updateGeometry();
}

void OverlayScrollBar::setBoundsProvider(BoundsProvider boundsProvider) {
    d->m_boundsProvider = std::move(boundsProvider);
    updateGeometry();
}

void OverlayScrollBar::updateGeometry() {
    const QPointer<OverlayScrollBar> selfGuard(this);
    const quint64 serial = ++d->m_geometrySerial;
    d->syncViewportWatcher(this);

    const bool areaReady = d->m_area && d->m_host && !d->m_area->isHidden()
        && d->m_area->width() > 0 && d->m_area->height() > 0;
    if (areaReady) {
        d->syncAxis(d->m_vertical);
        d->syncAxis(d->m_horizontal);
    }
    const QRect viewportRect = areaReady ? d->viewportRectInHost() : QRect();
    const QRect bounds = !areaReady ? QRect()
        : d->m_boundsProvider ? d->m_boundsProvider()
        : (d->m_host == d->m_area ? viewportRect : d->m_host->contentsRect());

    const bool canShow = areaReady && !bounds.isEmpty() && !viewportRect.isEmpty();
    const bool showVertical = canShow && d->isAxisScrollable(d->m_vertical);
    const bool showHorizontal = canShow && d->isAxisScrollable(d->m_horizontal);

    const int verticalWidth = showVertical ? d->measureBarExtent(d->m_vertical, bounds.width()) : 0;
    const int horizontalHeight = showHorizontal ? d->measureBarExtent(d->m_horizontal, bounds.height()) : 0;
    const bool rightToLeft = d->m_host && d->m_host->layoutDirection() == Qt::RightToLeft;

    QRect verticalRect;
    if (showVertical && verticalWidth > 0) {
        const int top = qMax(bounds.top(), viewportRect.top());
        int bottom = qMin(bounds.bottom(), viewportRect.bottom());
        if (showHorizontal)
            bottom -= horizontalHeight;

        const int height = bottom - top + 1;
        if (height > 0) {
            const int handleThickness = qBound(1, d->m_vertical.overlayBar->handleThickness(), verticalWidth);
            const int leadingInset = (verticalWidth - handleThickness) / 2;
            int x = rightToLeft ? bounds.left() : (bounds.right() + 1 - verticalWidth);

            if (!d->m_vertical.hasCustomStyleSheet && d->m_area != d->m_host) {
                if (rightToLeft) {
                    const int marginGap = viewportRect.left() - bounds.left();
                    if (marginGap >= handleThickness) {
                        const int handleLeft = bounds.left() + (marginGap - handleThickness + 1) / 2;
                        x = handleLeft - leadingInset;
                    }
                } else {
                    const int marginGap = bounds.right() - viewportRect.right();
                    if (marginGap >= handleThickness) {
                        const int handleLeft = viewportRect.right() + 1 + (marginGap - handleThickness) / 2;
                        x = handleLeft - leadingInset;
                    }
                }
            }
            verticalRect = QRect(x, top, verticalWidth, height);
        }
    }

    QRect horizontalRect;
    if (showHorizontal && horizontalHeight > 0) {
        int left = qMax(bounds.left(), viewportRect.left());
        int right = qMin(bounds.right(), viewportRect.right());
        if (showVertical) {
            if (rightToLeft)
                left += verticalWidth;
            else
                right -= verticalWidth;
        }

        const int width = right - left + 1;
        if (width > 0) {
            const int handleThickness = qBound(1, d->m_horizontal.overlayBar->handleThickness(), horizontalHeight);
            const int leadingInset = (horizontalHeight - handleThickness) / 2;
            int y = bounds.bottom() + 1 - horizontalHeight;

            if (!d->m_horizontal.hasCustomStyleSheet && d->m_area != d->m_host) {
                const int marginGap = bounds.bottom() - viewportRect.bottom();
                if (marginGap >= handleThickness) {
                    const int handleTop = viewportRect.bottom() + 1 + (marginGap - handleThickness) / 2;
                    y = handleTop - leadingInset;
                }
            }
            horizontalRect = QRect(left, y, width, horizontalHeight);
        }
    }

    d->applyAxisVisibility(this, d->m_vertical, serial, showVertical && !verticalRect.isEmpty(), verticalRect);
    if (!selfGuard || d->m_geometrySerial != serial)
        return;
    d->applyAxisVisibility(this, d->m_horizontal, serial, showHorizontal && !horizontalRect.isEmpty(), horizontalRect);
}

bool OverlayScrollBar::containsGlobal(const QPoint& globalPos) const {
    for (const auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar && axis->overlayBar->isVisible()
            && axis->overlayBar->rect().contains(axis->overlayBar->mapFromGlobal(globalPos)))
            return true;
    }
    return false;
}

bool OverlayScrollBar::isDragging() const {
    for (const auto* axis : {&d->m_vertical, &d->m_horizontal}) {
        if (axis->overlayBar && axis->overlayBar->isSliderDown())
            return true;
    }
    return false;
}

bool OverlayScrollBar::eventFilter(QObject* watched, QEvent* event) {
    if ((watched == d->m_vertical.overlayBar || watched == d->m_horizontal.overlayBar)
        && event->type() == QEvent::Wheel && d->m_area && d->m_area->viewport()) {
        QCoreApplication::sendEvent(d->m_area->viewport(), event);
        return true;
    }

    if (watched == d->m_area || watched == d->m_viewport || watched == d->m_host) {
        switch (event->type()) {
            case QEvent::ParentChange: {
                const QPointer<OverlayScrollBar> selfGuard(this);
                for (auto* axis : {&d->m_vertical, &d->m_horizontal}) {
                    if (axis->overlayBar) {
                        if (ThemeBinding* binding = ThemeBinding::find(axis->overlayBar)) {
                            binding->markLocalDirty();
                            binding->refreshContextBinding();
                            if (axis->overlayBar->isVisible())
                                binding->syncNow(true);
                        }
                    }
                    if (!selfGuard)
                        return false;
                }
                updateGeometry();
                break;
            }
            case QEvent::Move:
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::Hide:
            case QEvent::LayoutRequest:
            case QEvent::LayoutDirectionChange:
            case QEvent::StyleChange:
                updateGeometry();
                break;
            default:
                break;
        }
    }
    return QObject::eventFilter(watched, event);
}

void OverlayScrollBar::enableOrientations(Qt::Orientations orientations) {
    if (orientations.testFlag(Qt::Vertical))
        d->attachAxis(this, d->m_vertical);
    if (orientations.testFlag(Qt::Horizontal))
        d->attachAxis(this, d->m_horizontal);
}

} // namespace animatedwidgets

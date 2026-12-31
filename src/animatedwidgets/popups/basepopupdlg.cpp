#include "animatedwidgets/popups/basepopupdlg.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/glass/glasssurface.h"
#include <QPointer>

#include "animatedwidgets/popups/fadeslidepopupanimation.h"
#include "animatedwidgets/popups/popupanimation.h"
#include "animatedwidgets/shadow/shadowsurfacepaintoption.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QHoverEvent>
#include <QScreen>
#include <QShowEvent>
#include <QTimer>
#include <QWindow>

namespace animatedwidgets {

struct BasePopupDlg::Private {
    QRect m_anchorRect;
    QPoint m_initPos;
    QPoint m_anchorOffset;
    QPointer<QWidget> m_anchorTarget;
    QPointer<QWidget> m_themeAnchor;
    mutable SurfaceFillPainter::Cache m_fillCache;
    bool m_usesBaseSurface = false;
    Qt::Edge m_requestedEdge = Qt::TopEdge;
    Qt::Alignment m_requestedAlign = Qt::AlignHCenter;
    bool m_keepInsideHostWindow = true;
    bool m_placedBeforeShow = false;
    bool m_hasPlacementRequest = false;
    bool m_hasAnchorRect = false;
    bool m_closing = false;
    bool m_reallyClose = false;
    bool m_hideAnimationStarted = false;
    int m_hideGeneration = 0;
    int m_showGeneration = 0;
    QPointer<PopupAnimation> m_animation;
};

BasePopupDlg::BasePopupDlg(QWidget* parent)
    : BasePopupDlg(parent, false)
{
}

BasePopupDlg::BasePopupDlg(QWidget* parent, bool deferThemeInit)
    : ShadowWidget(parent, true)
    , d(new Private)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlags(windowFlags() | Qt::Popup | Qt::WindowStaysOnTopHint | Qt::NoDropShadowWindowHint | Qt::FramelessWindowHint);
    setPopupAnimation(new FadeSlidePopupAnimation);
    if (!deferThemeInit) {
        d->m_usesBaseSurface = true;
        initThemeBinding();
    }
}

WidgetThemeSpec BasePopupDlg::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("Popup"), QStringLiteral("ShadowWidget")};
    spec.handlesShadowBuiltIn = true;
    spec.supportedStates = StateSet(StyleState::Disabled);
    spec.semanticBindings = StyleResolverV2::standardPopupBindings(QStringLiteral("Popup"));
    spec.derivableProperties = QStringList{};
    return spec;
}

QString BasePopupDlg::themeFamily() const {
    return QStringLiteral("popup");
}

QWidget* BasePopupDlg::anchorWidget() const {
    return d->m_themeAnchor ? d->m_themeAnchor.data() : d->m_anchorTarget.data();
}

void BasePopupDlg::setAnchorWidget(QWidget* anchor) {
    d->m_themeAnchor = anchor;
    setThemeAnchorWidget(anchorWidget());
}

void BasePopupDlg::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    defaults.style.setProperty(StylePropertyNames::cornerRadius(), shadowCornerRadius());
}

void BasePopupDlg::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2&, bool,
                                     bool& geometryChanged, bool& visualChanged) {
    d->m_fillCache.clear();
    visualChanged = true;
    geometryChanged = true;
    setShadowCornerRadius(qMax(0, target.cornerRadius(shadowCornerRadius())));
}

void BasePopupDlg::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    ShadowWidget::initLayoutOption(option);
    if (!d->m_usesBaseSurface)
        return;
    const StateSet states = currentStyleStates();
    option.kind = ShadowSurfaceKind::Popup;
    option.borderWidth = qMax(0, qRound(resolvedStyle().borderWidth(states, 1.0)));
    option.borderVisible = option.borderWidth > 0 && resolvedStyle().borderColor(states).isValid();
}

void BasePopupDlg::initPaintOption(ShadowSurfacePaintOption& option) const {
    ShadowWidget::initPaintOption(option);
    if (!d->m_usesBaseSurface)
        return;
    const StateSet states = currentStyleStates();
    option.surface.useSurfaceFill = resolvedStyle().property(StylePropertyNames::backgroundColor(), states).isValid();
    option.surface.backgroundFill = resolvedStyle().backgroundFill(states);
    if (option.surface.backgroundFill.type() == SurfaceFill::Type::Solid)
        option.surface.arrowColor = option.surface.backgroundFill.solidColor();
    option.surface.drawBorder = option.borderVisible;
    option.surface.border = resolvedStyle().borderColor(states);
}

SurfaceFillPainter::Cache* BasePopupDlg::surfaceFillCache() const {
    return &d->m_fillCache;
}

void BasePopupDlg::onThemeEnabledChanged() {
    if (!d->m_usesBaseSurface)
        return;
    d->m_fillCache.clear();
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

void BasePopupDlg::onThemeGeometryChanged() {
    if (isVisible())
        updatePopupPlacement();
}

BasePopupDlg::~BasePopupDlg() {
    if (d->m_animation)
        d->m_animation->stop();
}

void BasePopupDlg::moveTo(const QPoint& pos, Qt::Edge edgeAlign, Qt::Alignment posAlign) {
    d->m_anchorTarget = nullptr;
    setThemeAnchorWidget(anchorWidget());
    d->m_initPos = pos;
    d->m_hasPlacementRequest = true;
    d->m_hasAnchorRect = false;
    d->m_requestedEdge = edgeAlign;
    d->m_requestedAlign = posAlign;
    arrowEdgeAlign = edgeAlign;
    arrowPosAlign = posAlign;
}

void BasePopupDlg::moveToTargetBottom(const QWidget* target, Qt::Alignment posAlign, int yOffset) {
    moveToTarget(target, Qt::TopEdge, posAlign, QPoint(0, yOffset));
}

void BasePopupDlg::moveToTargetTop(const QWidget* target, Qt::Alignment posAlign, int yOffset) {
    moveToTarget(target, Qt::BottomEdge, posAlign, QPoint(0, yOffset));
}

void BasePopupDlg::moveToTargetLeft(const QWidget* target, Qt::Alignment posAlign, int xOffset) {
    moveToTarget(target, Qt::RightEdge, posAlign, QPoint(xOffset, 0));
}

void BasePopupDlg::moveToTargetRight(const QWidget* target, Qt::Alignment posAlign, int xOffset) {
    moveToTarget(target, Qt::LeftEdge, posAlign, QPoint(xOffset, 0));
}

void BasePopupDlg::moveToTarget(const QWidget* target, Qt::Edge edgeAlign, Qt::Alignment posAlign, const QPoint& offset) {
    if (!target)
        return;
    d->m_anchorTarget = const_cast<QWidget*>(target);
    setThemeAnchorWidget(anchorWidget());
    moveToTargetRect(QRect(target->mapToGlobal(QPoint()), target->size()), edgeAlign, posAlign, offset);
}

void BasePopupDlg::moveToTargetBottom(const QRect& rect, Qt::Alignment posAlign, int yOffset) {
    d->m_anchorTarget = nullptr;
    setThemeAnchorWidget(anchorWidget());
    moveToTargetRect(rect, Qt::TopEdge, posAlign, QPoint(0, yOffset));
}

void BasePopupDlg::moveToTargetTop(const QRect& rect, Qt::Alignment posAlign, int yOffset) {
    d->m_anchorTarget = nullptr;
    setThemeAnchorWidget(anchorWidget());
    moveToTargetRect(rect, Qt::BottomEdge, posAlign, QPoint(0, yOffset));
}

void BasePopupDlg::moveToTargetLeft(const QRect& rect, Qt::Alignment posAlign, int xOffset) {
    d->m_anchorTarget = nullptr;
    setThemeAnchorWidget(anchorWidget());
    moveToTargetRect(rect, Qt::RightEdge, posAlign, QPoint(xOffset, 0));
}

void BasePopupDlg::moveToTargetRight(const QRect& rect, Qt::Alignment posAlign, int xOffset) {
    d->m_anchorTarget = nullptr;
    setThemeAnchorWidget(anchorWidget());
    moveToTargetRect(rect, Qt::LeftEdge, posAlign, QPoint(xOffset, 0));
}

void BasePopupDlg::moveToTargetRect(const QRect& rect, Qt::Edge edge, Qt::Alignment alignment, const QPoint& offset) {
    if (!rect.isValid())
        return;
    d->m_anchorRect = rect;
    d->m_anchorOffset = offset;
    d->m_hasPlacementRequest = true;
    d->m_hasAnchorRect = true;
    d->m_requestedEdge = edge;
    d->m_requestedAlign = alignment;
    arrowEdgeAlign = edge;
    arrowPosAlign = alignment;
    d->m_initPos = calcAnchorPoint(arrowEdgeAlign, arrowPosAlign);
}

PopupAnimation* BasePopupDlg::popupAnimation() const {
    return d->m_animation;
}

void BasePopupDlg::setPopupAnimation(PopupAnimation* animation) {
    if (d->m_animation == animation)
        return;
    if (d->m_animation) {
        d->m_animation->stop();
        delete d->m_animation;
    }
    d->m_animation = animation;
    if (d->m_animation)
        d->m_animation->setParent(this);
    if (d->m_closing && d->m_hideAnimationStarted)
        startHideAnimation();
}

bool BasePopupDlg::keepInsideHostWindow() const {
    return d->m_keepInsideHostWindow;
}

void BasePopupDlg::setKeepInsideHostWindow(bool enabled) {
    if (d->m_keepInsideHostWindow == enabled)
        return;
    d->m_keepInsideHostWindow = enabled;
    updatePopupPlacement();
}

void BasePopupDlg::setVisible(bool visible) {
    if (visible && !isVisible()) {
        // Synchronize effective theme before shadow expansion and anchor placement (R2/§5.2).
        if (!ensureThemeCurrent(true))
            return;
        ensureShadowSizeExpanded();
        placePopup();
        d->m_placedBeforeShow = true;
        if (effects()->isGlassEnabled()) {
            const QRect targetGeometry = geometry();
            const QRect startGeometry = d->m_animation
                ? d->m_animation->startGeometry(this, arrowEdgeAlign, targetGeometry)
                : targetGeometry;
            const QRect sweptBody = bodyRectForPopupRect(targetGeometry).united(bodyRectForPopupRect(startGeometry));
            // Capture before the native window becomes visible so screen capture never includes this popup.
            if (GlassSurface* glass = effects()->glassSurface())
                glass->preparePopupBackdrop(sweptBody);
            else
                return;
        }
    } else if (!visible) {
        d->m_placedBeforeShow = false;
        if (GlassSurface* glass = effects()->glassSurface(false))
            glass->clearPopupDesktopBackdrop();
    }
    ShadowWidget::setVisible(visible);
}

void BasePopupDlg::startHideAnimation() {
    d->m_hideAnimationStarted = true;
    const int generation = ++d->m_hideGeneration;
    if (d->m_animation) {
        d->m_animation->hide(this, arrowEdgeAlign, [this, generation] { finishClose(generation); });
    } else {
        finishClose(generation);
    }
}

void BasePopupDlg::finishClose(int generation) {
    QTimer::singleShot(0, this, [this, generation] {
        if (!d->m_closing || d->m_reallyClose || generation != d->m_hideGeneration)
            return;
        d->m_reallyClose = true;
        close();
    });
}

void BasePopupDlg::resizeEvent(QResizeEvent* event) {
    ShadowWidget::resizeEvent(event);
}

QPoint BasePopupDlg::calcAnchorPoint(Qt::Edge edge, Qt::Alignment alignment) const {
    if (!d->m_hasAnchorRect)
        return d->m_initPos;

    if (edge == Qt::TopEdge || edge == Qt::BottomEdge) {
        const int x = alignment & Qt::AlignHCenter ? d->m_anchorRect.center().x()
                : alignment & Qt::AlignRight ? d->m_anchorRect.right() + 1 : d->m_anchorRect.left();
        const int y = edge == Qt::TopEdge ? d->m_anchorRect.bottom() + 1 + d->m_anchorOffset.y()
                                           : d->m_anchorRect.top() - d->m_anchorOffset.y();
        return QPoint(x, y);
    }

    const int y = alignment & Qt::AlignVCenter ? d->m_anchorRect.center().y()
            : alignment & Qt::AlignBottom ? d->m_anchorRect.bottom() + 1 : d->m_anchorRect.top();
    const int x = edge == Qt::LeftEdge ? d->m_anchorRect.right() + 1 + d->m_anchorOffset.x()
                                        : d->m_anchorRect.left() - d->m_anchorOffset.x();
    return QPoint(x, y);
}

QRect BasePopupDlg::calcPopupRect(Qt::Edge edge, Qt::Alignment alignment) const {
    const QPoint anchor = calcAnchorPoint(edge, alignment);
    const QMargins margins = shadowMargins();
    int x = anchor.x();
    int y = anchor.y();
    if (edge == Qt::TopEdge || edge == Qt::BottomEdge) {
        y += edge == Qt::TopEdge ? -margins.top() : -height() + margins.bottom();
        x += alignment & Qt::AlignHCenter ? -width() / 2
                : alignment & Qt::AlignRight ? -width() + margins.right() : -margins.left();
    } else {
        x += edge == Qt::LeftEdge ? -margins.left() : -width() + margins.right();
        y += alignment & Qt::AlignVCenter ? -height() / 2
                : alignment & Qt::AlignBottom ? -height() + margins.bottom() : -margins.top();
    }
    return QRect(QPoint(x, y), size());
}

QRect BasePopupDlg::bodyRectForPopupRect(const QRect& popupRect) const {
    const QMargins margins = shadowMargins();
    return popupRect.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
}

QRect BasePopupDlg::screenAvailableRectForPlacement() const {
    QScreen* screen = d->m_hasPlacementRequest
        ? QGuiApplication::screenAt(calcAnchorPoint(d->m_requestedEdge, d->m_requestedAlign)) : nullptr;
    if (!screen && d->m_anchorTarget)
        screen = d->m_anchorTarget->screen();
    if (!screen && parentWidget())
        screen = parentWidget()->screen();
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    return screen ? screen->availableGeometry() : QRect();
}

QRect BasePopupDlg::hostWindowRectForPlacement(const QRect& screenRect) const {
    const auto resolveHost = [this](QWidget* probe) -> QWidget* {
        while (probe) {
            QWidget* candidate = probe->window();
            if (candidate && candidate != this) {
                if (!candidate->windowFlags().testFlag(Qt::Popup) && !candidate->windowFlags().testFlag(Qt::Tool))
                    return candidate;
                if (!candidate->parentWidget())
                    return candidate;
                probe = candidate->parentWidget();
                continue;
            }
            probe = probe->parentWidget();
        }
        return nullptr;
    };

    QWidget* host = resolveHost(effects()->glassBackdropOwner());
    if (!host)
        host = resolveHost(d->m_anchorTarget);
    if (!host)
        host = resolveHost(parentWidget());
    if (!host || host == this || !host->isVisible() || host->isMinimized() || host->size().isEmpty())
        return {};

    const QRect hostRect(host->mapToGlobal(QPoint()), host->size());
    return screenRect.isEmpty() ? hostRect : hostRect.intersected(screenRect);
}

void BasePopupDlg::resolveEdgeAndAlign(const QRect& bounds, bool bodyOnly, Qt::Edge& edgeAlign, Qt::Alignment& posAlign) const {
    if (bounds.isEmpty())
        return;

    const auto rectFor = [this, bodyOnly](Qt::Edge edge, Qt::Alignment alignment) {
        const QRect popupRect = calcPopupRect(edge, alignment);
        return bodyOnly ? bodyRectForPopupRect(popupRect) : popupRect;
    };
    const auto fitsHorizontally = [&bounds](const QRect& rect) {
        return rect.left() >= bounds.left() && rect.right() <= bounds.right();
    };
    const auto fitsVertically = [&bounds](const QRect& rect) {
        return rect.top() >= bounds.top() && rect.bottom() <= bounds.bottom();
    };

    auto rect = rectFor(edgeAlign, posAlign);
    if (edgeAlign == Qt::TopEdge || edgeAlign == Qt::BottomEdge) {
        const bool overflowDown = rect.bottom() > bounds.bottom();
        const bool overflowUp = rect.top() < bounds.top();
        if ((edgeAlign == Qt::TopEdge && overflowDown) || (edgeAlign == Qt::BottomEdge && overflowUp)) {
            const auto flippedEdge = edgeAlign == Qt::TopEdge ? Qt::BottomEdge : Qt::TopEdge;
            const auto flippedRect = rectFor(flippedEdge, posAlign);
            if (fitsVertically(flippedRect)) {
                edgeAlign = flippedEdge;
                rect = flippedRect;
            } else if (!bodyOnly) {
                const int belowSpace = qMax(0, bounds.bottom() - calcAnchorPoint(Qt::TopEdge, posAlign).y());
                const int aboveSpace = qMax(0, calcAnchorPoint(Qt::BottomEdge, posAlign).y() - bounds.top());
                if (aboveSpace != belowSpace) {
                    edgeAlign = aboveSpace > belowSpace ? Qt::BottomEdge : Qt::TopEdge;
                    rect = rectFor(edgeAlign, posAlign);
                }
            }
        }

        if (!fitsHorizontally(rect)) {
            const Qt::Alignment preferred = rect.right() > bounds.right() ? Qt::AlignRight : Qt::AlignLeft;
            if (fitsHorizontally(rectFor(edgeAlign, preferred)))
                posAlign = preferred;
        }
        return;
    }

    const bool overflowRight = rect.right() > bounds.right();
    const bool overflowLeft = rect.left() < bounds.left();
    if ((edgeAlign == Qt::LeftEdge && overflowRight) || (edgeAlign == Qt::RightEdge && overflowLeft)) {
        const auto flippedEdge = edgeAlign == Qt::LeftEdge ? Qt::RightEdge : Qt::LeftEdge;
        const auto flippedRect = rectFor(flippedEdge, posAlign);
        if (fitsHorizontally(flippedRect)) {
            edgeAlign = flippedEdge;
            rect = flippedRect;
        } else if (!bodyOnly) {
            const int rightSpace = qMax(0, bounds.right() - calcAnchorPoint(Qt::LeftEdge, posAlign).x());
            const int leftSpace = qMax(0, calcAnchorPoint(Qt::RightEdge, posAlign).x() - bounds.left());
            if (leftSpace != rightSpace) {
                edgeAlign = leftSpace > rightSpace ? Qt::RightEdge : Qt::LeftEdge;
                rect = rectFor(edgeAlign, posAlign);
            }
        }
    }

    if (!fitsVertically(rect)) {
        const Qt::Alignment preferred = rect.bottom() > bounds.bottom() ? Qt::AlignBottom : Qt::AlignTop;
        if (fitsVertically(rectFor(edgeAlign, preferred)))
            posAlign = preferred;
    }
}

void BasePopupDlg::placePopup() {
    if (d->m_hasPlacementRequest) {
        auto edgeAlign = d->m_requestedEdge;
        auto posAlign = d->m_requestedAlign;
        const QRect screenRect = screenAvailableRectForPlacement();
        const auto screenPosition = [&screenRect](const QRect& rect) {
            const int x = rect.width() <= screenRect.width()
                ? qBound(screenRect.left(), rect.x(), screenRect.right() - rect.width() + 1) : screenRect.left();
            const int y = rect.height() <= screenRect.height()
                ? qBound(screenRect.top(), rect.y(), screenRect.bottom() - rect.height() + 1) : screenRect.top();
            return QPoint(x, y);
        };

        const QRect hostRect = d->m_keepInsideHostWindow ? hostWindowRectForPlacement(screenRect) : QRect();
        if (hostRect.isEmpty()) {
            resolveEdgeAndAlign(screenRect, false, edgeAlign, posAlign);
        } else {
            auto candidateEdge = edgeAlign;
            auto candidateAlign = posAlign;
            resolveEdgeAndAlign(hostRect, true, candidateEdge, candidateAlign);

            const QRect candidate = calcPopupRect(candidateEdge, candidateAlign);
            const QRect onScreen(screenPosition(candidate), candidate.size());
            if (hostRect.contains(bodyRectForPopupRect(candidate))
                && hostRect.contains(bodyRectForPopupRect(onScreen))) {
                edgeAlign = candidateEdge;
                posAlign = candidateAlign;
            }
        }

        arrowEdgeAlign = edgeAlign;
        arrowPosAlign = posAlign;
        move(screenPosition(calcPopupRect(edgeAlign, posAlign)));
    } else {
        QScreen* screen = qApp->activeWindow() && qApp->activeWindow()->windowHandle()
                ? qApp->activeWindow()->windowHandle()->screen() : QGuiApplication::primaryScreen();
        if (screen)
            move(screen->geometry().center() - QPoint(width() / 2, height() / 2));
    }
}

void BasePopupDlg::updatePopupPlacement() {
    if (!isVisible() || d->m_closing || !d->m_hasPlacementRequest)
        return;
    stopShowAnimation();
    placePopup();
}

void BasePopupDlg::stopShowAnimation() {
    if (d->m_closing)
        return;
    ++d->m_showGeneration;
    if (d->m_animation)
        d->m_animation->stop();
    setWindowOpacity(1.0);
}

void BasePopupDlg::showEvent(QShowEvent* event) {
    if (!d->m_placedBeforeShow)
        placePopup();
    d->m_placedBeforeShow = false;
    const int generation = ++d->m_showGeneration;
    const QRect targetGeometry = geometry();
    const Qt::Edge targetEdge = arrowEdgeAlign;
    if (d->m_animation)
        d->m_animation->prepareShow(this, targetEdge, targetGeometry);
    ShadowWidget::showEvent(event);
    if (effects()->isGlassEnabled()) {
        if (GlassSurface* glass = effects()->glassSurface())
            glass->refreshBackdropNow();
    }
    QTimer::singleShot(0, this, [this, targetEdge, targetGeometry, generation] {
        if (isVisible() && !d->m_closing && d->m_animation && generation == d->m_showGeneration)
            d->m_animation->show(this, targetEdge, targetGeometry, [] {});
    });
    if (!(windowFlags() & Qt::WindowDoesNotAcceptFocus)) {
        activateWindow();
        setFocus();
    }
}

void BasePopupDlg::closeEvent(QCloseEvent* event) {
    if (d->m_reallyClose) {
        emit popClosed();
        ShadowWidget::closeEvent(event);
        d->m_reallyClose = false;
        if (auto* parent = parentWidget()) {
            const QPoint localPos = parent->mapFromGlobal(QCursor::pos());
            if (!parent->rect().contains(localPos)) {
                QHoverEvent leave(QEvent::Leave, QPointF(), QPointF());
                QCoreApplication::sendEvent(parent, &leave);
                parent->update();
            }
        }
        return;
    }
    event->ignore();
    if (d->m_closing)
        return;
    d->m_closing = true;
    emit closeRequested();
    if (!d->m_hideAnimationStarted)
        startHideAnimation();
}

} // namespace animatedwidgets

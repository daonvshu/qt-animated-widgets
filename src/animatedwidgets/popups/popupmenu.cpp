#include "animatedwidgets/popups/popupmenu.h"
#include <optional>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QHash>

#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/popupmenuitemdelegate.h"
#include "animatedwidgets/popups/defaultpopupmenumodel.h"
#include "animatedwidgets/popups/groupedpopupmenumodel.h"
#include "animatedwidgets/popups/internal/popupmenusizing.h"
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/scrollbars/overlayscrollbar.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QtMath>

#include <QAbstractItemDelegate>
#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QEvent>
#include <QKeyEvent>
#include <QListView>
#include <QPainter>
#include <QTreeView>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>
#include <QApplication>
#include <QMouseEvent>
#include <QHideEvent>
#include <QScreen>
#include <QAbstractProxyModel>
#include <QWindow>
#include <QItemSelectionModel>

namespace animatedwidgets {

struct PopupMenu::Private {
    QPointer<QAbstractItemView> m_view;
    QPointer<OverlayScrollBar> m_overlayScrollBar;
    QPointer<QWidget> m_topWidget;
    QPointer<QWidget> m_bottomWidget;
    DefaultPopupMenuModel* m_defaultModel = nullptr;
    GroupedPopupMenuModel* m_groupedModel = nullptr;
    QMetaObject::Connection m_modelTriggerConnection;
    QList<QMetaObject::Connection> m_submenuModelConnections;
    QList<QMetaObject::Connection> m_viewConnections;
    QMetaObject::Connection m_currentIndexConnection;
    QPointer<QAbstractItemDelegate> m_delegate;
    PopupMenuStyle* m_style = nullptr;
    PopupMenuListStyle* m_listStyle = nullptr;
    SurfaceFillPainter::Cache m_backgroundFillCache;
    ViewFactory m_viewFactory;
    std::optional<ScrollBarStyle> m_scrollBarStyle;
    QString m_scrollBarStyleSheet;
    bool m_autoClose = true;
    QPointer<PopupMenu> m_parentMenu;
    QPointer<PopupMenu> m_activeSubmenu;
    QPersistentModelIndex m_submenuIndex;
    QPersistentModelIndex m_hoveredIndex;
    QHash<QPersistentModelIndex, QPointer<PopupMenu>> m_submenus;
    QPointer<PopupMenu> m_pressedMenu;
    QPersistentModelIndex m_pressedIndex;
    bool m_submenuMousePress = false;
    enum PopupSurfaceField : unsigned {
        PopupFieldNone         = 0,
        PopupFieldBackground   = 1u << 0,
        PopupFieldBorder       = 1u << 1,
        PopupFieldBorderWidth  = 1u << 2,
        PopupFieldCornerRadius = 1u << 3,
        PopupFieldShadowVis    = 1u << 4,
        PopupFieldShadowColor  = 1u << 5,
        PopupFieldShadowRadius = 1u << 6
    };

    enum PopupListField : unsigned {
        ListFieldNone         = 0,
        ListFieldHoverBg      = 1u << 0,
        ListFieldSelectedBg   = 1u << 1,
        ListFieldItemText     = 1u << 2,
        ListFieldHoverText    = 1u << 3,
        ListFieldSelectedText = 1u << 4,
        ListFieldDisabledText = 1u << 5
    };

    bool m_applyingStyle = false;
    bool m_reapplyStyleNeeded = false;
    bool m_polishedFromStyleSheet = false;
    bool m_adaptiveSizingActive = false;
    int m_adaptiveRequestWidth = 0;
    int m_adaptiveMaximumVisibleItems = 0;
    bool m_inAdaptiveRemeasure = false;
    unsigned m_directPopupFields = PopupFieldNone;
    unsigned m_styleObjectPopupFields = PopupFieldNone;
    unsigned m_directListFields = ListFieldNone;
    unsigned m_styleObjectListFields = ListFieldNone;
};

PopupMenu::PopupMenu(QWidget* parent)
    : BasePopupDlg(parent, true)
    , d(new Private)
{
    setObjectName(QStringLiteral("animatedPopupMenu"));
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    d->m_style = new DefaultPopupMenuStyle;
    d->m_listStyle = new DefaultPopupMenuListStyle;
    createDefaultView();
    d->m_defaultModel = new DefaultPopupMenuModel(this);
    d->m_groupedModel = new GroupedPopupMenuModel(this);
    PopupMenu::setModel(d->m_defaultModel);
    connect(this, &BasePopupDlg::closeRequested, this, &PopupMenu::hideSubmenus);
    qApp->installEventFilter(this);
    initThemeBinding();
}

PopupMenu::~PopupMenu()
{
    // QWidget destroys child models/views after this class's members have been destroyed.
    for (const auto& connection : d->m_submenuModelConnections)
        disconnect(connection);
    for (const auto& connection : d->m_viewConnections)
        disconnect(connection);
    disconnect(d->m_modelTriggerConnection);
    disconnect(d->m_currentIndexConnection);
    disconnect(this, &BasePopupDlg::closeRequested, this, &PopupMenu::hideSubmenus);

    if (qApp)
        qApp->removeEventFilter(this);
    delete d->m_overlayScrollBar;
    if (d->m_view) {
        d->m_view->removeEventFilter(this);
        d->m_view->viewport()->removeEventFilter(this);
    }

    hideSubmenus();
    delete d->m_style;
    delete d->m_listStyle;
}

QAbstractItemView* PopupMenu::view() const {
    return d->m_view;
}

void PopupMenu::setViewFactory(ViewFactory factory) {
    d->m_viewFactory = std::move(factory);
    if (!isVisible())
        createDefaultView();
}

void PopupMenu::setView(QAbstractItemView* view) {
    if (!view || view == d->m_view)
        return;

    QAbstractItemModel* previousModel = model();
    clearSubmenus();
    setHoveredIndex(QModelIndex());
    disconnect(d->m_currentIndexConnection);
    for (const auto& connection : d->m_viewConnections)
        disconnect(connection);
    d->m_viewConnections.clear();
    if (d->m_view) {
        delete d->m_overlayScrollBar;
        d->m_view->viewport()->removeEventFilter(this);
        d->m_view->removeEventFilter(this);
        disconnect(d->m_view, nullptr, this, nullptr);
        layout()->removeWidget(d->m_view);
        d->m_view->hide();
        d->m_view->deleteLater();
    }
    d->m_view = view;
    d->m_view->setParent(this);
    d->m_view->installEventFilter(this);
    d->m_view->viewport()->installEventFilter(this);
    d->m_view->setMouseTracking(true);
    d->m_view->viewport()->setMouseTracking(true);
    ScrollBar::installOn(*d->m_view);
    SmoothScrolling::install(d->m_view);
    if (d->m_view->verticalScrollBarPolicy() != Qt::ScrollBarAlwaysOff) {
        d->m_overlayScrollBar = OverlayScrollBar::installOn(*d->m_view, Qt::Vertical, this, [this] {
            const QMargins shadow = shadowMargins();
            const QMargins body = popupStyle() ? popupStyle()->margins() : QMargins();
            return rect().adjusted(shadow.left() + body.left(), shadow.top() + body.top(),
                                   -(shadow.right() + body.right()), -(shadow.bottom() + body.bottom()));
        });
    }
    setFocusProxy(d->m_view);
    if (auto* boxLayout = qobject_cast<QVBoxLayout*>(layout()))
        boxLayout->insertWidget(d->m_topWidget ? 1 : 0, d->m_view, 1);
    if (previousModel)
        d->m_view->setModel(previousModel);
    if (d->m_delegate)
        d->m_view->setItemDelegate(d->m_delegate);
    connectViewSignals();
    connectCurrentIndexSignal();
    applyStyle();
    applyScrollBarStyle();
}

QWidget* PopupMenu::topWidget() const {
    return d->m_topWidget;
}

void PopupMenu::setTopWidget(QWidget* widget) {
    setSlotWidget(d->m_topWidget, widget, true);
}

QWidget* PopupMenu::bottomWidget() const {
    return d->m_bottomWidget;
}

void PopupMenu::setBottomWidget(QWidget* widget) {
    setSlotWidget(d->m_bottomWidget, widget, false);
}

void PopupMenu::setSlotWidget(QPointer<QWidget>& slot, QWidget* widget, bool top) {
    if (widget == slot || widget == this || widget == d->m_view || (widget && widget->isAncestorOf(this)))
        return;
    if (widget && (widget == d->m_topWidget || widget == d->m_bottomWidget))
        return;

    if (slot) {
        layout()->removeWidget(slot);
        slot->hide();
        slot->deleteLater();
    }
    slot = widget;
    if (slot) {
        slot->setParent(this);
        auto* boxLayout = qobject_cast<QVBoxLayout*>(layout());
        boxLayout->insertWidget(top ? 0 : boxLayout->count(), slot);
        slot->show();
    }
}

QAbstractItemDelegate* PopupMenu::itemDelegate() const {
    return d->m_delegate;
}

void PopupMenu::setItemDelegate(QAbstractItemDelegate* delegate) {
    if (!d->m_view || !delegate || delegate == d->m_delegate)
        return;
    auto* previousDelegate = d->m_delegate.data();
    d->m_delegate = delegate;
    d->m_delegate->setParent(this);
    d->m_view->setItemDelegate(d->m_delegate);
    if (auto* menuDelegate = qobject_cast<PopupMenuItemDelegate*>(delegate))
        menuDelegate->setHoveredIndex(d->m_hoveredIndex);
    if (previousDelegate && previousDelegate->parent() == this)
        previousDelegate->deleteLater();
    applyStyle();
}

PopupMenuStyle* PopupMenu::popupStyle() const {
    return d->m_parentMenu ? d->m_parentMenu->popupStyle() : d->m_style;
}

void PopupMenu::setPopupStyle(PopupMenuStyle* style) {
    if (!style || style == d->m_style)
        return;
    if (d->m_style)
        delete d->m_style;
    d->m_style = style;

    if (!d->m_parentMenu) {
        if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
            const DefaultPopupMenuStyle defaults;
            const auto* def = dynamic_cast<const DefaultPopupMenuStyle*>(style);
            const DefaultPopupMenuStyle snapshot = def ? *def : defaults;
            unsigned nextObjectFields = Private::PopupFieldNone;
            if (def) {
                if (snapshot.hasPopupBackgroundFill || snapshot.popupBackground != defaults.popupBackground)
                    nextObjectFields |= Private::PopupFieldBackground;
                if (snapshot.popupBorder != defaults.popupBorder)
                    nextObjectFields |= Private::PopupFieldBorder;
                if (snapshot.popupBorderWidth != defaults.popupBorderWidth)
                    nextObjectFields |= Private::PopupFieldBorderWidth;
                if (snapshot.popupCornerRadius != defaults.popupCornerRadius)
                    nextObjectFields |= Private::PopupFieldCornerRadius;
                if (snapshot.shadowVisible != defaults.shadowVisible)
                    nextObjectFields |= Private::PopupFieldShadowVis;
                if (snapshot.shadowColor != defaults.shadowColor)
                    nextObjectFields |= Private::PopupFieldShadowColor;
                if (snapshot.shadowRadius != defaults.shadowRadius)
                    nextObjectFields |= Private::PopupFieldShadowRadius;
            }

            // Recompute style-object contributions while preserving direct single-field locks (S4-04).
            const unsigned directLocks = d->m_directPopupFields;
            const unsigned staleFields = d->m_styleObjectPopupFields & ~nextObjectFields & ~directLocks;
            const unsigned applyFields = nextObjectFields & ~directLocks;
            d->m_styleObjectPopupFields = nextObjectFields;

            const bool syncNow = binding->hasAppliedStyle();
            const ThemeBinding::SyncOutcome outcome = binding->editExplicitOverrides(
                [snapshot, staleFields, applyFields](StyleRulePatch& patch) {
                    if (staleFields & Private::PopupFieldBackground)
                        patch.surface().background.normal = StylePatchValue<SurfaceFill>::inherit();
                    if (staleFields & Private::PopupFieldBorder)
                        patch.surface().border.normal = StylePatchValue<QColor>::inherit();
                    if (staleFields & Private::PopupFieldBorderWidth)
                        patch.surface().borderWidth = StylePatchValue<qreal>::inherit();
                    if (staleFields & Private::PopupFieldCornerRadius)
                        patch.surface().cornerRadius = StylePatchValue<int>::inherit();
                    if (staleFields & Private::PopupFieldShadowVis)
                        patch.shadow().visible = StylePatchValue<bool>::inherit();
                    if (staleFields & Private::PopupFieldShadowColor)
                        patch.shadow().color = StylePatchValue<QColor>::inherit();
                    if (staleFields & Private::PopupFieldShadowRadius)
                        patch.shadow().radius = StylePatchValue<int>::inherit();

                    if (applyFields & Private::PopupFieldBackground)
                        patch.surface().background.normal = snapshot.resolvedBackgroundFill();
                    if (applyFields & Private::PopupFieldBorder)
                        patch.surface().border.normal = snapshot.popupBorder;
                    if (applyFields & Private::PopupFieldBorderWidth)
                        patch.surface().borderWidth = qreal(qMax(0, snapshot.popupBorderWidth));
                    if (applyFields & Private::PopupFieldCornerRadius)
                        patch.surface().cornerRadius = qMax(0, snapshot.popupCornerRadius);
                    if (applyFields & Private::PopupFieldShadowVis)
                        patch.shadow().visible = snapshot.shadowVisible;
                    if (applyFields & Private::PopupFieldShadowColor)
                        patch.shadow().color = snapshot.shadowColor;
                    if (applyFields & Private::PopupFieldShadowRadius)
                        patch.shadow().radius = qMax(0, snapshot.shadowRadius);
                },
                syncNow);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed)
                return;
            if (syncNow) {
                applyStyle();
                return;
            }
        }
    }

    applyStyle();
}

void PopupMenu::refreshStyle() {
    applyStyle();
    if (d->m_view)
        d->m_view->viewport()->update();
}

void PopupMenu::setSurfaceMetrics(int radius, int cornerRadius) {
    setShadowRadius(qMax(0, radius));
    setShadowCornerRadius(qMax(0, cornerRadius));
    if (d->m_overlayScrollBar)
        d->m_overlayScrollBar->updateGeometry();
    update();
}

PopupMenuListStyle* PopupMenu::listStyle() const {
    return d->m_parentMenu ? d->m_parentMenu->listStyle() : d->m_listStyle;
}

void PopupMenu::setListStyle(PopupMenuListStyle* style) {
    if (!style || style == d->m_listStyle)
        return;
    delete d->m_listStyle;
    d->m_listStyle = style;

    if (!d->m_parentMenu) {
        if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
            const DefaultPopupMenuListStyle defaults;
            const auto* def = dynamic_cast<const DefaultPopupMenuListStyle*>(style);
            const DefaultPopupMenuListStyle snapshot = def ? *def : defaults;
            unsigned nextObjectFields = Private::ListFieldNone;
            if (def) {
                if (snapshot.itemHoverBackground != defaults.itemHoverBackground)
                    nextObjectFields |= Private::ListFieldHoverBg;
                if (snapshot.itemSelectedBackground != defaults.itemSelectedBackground)
                    nextObjectFields |= Private::ListFieldSelectedBg;
                if (snapshot.itemText != defaults.itemText)
                    nextObjectFields |= Private::ListFieldItemText;
                if (snapshot.itemHoverText != defaults.itemHoverText)
                    nextObjectFields |= Private::ListFieldHoverText;
                if (snapshot.itemSelectedText != defaults.itemSelectedText)
                    nextObjectFields |= Private::ListFieldSelectedText;
                if (snapshot.itemDisabledText != defaults.itemDisabledText)
                    nextObjectFields |= Private::ListFieldDisabledText;
            }

            const unsigned directLocks = d->m_directListFields;
            const unsigned staleFields = d->m_styleObjectListFields & ~nextObjectFields & ~directLocks;
            const unsigned applyFields = nextObjectFields & ~directLocks;
            d->m_styleObjectListFields = nextObjectFields;

            const bool syncNow = binding->hasAppliedStyle();
            const ThemeBinding::SyncOutcome outcome = binding->editExplicitOverrides(
                [snapshot, staleFields, applyFields](StyleRulePatch& patch) {
                    if (staleFields & Private::ListFieldHoverBg)
                        patch.surface().background.hover = StylePatchValue<SurfaceFill>::inherit();
                    if (staleFields & Private::ListFieldSelectedBg)
                        patch.surface().background.checked = StylePatchValue<SurfaceFill>::inherit();
                    if (staleFields & Private::ListFieldItemText)
                        patch.surface().content.normal = StylePatchValue<QColor>::inherit();
                    if (staleFields & Private::ListFieldHoverText)
                        patch.surface().content.hover = StylePatchValue<QColor>::inherit();
                    if (staleFields & Private::ListFieldSelectedText)
                        patch.surface().content.checked = StylePatchValue<QColor>::inherit();
                    if (staleFields & Private::ListFieldDisabledText)
                        patch.surface().content.disabled = StylePatchValue<QColor>::inherit();

                    if (applyFields & Private::ListFieldHoverBg) {
                        patch.surface().background.hover = snapshot.itemHoverBackground.isValid()
                            ? SurfaceFill::solid(snapshot.itemHoverBackground) : SurfaceFill::none();
                    }
                    if (applyFields & Private::ListFieldSelectedBg) {
                        patch.surface().background.checked = snapshot.itemSelectedBackground.isValid()
                            ? SurfaceFill::solid(snapshot.itemSelectedBackground) : SurfaceFill::none();
                    }
                    if (applyFields & Private::ListFieldItemText)
                        patch.surface().content.normal = snapshot.itemText;
                    if (applyFields & Private::ListFieldHoverText)
                        patch.surface().content.hover = snapshot.itemHoverText;
                    if (applyFields & Private::ListFieldSelectedText)
                        patch.surface().content.checked = snapshot.itemSelectedText;
                    if (applyFields & Private::ListFieldDisabledText)
                        patch.surface().content.disabled = snapshot.itemDisabledText;
                },
                syncNow);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed)
                return;
            if (syncNow) {
                applyStyle();
                return;
            }
        }
    }

    applyStyle();
}

bool PopupMenu::iconHint() const {
    return listStyle()->iconHint;
}

void PopupMenu::setIconHint(bool enabled) {
    if (listStyle()->iconHint == enabled)
        return;
    listStyle()->iconHint = enabled;
    refreshStyle();
}

QString PopupMenu::popupBackground() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->popupBackgroundCss() : DefaultPopupMenuStyle{}.popupBackgroundCss();
}

QColor PopupMenu::popupBackgroundColor() const {
    const SurfaceFill fill = popupBackgroundFill();
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void PopupMenu::setPopupBackground(const QString& css) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setPopupBackgroundFill(fill);
}

void PopupMenu::setPopupBackground(const QColor& color) {
    setPopupBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill PopupMenu::popupBackgroundFill() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->resolvedBackgroundFill() : DefaultPopupMenuStyle{}.resolvedBackgroundFill();
}

void PopupMenu::setPopupBackgroundFill(const SurfaceFill& fill) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldBackground;
        binding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.normal = fill; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || (style->hasPopupBackgroundFill && style->popupBackgroundFill == fill))
        return;
    style->setPopupBackgroundFillValue(fill);
    d->m_backgroundFillCache.clear();
    applyStyle();
}

QColor PopupMenu::popupBorder() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->popupBorder : DefaultPopupMenuStyle{}.popupBorder;
}

void PopupMenu::setPopupBorder(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldBorder;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.normal = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->popupBorder == color)
        return;
    style->popupBorder = color;
    applyStyle();
}

QColor PopupMenu::popupShadowColor() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->shadowColor : DefaultPopupMenuStyle{}.shadowColor;
}

void PopupMenu::setPopupShadowColor(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldShadowColor;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.shadow().color = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->shadowColor == color)
        return;
    style->shadowColor = color;
    applyStyle();
}

int PopupMenu::popupBorderWidth() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->popupBorderWidth : DefaultPopupMenuStyle{}.popupBorderWidth;
}

void PopupMenu::setPopupBorderWidth(int width) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    const int bounded = qMax(0, width);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldBorderWidth;
        binding->editExplicitOverrides(
            [bounded](StyleRulePatch& patch) { patch.surface().borderWidth = qreal(bounded); }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->popupBorderWidth == bounded)
        return;
    style->popupBorderWidth = bounded;
    applyStyle();
}

int PopupMenu::popupCornerRadius() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->popupCornerRadius : DefaultPopupMenuStyle{}.popupCornerRadius;
}

void PopupMenu::setPopupCornerRadius(int radius) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    const int bounded = qMax(0, radius);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldCornerRadius;
        binding->editExplicitOverrides(
            [bounded](StyleRulePatch& patch) { patch.surface().cornerRadius = bounded; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->popupCornerRadius == bounded)
        return;
    style->popupCornerRadius = bounded;
    applyStyle();
}

int PopupMenu::popupShadowRadius() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->shadowRadius : DefaultPopupMenuStyle{}.shadowRadius;
}

void PopupMenu::setPopupShadowRadius(int radius) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    const int bounded = qMax(0, radius);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldShadowRadius;
        binding->editExplicitOverrides(
            [bounded](StyleRulePatch& patch) { patch.shadow().radius = bounded; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->shadowRadius == bounded)
        return;
    style->shadowRadius = bounded;
    applyStyle();
}

bool PopupMenu::popupShadowVisible() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->shadowVisible : DefaultPopupMenuStyle{}.shadowVisible;
}

void PopupMenu::setPopupShadowVisible(bool visible) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directPopupFields |= Private::PopupFieldShadowVis;
        binding->editExplicitOverrides(
            [visible](StyleRulePatch& patch) { patch.shadow().visible = visible; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->shadowVisible == visible)
        return;
    style->shadowVisible = visible;
    applyStyle();
}

bool PopupMenu::popupBorderVisible() const {
    const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle());
    return style ? style->borderVisible : DefaultPopupMenuStyle{}.borderVisible;
}

void PopupMenu::setPopupBorderVisible(bool visible) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style);
    if (!style || style->borderVisible == visible)
        return;
    style->borderVisible = visible;
    applyStyle();
}

QColor PopupMenu::listBackground() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->background : DefaultPopupMenuListStyle{}.background;
}

void PopupMenu::setListBackground(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->background == color)
        return;
    style->background = color;
    applyStyle();
}

QColor PopupMenu::itemBackground() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemBackground : DefaultPopupMenuListStyle{}.itemBackground;
}

void PopupMenu::setItemBackground(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemBackground == color)
        return;
    style->itemBackground = color;
    applyStyle();
}

QColor PopupMenu::itemHoverBackground() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemHoverBackground : DefaultPopupMenuListStyle{}.itemHoverBackground;
}

void PopupMenu::setItemHoverBackground(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldHoverBg;
        const SurfaceFill fill = color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none();
        binding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.hover = fill; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemHoverBackground == color)
        return;
    style->itemHoverBackground = color;
    applyStyle();
}

QColor PopupMenu::itemSelectedBackground() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemSelectedBackground : DefaultPopupMenuListStyle{}.itemSelectedBackground;
}

void PopupMenu::setItemSelectedBackground(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldSelectedBg;
        const SurfaceFill fill = color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none();
        binding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.checked = fill; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemSelectedBackground == color)
        return;
    style->itemSelectedBackground = color;
    applyStyle();
}

QColor PopupMenu::itemText() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemText : DefaultPopupMenuListStyle{}.itemText;
}

void PopupMenu::setItemText(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldItemText;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.normal = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemText == color)
        return;
    style->itemText = color;
    applyStyle();
}

QColor PopupMenu::itemHoverText() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemHoverText : DefaultPopupMenuListStyle{}.itemHoverText;
}

void PopupMenu::setItemHoverText(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldHoverText;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.hover = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemHoverText == color)
        return;
    style->itemHoverText = color;
    applyStyle();
}

QColor PopupMenu::itemSelectedText() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemSelectedText : DefaultPopupMenuListStyle{}.itemSelectedText;
}

void PopupMenu::setItemSelectedText(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldSelectedText;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.checked = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemSelectedText == color)
        return;
    style->itemSelectedText = color;
    applyStyle();
}

QColor PopupMenu::itemDisabledText() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemDisabledText : DefaultPopupMenuListStyle{}.itemDisabledText;
}

void PopupMenu::setItemDisabledText(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_directListFields |= Private::ListFieldDisabledText;
        binding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.disabled = color; }, false);
    }
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemDisabledText == color)
        return;
    style->itemDisabledText = color;
    applyStyle();
}

bool PopupMenu::itemSelectedBold() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->itemSelectedBold : DefaultPopupMenuListStyle{}.itemSelectedBold;
}

void PopupMenu::setItemSelectedBold(bool bold) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->itemSelectedBold == bold)
        return;
    style->itemSelectedBold = bold;
    applyStyle();
}

QColor PopupMenu::separatorColor() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->separator : DefaultPopupMenuListStyle{}.separator;
}

void PopupMenu::setSeparatorColor(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->separator == color)
        return;
    style->separator = color;
    applyStyle();
}

QColor PopupMenu::groupTitleText() const {
    const auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle());
    return style ? style->groupTitleText : DefaultPopupMenuListStyle{}.groupTitleText;
}

void PopupMenu::setGroupTitleText(const QColor& color) {
    if (d->m_parentMenu || (d->m_applyingStyle && d->m_polishedFromStyleSheet))
        return;
    auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle);
    if (!style || style->groupTitleText == color)
        return;
    style->groupTitleText = color;
    applyStyle();
}

ScrollBarStyle PopupMenu::scrollBarStyle() const {
    const auto* style = configuredScrollBarStyle();
    return style ? *style : ScrollBarStyle{};
}

void PopupMenu::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_scrollBarStyle = style;
    refreshScrollBarStyles();
}

QString PopupMenu::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void PopupMenu::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void PopupMenu::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PopupMenu::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void PopupMenu::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void PopupMenu::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PopupMenu::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void PopupMenu::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void PopupMenu::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString PopupMenu::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void PopupMenu::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void PopupMenu::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void PopupMenu::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void PopupMenu::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void PopupMenu::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void PopupMenu::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void PopupMenu::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void PopupMenu::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool PopupMenu::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void PopupMenu::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void PopupMenu::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int PopupMenu::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void PopupMenu::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double PopupMenu::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void PopupMenu::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

QString PopupMenu::scrollBarStyleSheet() const {
    if (d->m_scrollBarStyleSheet.isNull() && d->m_parentMenu)
        return d->m_parentMenu->scrollBarStyleSheet();

    return d->m_scrollBarStyleSheet;
}

void PopupMenu::setScrollBarStyleSheet(const QString& styleSheet) {
    if (!d->m_scrollBarStyleSheet.isNull() && d->m_scrollBarStyleSheet == styleSheet)
        return;

    d->m_scrollBarStyleSheet = styleSheet.isNull() ? QStringLiteral("") : styleSheet;
    refreshScrollBarStyles();
}

void PopupMenu::setGlassStyle(const GlassStyle& style) {
    BasePopupDlg::setGlassStyle(style);
    for (const auto& submenu : d->m_submenus) {
        if (submenu)
            submenu->setInheritedGlassBase(style);
    }
}

QAbstractItemModel* PopupMenu::model() const {
    return d->m_view ? d->m_view->model() : nullptr;
}

void PopupMenu::setModel(QAbstractItemModel* model) {
    clearSubmenus();
    setHoveredIndex(QModelIndex());
    disconnect(d->m_currentIndexConnection);
    for (const auto& connection : d->m_submenuModelConnections)
        disconnect(connection);
    d->m_submenuModelConnections.clear();
    disconnect(d->m_modelTriggerConnection);
    if (d->m_view)
        d->m_view->setModel(model);
    connectCurrentIndexSignal();
    if (auto* menuModel = qobject_cast<DefaultPopupMenuModel*>(model))
        d->m_modelTriggerConnection = connect(this, &PopupMenu::itemTriggered,
                                           menuModel, &DefaultPopupMenuModel::triggerItem);
    else if (auto* groupedModel = qobject_cast<GroupedPopupMenuModel*>(model))
        d->m_modelTriggerConnection = connect(this, &PopupMenu::itemTriggered,
                                           groupedModel, &GroupedPopupMenuModel::triggerItem);
    if (model) {
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::modelAboutToBeReset,
                                                  this, &PopupMenu::clearSubmenus));
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::rowsAboutToBeRemoved,
                                                  this, &PopupMenu::clearSubmenus));
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::rowsAboutToBeInserted,
                                                  this, &PopupMenu::clearSubmenus));
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::rowsAboutToBeMoved,
                                                  this, &PopupMenu::clearSubmenus));
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::layoutAboutToBeChanged,
                                                  this, &PopupMenu::clearSubmenus));
        d->m_submenuModelConnections.append(connect(model, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex&, const QModelIndex&, const QVector<int>& roles) {
                if (roles.isEmpty() || roles.contains(PopupMenuItem::ChildrenRole)
                    || roles.contains(PopupMenuItem::SubmenuMultiSelectionRole))
                    clearSubmenus();
            }));
        d->m_submenuModelConnections.append(connect(model, &QObject::destroyed, this, &PopupMenu::clearSubmenus));
    }
}

DefaultPopupMenuModel* PopupMenu::defaultModel() const {
    return d->m_defaultModel;
}

GroupedPopupMenuModel* PopupMenu::groupedModel() const {
    return d->m_groupedModel;
}

void PopupMenu::setStrings(const QStringList& strings) {
    d->m_defaultModel->setStrings(strings);
    if (model() != d->m_defaultModel)
        setModel(d->m_defaultModel);
}

bool PopupMenu::autoClose() const {
    return d->m_autoClose;
}

void PopupMenu::setItems(const QList<PopupMenuItem>& items) {
    d->m_defaultModel->setItems(items);
    if (model() != d->m_defaultModel)
        setModel(d->m_defaultModel);
}

void PopupMenu::setGroups(const QList<PopupMenuGroup>& groups) {
    d->m_groupedModel->setGroups(groups);
    if (model() != d->m_groupedModel)
        setModel(d->m_groupedModel);
}

void PopupMenu::setAutoClose(bool enabled) {
    d->m_autoClose = enabled;
}

void PopupMenu::setChildren(const QList<PopupMenuNode>& children) {
    QList<PopupMenuItem> items;
    for (const auto& child : children)
        if (child.item() || child.group())
            items.append(child.toItem());
    setItems(items);
}

PopupMenu* PopupMenu::activeSubmenu() const {
    return d->m_activeSubmenu;
}

void PopupMenu::setPopupSize(const QSize& size) {
    d->m_adaptiveSizingActive = false;
    setContentFixedSize(size.width(), size.height());
}

void PopupMenu::setAdaptiveHeight(int width, int maximumVisibleItems) {
    if (!d->m_view)
        return;

    d->m_adaptiveSizingActive = true;
    d->m_adaptiveRequestWidth = width;
    d->m_adaptiveMaximumVisibleItems = maximumVisibleItems;

    // Resolve effective theme before measuring shadow margins and adaptive menu size (§5.2).
    if (!d->m_inAdaptiveRemeasure && !ensureThemeCurrent(true))
        return;

    const QSize previousSize = size();
    ensureShadowSizeExpanded();
    ensurePolished();
    d->m_view->ensurePolished();

    PopupMenuSizingContext sizingContext;
    sizingContext.view = d->m_view;
    sizingContext.model = includeListInAdaptiveHeight() ? model() : nullptr;
    sizingContext.layout = layout();
    sizingContext.listMargins = layout() ? layout()->contentsMargins() : QMargins();
    sizingContext.bodyMargins = popupStyle() ? popupStyle()->margins() : QMargins();
    sizingContext.shadowMargins = shadowMargins();
    sizingContext.screenAvailableRect = screenAvailableRectForPlacement();
    sizingContext.overlayScrollBar = d->m_overlayScrollBar != nullptr;
    sizingContext.maximumVisibleItems = maximumVisibleItems;

    int resolvedWidth = width;
    if (resolvedWidth <= 0) {
        d->m_view->doItemsLayout();
        resolvedWidth = PopupMenuSizing::measureAdaptiveWidth(sizingContext);
    }

    setContentFixedWidth(qMax(1, resolvedWidth));
    if (layout())
        layout()->activate();
    d->m_view->doItemsLayout();

    const int height = PopupMenuSizing::measureAdaptiveHeight(sizingContext, resolvedWidth);
    setContentFixedHeight(height);
    if (d->m_overlayScrollBar)
        d->m_overlayScrollBar->updateGeometry();
    if (isVisible() && size() != previousSize)
        updatePopupPlacement();
}

void PopupMenu::showAt(const QPoint& globalPos) {
    moveTo(globalPos, Qt::TopEdge, Qt::AlignLeft);
    show();
}

bool PopupMenu::eventFilter(QObject* watched, QEvent* event) {
    if (!d->m_parentMenu && isVisible() && filterMenuChainEvent(watched, event))
        return true;

    if (watched == d->m_view && event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Escape) {
            if (d->m_parentMenu) {
                d->m_parentMenu->hideSubmenus();
                d->m_parentMenu->view()->setFocus();
            } else {
                close();
            }
            return true;
        }
        if (key->key() == Qt::Key_Right && !qobject_cast<QTreeView*>(d->m_view.data())) {
            openSubmenu(d->m_view->currentIndex(), true);
            return true;
        }
        if (key->key() == Qt::Key_Left && d->m_parentMenu) {
            d->m_parentMenu->hideSubmenus();
            d->m_parentMenu->view()->setFocus();
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_Space) {
            activateItem(d->m_view->currentIndex());
            return true;
        }
    }
    return BasePopupDlg::eventFilter(watched, event);
}

void PopupMenu::captureSurfaceThemeDefaults(ResolvedStyle& defaults) const {
    if (const auto* style = dynamic_cast<const DefaultPopupMenuStyle*>(popupStyle())) {
        defaults.surface.background.normal = style->resolvedBackgroundFill();
        defaults.surface.border.normal = style->popupBorder;
        defaults.surface.borderWidth = qreal(style->popupBorderWidth);
        defaults.surface.cornerRadius = style->popupCornerRadius;
        defaults.shadow.visible = style->shadowVisible;
        defaults.shadow.color = style->shadowColor;
        defaults.shadow.radius = style->shadowRadius;
    }
    if (const auto* list = dynamic_cast<const DefaultPopupMenuListStyle*>(listStyle())) {
        defaults.surface.background.hover = list->itemHoverBackground.isValid()
            ? SurfaceFill::solid(list->itemHoverBackground) : SurfaceFill::none();
        defaults.surface.background.checked = list->itemSelectedBackground.isValid()
            ? SurfaceFill::solid(list->itemSelectedBackground) : SurfaceFill::none();
        defaults.surface.content.normal = list->itemText;
        defaults.surface.content.hover = list->itemHoverText;
        defaults.surface.content.checked = list->itemSelectedText;
        defaults.surface.content.disabled = list->itemDisabledText;
    }
}

bool PopupMenu::precheckSurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
                                     bool forceFullSync, QString* errorOut) const {
    if (d->m_parentMenu)
        return true;

    if (dynamic_cast<const DefaultPopupMenuListStyle*>(d->m_listStyle)
        && (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill))) {
        auto isSupportedListFill = [](const SurfaceFill& fill) {
            return fill.type() == SurfaceFill::Type::None || fill.type() == SurfaceFill::Type::Solid;
        };
        if (!isSupportedListFill(target.surface.background.hover)) {
            if (errorOut) {
                *errorOut = QStringLiteral(
                    "PopupMenu item hover background only supports Solid or None fills");
            }
            return false;
        }
        if (!isSupportedListFill(target.surface.background.checked)) {
            if (errorOut) {
                *errorOut = QStringLiteral(
                    "PopupMenu item selected background only supports Solid or None fills");
            }
            return false;
        }
    }

    return true;
}

void PopupMenu::applySurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
                                  bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (d->m_parentMenu)
        return;

    bool needsApplyStyle = false;
    if (auto* style = dynamic_cast<DefaultPopupMenuStyle*>(d->m_style)) {
        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
            if (!ResolvedSurface::fillsEqual(style->resolvedBackgroundFill(), target.surface.background.normal)) {
                style->setPopupBackgroundFillValue(target.surface.background.normal);
                needsApplyStyle = true;
                visualChanged = true;
            }
        }
        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Color)) {
            if (style->popupBorder != target.surface.border.normal) {
                style->popupBorder = target.surface.border.normal;
                needsApplyStyle = true;
                visualChanged = true;
            }
        }
        if (forceFullSync || diff.borderWidth.has_value()) {
            const int nextWidth = qMax(0, qRound(target.surface.borderWidth));
            if (style->popupBorderWidth != nextWidth) {
                style->popupBorderWidth = nextWidth;
                needsApplyStyle = true;
                geometryChanged = true;
                visualChanged = true;
            }
        }
        if (forceFullSync || diff.cornerRadius.has_value()) {
            const int nextRadius = qMax(0, target.surface.cornerRadius);
            if (style->popupCornerRadius != nextRadius) {
                style->popupCornerRadius = nextRadius;
                needsApplyStyle = true;
                geometryChanged = true;
                visualChanged = true;
            }
        }
        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Shadow)) {
            const int nextShadowRadius = qMax(0, target.shadow.radius);
            if (style->shadowVisible != target.shadow.visible
                || style->shadowColor != target.shadow.color
                || style->shadowRadius != nextShadowRadius) {
                style->shadowVisible = target.shadow.visible;
                style->shadowColor = target.shadow.color;
                style->shadowRadius = nextShadowRadius;
                needsApplyStyle = true;
                geometryChanged = true;
                visualChanged = true;
            }
        }
    }

    if (auto* list = dynamic_cast<DefaultPopupMenuListStyle*>(d->m_listStyle)) {
        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
            const QColor hoverBg = target.surface.background.hover.type() == SurfaceFill::Type::Solid
                ? target.surface.background.hover.solidColor() : QColor();
            const QColor checkedBg = target.surface.background.checked.type() == SurfaceFill::Type::Solid
                ? target.surface.background.checked.solidColor() : QColor();
            if (list->itemHoverBackground != hoverBg) {
                list->itemHoverBackground = hoverBg;
                needsApplyStyle = true;
                visualChanged = true;
            }
            if (list->itemSelectedBackground != checkedBg) {
                list->itemSelectedBackground = checkedBg;
                needsApplyStyle = true;
                visualChanged = true;
            }
        }
        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Color)) {
            if (target.surface.content.normal.isValid() && list->itemText != target.surface.content.normal) {
                list->itemText = target.surface.content.normal;
                needsApplyStyle = true;
                visualChanged = true;
            }
            if (list->itemHoverText != target.surface.content.hover) {
                list->itemHoverText = target.surface.content.hover;
                needsApplyStyle = true;
                visualChanged = true;
            }
            if (list->itemSelectedText != target.surface.content.checked) {
                list->itemSelectedText = target.surface.content.checked;
                needsApplyStyle = true;
                visualChanged = true;
            }
            if (target.surface.content.disabled.isValid()
                && list->itemDisabledText != target.surface.content.disabled) {
                list->itemDisabledText = target.surface.content.disabled;
                needsApplyStyle = true;
                visualChanged = true;
            }
        }
    }

    if (needsApplyStyle)
        applyStyle();
}

void PopupMenu::onThemeGeometryChanged() {
    if (d->m_adaptiveSizingActive && !d->m_inAdaptiveRemeasure && d->m_view) {
        d->m_inAdaptiveRemeasure = true;
        setAdaptiveHeight(d->m_adaptiveRequestWidth, d->m_adaptiveMaximumVisibleItems);
        d->m_inAdaptiveRemeasure = false;
    }
    if (d->m_overlayScrollBar)
        d->m_overlayScrollBar->updateGeometry();
    BasePopupDlg::onThemeGeometryChanged();
}

void PopupMenu::onThemeGlassChanged() {
    const GlassStyle currentGlass = glassStyle();
    for (const auto& submenu : d->m_submenus) {
        if (submenu)
            submenu->setInheritedGlassBase(currentGlass);
    }
}

void PopupMenu::onThemeOverridesReset() {
    d->m_directPopupFields = Private::PopupFieldNone;
    d->m_styleObjectPopupFields = Private::PopupFieldNone;
    d->m_directListFields = Private::ListFieldNone;
    d->m_styleObjectListFields = Private::ListFieldNone;
}

void PopupMenu::hideEvent(QHideEvent* event) {
    d->m_pressedMenu.clear();
    d->m_pressedIndex = QPersistentModelIndex();
    d->m_submenuMousePress = false;
    hideSubmenus();
    setHoveredIndex(QModelIndex());
    BasePopupDlg::hideEvent(event);
}

QMargins PopupMenu::effectiveContentsMargins() const {
    const QMargins base = shadowMargins() + rendererInsets();
    if (const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle()))
        return base + style->margins();
    return base;
}

qreal PopupMenu::glassEdgeHighlightBorderWidth() const {
    return popupBorderVisible() && popupBorderWidth() > 0 ? qreal(popupBorderWidth()) : 1.0;
}

void PopupMenu::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    BasePopupDlg::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Popup;
    if (const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle())) {
        option.borderWidth = qMax(0, style->popupBorderWidth);
        option.borderVisible = style->borderVisible;
        option.cornerRadius = qMax(0, style->popupCornerRadius);
    }
}

void PopupMenu::initPaintOption(ShadowSurfacePaintOption& option) const {
    BasePopupDlg::initPaintOption(option);
    if (const auto* style = dynamic_cast<DefaultPopupMenuStyle*>(popupStyle())) {
        option.surface.useSurfaceFill = true;
        option.surface.backgroundFill = style->resolvedBackgroundFill();
        option.surface.border = style->popupBorder;
        option.surface.drawBorder = style->borderVisible && style->popupBorderWidth > 0;
    }
}

SurfaceFillPainter::Cache* PopupMenu::surfaceFillCache() const {
    return &d->m_backgroundFillCache;
}

bool PopupMenu::includeListInAdaptiveHeight() const {
    return true;
}

void PopupMenu::createDefaultView() {
    QAbstractItemView* view = d->m_viewFactory ? d->m_viewFactory(this) : new QListView(this);
    if (!view)
        view = new QListView(this);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setMouseTracking(true);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    setView(view);

    if (!d->m_delegate) {
        auto* delegate = new PopupMenuItemDelegate(this);
        setItemDelegate(delegate);
    }
}

void PopupMenu::applyStyle() {
    if (d->m_applyingStyle) {
        d->m_reapplyStyleNeeded = true;
        return;
    }

    d->m_applyingStyle = true;
    for (int pass = 0; pass < 2; ++pass) {
        d->m_reapplyStyleNeeded = false;
        auto* style = popupStyle();
        auto* list = listStyle();
        if (!style)
            break;
        setSuppressShadowOverrideRecording(true);
        style->applyPopup(this);
        setSuppressShadowOverrideRecording(false);
        d->m_polishedFromStyleSheet = true;
        d->m_backgroundFillCache.clear();
        updateShadowLayoutMargins();
        if (list) {
            list->apply(d->m_view);
            if (auto* boxLayout = qobject_cast<QVBoxLayout*>(layout()))
                boxLayout->setContentsMargins(list->margins());
        }
        if (d->m_overlayScrollBar)
            d->m_overlayScrollBar->updateGeometry();
        if (!d->m_reapplyStyleNeeded)
            break;
    }
    d->m_applyingStyle = false;

    for (const auto& submenu : d->m_submenus)
        if (submenu)
            submenu->applyStyle();
}

void PopupMenu::applyScrollBarStyle() {
    if (d->m_view)
        applyScrollBarStyleTo(*d->m_view);
}

const ScrollBarStyle* PopupMenu::configuredScrollBarStyle() const {
    if (d->m_scrollBarStyle)
        return &*d->m_scrollBarStyle;

    return d->m_parentMenu ? d->m_parentMenu->configuredScrollBarStyle() : nullptr;
}

void PopupMenu::refreshScrollBarStyles() {
    applyScrollBarStyle();
    for (const auto& submenu : d->m_submenus) {
        if (submenu)
            submenu->refreshScrollBarStyles();
    }
}

void PopupMenu::applyScrollBarStyleTo(QAbstractItemView& view) const {
    const auto* style = configuredScrollBarStyle();
    const QString styleSheet = scrollBarStyleSheet();
    if (!style && styleSheet.isNull())
        return;

    for (auto* bar : {view.verticalScrollBar(), view.horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar)) {
            if (style)
                scrollBar->setScrollBarStyle(*style);
            if (!styleSheet.isNull())
                scrollBar->setCustomStyleSheet(styleSheet);
        } else if (!styleSheet.isNull() && bar->styleSheet() != styleSheet) {
            bar->setStyleSheet(styleSheet);
        }
    }
    if (auto* overlay = OverlayScrollBar::find(view)) {
        if (style)
            overlay->setScrollBarStyle(*style);
        if (!styleSheet.isNull())
            overlay->setCustomStyleSheet(styleSheet);
    }
}

void PopupMenu::connectViewSignals() {
    if (!d->m_view)
        return;
    d->m_viewConnections.append(connect(d->m_view, &QAbstractItemView::clicked, this, &PopupMenu::activateItem));
    d->m_viewConnections.append(connect(d->m_view->verticalScrollBar(), &QScrollBar::valueChanged,
                                     this, &PopupMenu::hideSubmenus));
    d->m_viewConnections.append(connect(d->m_view->horizontalScrollBar(), &QScrollBar::valueChanged,
                                     this, &PopupMenu::hideSubmenus));
}

void PopupMenu::connectCurrentIndexSignal() {
    disconnect(d->m_currentIndexConnection);
    if (!d->m_view || !d->m_view->selectionModel())
        return;

    d->m_currentIndexConnection = connect(d->m_view->selectionModel(), &QItemSelectionModel::currentChanged,
                                       this, [this](const QModelIndex& current) {
        if (!current.isValid() && d->m_activeSubmenu)
            return;
        if (current.isValid() && d->m_activeSubmenu && d->m_submenuIndex != current)
            hideSubmenus();
        setHoveredIndex(current);
    });
}

void PopupMenu::activateItem(const QModelIndex& index) {
    if (!index.isValid() || !index.flags().testFlag(Qt::ItemIsEnabled)
        || !index.flags().testFlag(Qt::ItemIsSelectable))
        return;
    if (!index.data(PopupMenuItem::ChildrenRole).value<QList<PopupMenuNode>>().isEmpty()) {
        openSubmenu(index, true);
        return;
    }

    QPointer<PopupMenu> guard(this);
    QPointer<PopupMenu> root(rootMenu());
    const QList<int> path = itemPath(index);
    const QPersistentModelIndex persistent(index);
    emit itemTriggered(index);
    if (!guard || !root || !persistent.isValid())
        return;
    emit root->itemPathTriggered(path, persistent);
    if (guard && root && root->autoClose())
        root->close();
}

QList<int> PopupMenu::itemPath(const QModelIndex& index) const {
    QList<int> path;
    if (d->m_parentMenu)
        path = d->m_parentMenu->itemPath(d->m_parentMenu->d->m_submenuIndex);
    QModelIndex source = index;
    while (const auto* proxy = qobject_cast<const QAbstractProxyModel*>(source.model()))
        source = proxy->mapToSource(source);
    if (!source.isValid())
        return path;

    int logicalIndex = -1;
    for (int row = 0; row <= source.row(); ++row) {
        const QModelIndex item = source.model()->index(row, source.column(), source.parent());
        if (!item.data(PopupMenuItem::SeparatorRole).toBool()
            && item.data(PopupMenuItem::TypeRole).toInt() == static_cast<int>(PopupMenuRowType::Option))
            ++logicalIndex;
    }
    path.append(logicalIndex);
    return path;
}

void PopupMenu::openSubmenu(const QModelIndex& index, bool keyboard) {
    const auto children = index.data(PopupMenuItem::ChildrenRole).value<QList<PopupMenuNode>>();
    if (!index.isValid() || children.isEmpty() || !index.flags().testFlag(Qt::ItemIsEnabled)
        || !index.flags().testFlag(Qt::ItemIsSelectable)) {
        hideSubmenus();
        return;
    }
    if (d->m_activeSubmenu && d->m_submenuIndex == index && d->m_activeSubmenu->isVisible()) {
        if (keyboard) {
            d->m_activeSubmenu->setHoveredIndex(d->m_activeSubmenu->view()->currentIndex());
            d->m_activeSubmenu->view()->setFocus();
        }
        return;
    }

    hideSubmenus();
    auto* submenu = d->m_submenus.value(index).data();
    if (!submenu) {
        submenu = new PopupMenu(this);
        submenu->d->m_parentMenu = this;
        submenu->setGlassBackdropOwner(rootMenu()->glassBackdropOwner() ? rootMenu()->glassBackdropOwner() : parentWidget());
        if (const ThemeBinding* binding = themeBinding(); binding && binding->explicitContext())
            submenu->setThemeContext(binding->explicitContext());
        if (isGlassEnabled())
            submenu->setInheritedGlassBase(glassStyle());
        QPointer<PopupMenu> selfGuard(this);
        QPointer<PopupMenu> submenuGuard(submenu);
        if (ThemeBinding::ensureCurrentOutcome(submenu, this, true) == ThemeBinding::SyncOutcome::Destroyed
            || !selfGuard || !submenuGuard) {
            return;
        }
        submenu->applyScrollBarStyle();
        submenu->setPopupAnimation(nullptr);
        if (rootMenu()->windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus)) {
            submenu->setWindowFlag(Qt::WindowDoesNotAcceptFocus);
            submenu->setAttribute(Qt::WA_ShowWithoutActivating);
        }
        if (rootMenu()->testAttribute(Qt::WA_DontShowOnScreen))
            submenu->setAttribute(Qt::WA_DontShowOnScreen, true);
        submenu->setChildren(children);
        submenu->defaultModel()->setSelectionMode(index.data(PopupMenuItem::SubmenuMultiSelectionRole).toBool()
            ? DefaultPopupMenuModel::MultiSelection : DefaultPopupMenuModel::SingleSelection);
        d->m_submenus.insert(index, submenu);
    }
    d->m_activeSubmenu = submenu;
    d->m_submenuIndex = index;
    setHoveredIndex(index);
    if (keyboard)
        d->m_view->setCurrentIndex(index);
    submenu->applyStyle();

    int width = qMax(160, d->m_view->width());
    for (int row = 0; row < submenu->model()->rowCount(); ++row)
        width = qMax(width, submenu->view()->sizeHintForIndex(submenu->model()->index(row, 0)).width()
                             + submenu->layout()->contentsMargins().left()
                             + submenu->layout()->contentsMargins().right());
    const QScreen* screen = QGuiApplication::screenAt(d->m_view->viewport()->mapToGlobal(d->m_view->visualRect(index).topRight()));
    const QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);
    submenu->setAdaptiveHeight(qMax(1, qMin(width, available.width() - 2 * submenu->shadowRadius())));
    submenu->setContentFixedHeight(qMin(submenu->height() - submenu->shadowMargins().top()
                                       - submenu->shadowMargins().bottom(),
                                       qMax(1, available.height() - 2 * submenu->shadowRadius())));
    const QRect rowRect(d->m_view->viewport()->mapToGlobal(d->m_view->visualRect(index).topLeft()),
                        d->m_view->visualRect(index).size());
    // Inherit the parent's resolved placement; BasePopupDlg flips again only at a screen edge.
    if (d->m_parentMenu && arrowEdgeAlign == Qt::RightEdge)
        submenu->moveToTargetLeft(rowRect, Qt::AlignTop, 4);
    else
        submenu->moveToTargetRight(rowRect, Qt::AlignTop, 4);
    submenu->show();
    if (keyboard) {
        for (int row = 0; row < submenu->model()->rowCount(); ++row) {
            const QModelIndex first = submenu->model()->index(row, 0);
            if (first.flags().testFlag(Qt::ItemIsEnabled) && first.flags().testFlag(Qt::ItemIsSelectable)) {
                submenu->view()->setCurrentIndex(first);
                submenu->setHoveredIndex(first);
                break;
            }
        }
        submenu->view()->setFocus();
    } else {
        submenu->setHoveredIndex(QModelIndex());
    }
}

void PopupMenu::hideSubmenus() {
    if (d->m_activeSubmenu) {
        d->m_activeSubmenu->hideSubmenus();
        d->m_activeSubmenu->hide();
    }
    d->m_activeSubmenu.clear();
    d->m_submenuIndex = QPersistentModelIndex();
}

void PopupMenu::clearSubmenus() {
    hideSubmenus();
    const auto submenus = d->m_submenus;
    d->m_submenus.clear();
    for (const auto& submenu : submenus)
        if (submenu)
            submenu->deleteLater();
}

PopupMenu* PopupMenu::rootMenu() {
    return d->m_parentMenu ? d->m_parentMenu->rootMenu() : this;
}

PopupMenu* PopupMenu::menuAt(const QPoint& globalPos) {
    if (d->m_activeSubmenu && d->m_activeSubmenu->isVisible())
        if (auto* menu = d->m_activeSubmenu->menuAt(globalPos))
            return menu;
    const QMargins margins = shadowMargins();
    const QRect body = rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    return isVisible() && (body.contains(mapFromGlobal(globalPos)) || submenuTransitionRect().contains(globalPos))
        ? this : nullptr;
}

QRect PopupMenu::submenuTransitionRect() const {
    if (!d->m_view || !d->m_activeSubmenu || !d->m_activeSubmenu->isVisible() || !d->m_submenuIndex.isValid())
        return QRect();

    const QRect rowRect(d->m_view->viewport()->mapToGlobal(d->m_view->visualRect(d->m_submenuIndex).topLeft()),
                        d->m_view->visualRect(d->m_submenuIndex).size());
    const QMargins margins = d->m_activeSubmenu->shadowMargins();
    const QRect childBody = d->m_activeSubmenu->geometry().adjusted(margins.left(), margins.top(),
                                                                -margins.right(), -margins.bottom());
    if (childBody.left() > rowRect.right())
        return QRect(rowRect.right() + 1, rowRect.top(), childBody.left() - rowRect.right() - 1, rowRect.height());
    if (childBody.right() < rowRect.left())
        return QRect(childBody.right() + 1, rowRect.top(), rowRect.left() - childBody.right() - 1, rowRect.height());
    return QRect();
}

void PopupMenu::setHoveredIndex(const QModelIndex& index) {
    const QModelIndex hovered = d->m_view && index.model() == d->m_view->model()
        && index.flags().testFlag(Qt::ItemIsEnabled) && index.flags().testFlag(Qt::ItemIsSelectable)
        ? index : QModelIndex();
    if (d->m_hoveredIndex == hovered)
        return;

    const QPersistentModelIndex previous = d->m_hoveredIndex;
    d->m_hoveredIndex = hovered;
    if (auto* delegate = qobject_cast<PopupMenuItemDelegate*>(d->m_delegate.data()))
        delegate->setHoveredIndex(hovered);
    if (d->m_view) {
        if (previous.isValid())
            d->m_view->viewport()->update(d->m_view->visualRect(previous));
        if (hovered.isValid())
            d->m_view->viewport()->update(d->m_view->visualRect(hovered));
    }
}

void PopupMenu::updateHoveredItem(const QPoint& globalPos) {
    // Keep the active branch open while crossing the gap in either placement direction.
    if (submenuTransitionRect().contains(globalPos))
        return;

    if (d->m_overlayScrollBar && (d->m_overlayScrollBar->isDragging() || d->m_overlayScrollBar->containsGlobal(globalPos))) {
        if (!d->m_activeSubmenu)
            setHoveredIndex(QModelIndex());
        return;
    }

    const QPoint localPos = d->m_view->viewport()->mapFromGlobal(globalPos);
    if (d->m_view->viewport()->rect().contains(localPos)) {
        const QModelIndex index = d->m_view->indexAt(localPos);
        if (!index.isValid() || index.data(PopupMenuItem::SeparatorRole).toBool()
            || index.data(PopupMenuItem::TypeRole).toInt() != static_cast<int>(PopupMenuRowType::Option)) {
            if (!d->m_activeSubmenu)
                setHoveredIndex(QModelIndex());
            return;
        }
        setHoveredIndex(index);
        openSubmenu(index);
    } else if (!d->m_activeSubmenu) {
        setHoveredIndex(QModelIndex());
    }
}

bool PopupMenu::filterMenuChainEvent(QObject* watched, QEvent* event) {
    const auto type = event->type();
    if (type != QEvent::MouseMove && type != QEvent::MouseButtonPress
        && type != QEvent::MouseButtonRelease)
        return false;

    const auto* mouse = static_cast<QMouseEvent*>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPoint pos = mouse->globalPosition().toPoint();
#else
    const QPoint pos = mouse->globalPos();
#endif
    auto* target = menuAt(pos);
    if (type == QEvent::MouseMove) {
        if (target)
            target->updateHoveredItem(pos);
        for (auto* menu = this; menu; menu = menu->d->m_activeSubmenu.data())
            if (menu != target && !menu->d->m_activeSubmenu)
                menu->setHoveredIndex(QModelIndex());
        const auto* widget = qobject_cast<QWidget*>(watched);
        if (target && widget && widget->window() != target->window())
            return true;
        const auto* window = qobject_cast<QWindow*>(watched);
        if (target && window && window != target->windowHandle())
            return true;
        return false;
    }
    if (type == QEvent::MouseButtonRelease && mouse->button() == Qt::LeftButton && d->m_submenuMousePress) {
        const QPointer<PopupMenu> pressedMenu = d->m_pressedMenu;
        const QPersistentModelIndex pressedIndex = d->m_pressedIndex;
        d->m_pressedMenu.clear();
        d->m_pressedIndex = QPersistentModelIndex();
        d->m_submenuMousePress = false;
        if (target && target == pressedMenu && pressedIndex.isValid()
            && target->view()->indexAt(target->view()->viewport()->mapFromGlobal(pos)) == pressedIndex)
            target->activateItem(pressedIndex);
        return true;
    }
    if (!target) {
        if (d->m_activeSubmenu && type == QEvent::MouseButtonPress) {
            close();
            return true;
        }
        return false;
    }

    if (type == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton && d->m_activeSubmenu) {
        if (target->d->m_overlayScrollBar && target->d->m_overlayScrollBar->containsGlobal(pos))
            return false;
        const QPoint localPos = target->view()->viewport()->mapFromGlobal(pos);
        if (target->view()->viewport()->rect().contains(localPos)) {
            // Native popup grabs can deliver a parent-row click to the child window.
            d->m_pressedMenu = target;
            d->m_pressedIndex = target->view()->indexAt(localPos);
            d->m_submenuMousePress = true;
            return true;
        }
    }
    return false;
}

} // namespace animatedwidgets

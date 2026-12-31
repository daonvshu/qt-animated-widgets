#pragma once

#include "animatedwidgets/popups/basepopupdlg.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/popups/popupmenugroup.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QScopedPointer>
#include <QPointer>
#include <QStringList>

#include <functional>

class QAbstractItemDelegate;
class QAbstractItemModel;
class QAbstractItemView;

namespace animatedwidgets {

class DefaultPopupMenuModel;
class GroupedPopupMenuModel;
class IPopupMenuStyle;
class PopupMenuListStyle;

class PopupMenu : public BasePopupDlg {
    Q_OBJECT
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)

    Q_PROPERTY(QString popupBackground READ popupBackground WRITE setPopupBackground)
    Q_PROPERTY(QColor popupBorder READ popupBorder WRITE setPopupBorder)
    Q_PROPERTY(QColor popupShadowColor READ popupShadowColor WRITE setPopupShadowColor)
    Q_PROPERTY(int popupBorderWidth READ popupBorderWidth WRITE setPopupBorderWidth)
    Q_PROPERTY(int popupCornerRadius READ popupCornerRadius WRITE setPopupCornerRadius)
    Q_PROPERTY(int popupShadowRadius READ popupShadowRadius WRITE setPopupShadowRadius)
    Q_PROPERTY(bool popupShadowVisible READ popupShadowVisible WRITE setPopupShadowVisible)
    Q_PROPERTY(bool popupBorderVisible READ popupBorderVisible WRITE setPopupBorderVisible)

    Q_PROPERTY(QColor listBackground READ listBackground WRITE setListBackground)
    Q_PROPERTY(QColor itemBackground READ itemBackground WRITE setItemBackground)
    Q_PROPERTY(QColor itemHoverBackground READ itemHoverBackground WRITE setItemHoverBackground)
    Q_PROPERTY(QColor itemSelectedBackground READ itemSelectedBackground WRITE setItemSelectedBackground)
    Q_PROPERTY(QColor itemText READ itemText WRITE setItemText)
    Q_PROPERTY(QColor itemHoverText READ itemHoverText WRITE setItemHoverText)
    Q_PROPERTY(QColor itemSelectedText READ itemSelectedText WRITE setItemSelectedText)
    Q_PROPERTY(QColor itemDisabledText READ itemDisabledText WRITE setItemDisabledText)
    Q_PROPERTY(bool itemSelectedBold READ itemSelectedBold WRITE setItemSelectedBold)
    Q_PROPERTY(QColor separatorColor READ separatorColor WRITE setSeparatorColor)
    Q_PROPERTY(QColor groupTitleText READ groupTitleText WRITE setGroupTitleText)

    Q_PROPERTY(QString scrollBarHandleNormal READ scrollBarHandleNormal WRITE setScrollBarHandleNormal)
    Q_PROPERTY(QString scrollBarHandleHover READ scrollBarHandleHover WRITE setScrollBarHandleHover)
    Q_PROPERTY(QString scrollBarHandlePressed READ scrollBarHandlePressed WRITE setScrollBarHandlePressed)
    Q_PROPERTY(QString scrollBarHandleDisabled READ scrollBarHandleDisabled WRITE setScrollBarHandleDisabled)
    Q_PROPERTY(int scrollBarExtent READ scrollBarExtent WRITE setScrollBarExtent)
    Q_PROPERTY(int scrollBarHandleThickness READ scrollBarHandleThickness WRITE setScrollBarHandleThickness)
    Q_PROPERTY(int scrollBarMinimumHandleLength READ scrollBarMinimumHandleLength WRITE setScrollBarMinimumHandleLength)
    Q_PROPERTY(int scrollBarCornerRadius READ scrollBarCornerRadius WRITE setScrollBarCornerRadius)
    Q_PROPERTY(int scrollBarEndInset READ scrollBarEndInset WRITE setScrollBarEndInset)
    Q_PROPERTY(int scrollBarAnimationDuration READ scrollBarAnimationDuration WRITE setScrollBarAnimationDuration)
    Q_PROPERTY(bool scrollBarAutoHideEnabled READ scrollBarAutoHideEnabled WRITE setScrollBarAutoHideEnabled)
    Q_PROPERTY(int scrollBarAutoHideDelay READ scrollBarAutoHideDelay WRITE setScrollBarAutoHideDelay)
    Q_PROPERTY(int scrollBarAutoHideAnimationDuration READ scrollBarAutoHideAnimationDuration WRITE setScrollBarAutoHideAnimationDuration)
    Q_PROPERTY(double scrollBarIdleOpacity READ scrollBarIdleOpacity WRITE setScrollBarIdleOpacity)

public:
    using ViewFactory = std::function<QAbstractItemView*(QWidget*)>;

    explicit PopupMenu(QWidget* parent = nullptr);
    ~PopupMenu() override;

    QAbstractItemView* view() const;
    void setViewFactory(ViewFactory factory);
    void setView(QAbstractItemView* view);

    QWidget* topWidget() const;
    // Takes ownership; replacing or clearing the slot deletes its previous widget.
    void setTopWidget(QWidget* widget);
    QWidget* bottomWidget() const;
    // Takes ownership; replacing or clearing the slot deletes its previous widget.
    void setBottomWidget(QWidget* widget);

    QAbstractItemDelegate* itemDelegate() const;
    void setItemDelegate(QAbstractItemDelegate* delegate);

    IPopupMenuStyle* popupStyle() const;
    void setPopupStyle(IPopupMenuStyle* style);
    void refreshStyle();
    void setSurfaceMetrics(int radius, int cornerRadius);
    PopupMenuListStyle* listStyle() const;
    void setListStyle(PopupMenuListStyle* style);

    void clearPopupBackgroundOverride();
    void clearPopupBorderOverride();
    void clearPopupCornerRadiusOverride();
    void clearPopupBorderWidthOverride();
    void clearItemTextOverride();
    void clearSeparatorColorOverride();
    void clearGroupTitleTextOverride();

    bool iconHint() const;
    virtual void setIconHint(bool enabled);

    QString popupBackground() const;
    QColor popupBackgroundColor() const;
    void setPopupBackground(const QString& css);
    void setPopupBackground(const QColor& color);
    SurfaceFill popupBackgroundFill() const;
    void setPopupBackgroundFill(const SurfaceFill& fill);
    QColor popupBorder() const;
    void setPopupBorder(const QColor& color);
    QColor popupShadowColor() const;
    void setPopupShadowColor(const QColor& color);
    int popupBorderWidth() const;
    void setPopupBorderWidth(int width);
    int popupCornerRadius() const;
    void setPopupCornerRadius(int radius);
    int popupShadowRadius() const;
    void setPopupShadowRadius(int radius);
    bool popupShadowVisible() const;
    void setPopupShadowVisible(bool visible);
    bool popupBorderVisible() const;
    void setPopupBorderVisible(bool visible);

    QColor listBackground() const;
    void setListBackground(const QColor& color);
    QColor itemBackground() const;
    void setItemBackground(const QColor& color);
    QColor itemHoverBackground() const;
    void setItemHoverBackground(const QColor& color);
    QColor itemSelectedBackground() const;
    void setItemSelectedBackground(const QColor& color);
    QColor itemText() const;
    void setItemText(const QColor& color);
    QColor itemHoverText() const;
    void setItemHoverText(const QColor& color);
    QColor itemSelectedText() const;
    void setItemSelectedText(const QColor& color);
    QColor itemDisabledText() const;
    void setItemDisabledText(const QColor& color);
    bool itemSelectedBold() const;
    void setItemSelectedBold(bool bold);
    QColor separatorColor() const;
    void setSeparatorColor(const QColor& color);
    QColor groupTitleText() const;
    void setGroupTitleText(const QColor& color);

    ScrollBarAppearance scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarAppearance& style);

    QString scrollBarHandleNormal() const;
    void setScrollBarHandleNormal(const QString& value);
    void setScrollBarHandleNormal(const QColor& value);
    QString scrollBarHandleHover() const;
    void setScrollBarHandleHover(const QString& value);
    void setScrollBarHandleHover(const QColor& value);
    QString scrollBarHandlePressed() const;
    void setScrollBarHandlePressed(const QString& value);
    void setScrollBarHandlePressed(const QColor& value);
    QString scrollBarHandleDisabled() const;
    void setScrollBarHandleDisabled(const QString& value);
    void setScrollBarHandleDisabled(const QColor& value);

    int scrollBarExtent() const;
    void setScrollBarExtent(int value);
    int scrollBarHandleThickness() const;
    void setScrollBarHandleThickness(int value);
    int scrollBarMinimumHandleLength() const;
    void setScrollBarMinimumHandleLength(int value);
    int scrollBarCornerRadius() const;
    void setScrollBarCornerRadius(int value);
    int scrollBarEndInset() const;
    void setScrollBarEndInset(int value);

    int scrollBarAnimationDuration() const;
    void setScrollBarAnimationDuration(int value);

    bool scrollBarAutoHideEnabled() const;
    void setScrollBarAutoHideEnabled(bool value);
    int scrollBarAutoHideDelay() const;
    void setScrollBarAutoHideDelay(int value);
    int scrollBarAutoHideAnimationDuration() const;
    void setScrollBarAutoHideAnimationDuration(int value);
    double scrollBarIdleOpacity() const;
    void setScrollBarIdleOpacity(double value);

    QString scrollBarStyleSheet() const;
    void setScrollBarStyleSheet(const QString& styleSheet);

    QAbstractItemModel* model() const;
    virtual void setModel(QAbstractItemModel* model);
    DefaultPopupMenuModel* defaultModel() const;
    GroupedPopupMenuModel* groupedModel() const;
    void setStrings(const QStringList& strings);
    void setItems(const QList<PopupMenuItem>& items);
    void setGroups(const QList<PopupMenuGroup>& groups);
    void setChildren(const QList<PopupMenuNode>& children);

    PopupMenu* activeSubmenu() const;

    bool autoClose() const;
    void setAutoClose(bool enabled);

    virtual void setPopupSize(const QSize& size);
    virtual void setAdaptiveHeight(int width, int maximumVisibleItems = 0);
    void showAt(const QPoint& globalPos);
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void itemTriggered(const QModelIndex& index);
    // Path components exclude separators and headings; index belongs to the leaf's menu model.
    void itemPathTriggered(const QList<int>& path, const QModelIndex& index);

protected:
    explicit PopupMenu(QWidget* parent, bool deferThemeInit);
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    bool precheckSurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                              bool forceFullSync, QString* errorOut) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void onThemeGeometryChanged() override;
    void onThemeGlassChanged() override;
    void onThemeOverridesReset() override;
    void onThemeContextChanged(ThemeContext* context) override;
    void onThemeAnchorChanged(QWidget* anchor) override;
    virtual void onStyleApplied();

    void hideEvent(QHideEvent* event) override;
    QMargins effectiveContentsMargins() const override;
    qreal glassEdgeHighlightBorderWidth() const override;
    void initLayoutOption(ShadowSurfaceLayoutOption& option) const override;
    void initPaintOption(ShadowSurfacePaintOption& option) const override;
    SurfaceFillPainter::Cache* surfaceFillCache() const override;
    virtual bool includeListInAdaptiveHeight() const;
    virtual void applyScrollBarStyle();
    void applyScrollBarStyleTo(QAbstractItemView& view) const;

private:
    void createDefaultView();
    void applyStyle();
    const ScrollBarAppearance* configuredScrollBarStyle() const;
    void refreshScrollBarStyles();
    void connectViewSignals();
    void connectCurrentIndexSignal();
    void setSlotWidget(QPointer<QWidget>& slot, QWidget* widget, bool top);
    void activateItem(const QModelIndex& index);
    void openSubmenu(const QModelIndex& index, bool keyboard = false);
    void hideSubmenus();
    void clearSubmenus();
    void updateHoveredItem(const QPoint& globalPos);
    void setHoveredIndex(const QModelIndex& index);
    bool filterMenuChainEvent(QObject* watched, QEvent* event);
    PopupMenu* rootMenu();
    PopupMenu* menuAt(const QPoint& globalPos);
    QRect submenuTransitionRect() const;
    QList<int> itemPath(const QModelIndex& index) const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/popups/basepopupdlg.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/popups/popupmenugroup.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"

#include <QScopedPointer>
#include <QPointer>
#include <QStringList>

#include <functional>

class QAbstractItemDelegate;
class QAbstractItemModel;
class QAbstractItemView;

namespace animatedwidgets {

class DefaultPopupMenuStyle;
class DefaultPopupMenuModel;
class GroupedPopupMenuModel;
class PopupMenuItemDelegate;
class PopupMenuStyle;
class PopupMenuListStyle;

class PopupMenu : public BasePopupDlg {
    Q_OBJECT
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)

    Q_PROPERTY(QColor scrollBarHandleNormal READ scrollBarHandleNormal WRITE setScrollBarHandleNormal)
    Q_PROPERTY(QColor scrollBarHandleHover READ scrollBarHandleHover WRITE setScrollBarHandleHover)
    Q_PROPERTY(QColor scrollBarHandlePressed READ scrollBarHandlePressed WRITE setScrollBarHandlePressed)
    Q_PROPERTY(QColor scrollBarHandleDisabled READ scrollBarHandleDisabled WRITE setScrollBarHandleDisabled)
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

    PopupMenuStyle* popupStyle() const;
    void setPopupStyle(PopupMenuStyle* style);
    void refreshStyle();
    void setSurfaceMetrics(int radius, int cornerRadius);
    PopupMenuListStyle* listStyle() const;
    void setListStyle(PopupMenuListStyle* style);

    bool iconHint() const;
    virtual void setIconHint(bool enabled);

    ScrollBarStyle scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarStyle& style);

    QColor scrollBarHandleNormal() const;
    void setScrollBarHandleNormal(const QColor& value);
    QColor scrollBarHandleHover() const;
    void setScrollBarHandleHover(const QColor& value);
    QColor scrollBarHandlePressed() const;
    void setScrollBarHandlePressed(const QColor& value);
    QColor scrollBarHandleDisabled() const;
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

signals:
    void itemTriggered(const QModelIndex& index);
    // Path components exclude separators and headings; index belongs to the leaf's menu model.
    void itemPathTriggered(const QList<int>& path, const QModelIndex& index);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    virtual bool includeListInAdaptiveHeight() const;
    virtual void applyScrollBarStyle();
    void applyScrollBarStyleTo(QAbstractItemView& view) const;

private:
    void createDefaultView();
    void applyStyle();
    const ScrollBarStyle* configuredScrollBarStyle() const;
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

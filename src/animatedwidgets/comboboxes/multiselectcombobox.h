#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/tags/tagstyle.h"

#include <QModelIndex>
#include <QStringList>
#include <functional>
#include <optional>

class QHBoxLayout;
class QLabel;
class QScrollArea;

namespace animatedwidgets {

class DefaultPopupMenuModel;
class HoverIconButton;
class LineEdit;
class PopupMenuFilterModel;
class TagWidget;

class MultiSelectComboBox : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(bool searchable READ isSearchable WRITE setSearchable)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(int tagSpacing READ tagSpacing WRITE setTagSpacing)
    Q_PROPERTY(QColor tagBackground READ tagBackground WRITE setTagBackground)
    Q_PROPERTY(QColor tagBorder READ tagBorder WRITE setTagBorder)
    Q_PROPERTY(QColor tagContent READ tagContent WRITE setTagContent)
    Q_PROPERTY(int tagCornerRadius READ tagCornerRadius WRITE setTagCornerRadius)
    Q_PROPERTY(int tagBorderWidth READ tagBorderWidth WRITE setTagBorderWidth)
    Q_PROPERTY(int tagContentPadding READ tagContentPadding WRITE setTagContentPadding)
    Q_PROPERTY(QSize tagIconSize READ tagIconSize WRITE setTagIconSize)
    Q_PROPERTY(int tagIconSpacing READ tagIconSpacing WRITE setTagIconSpacing)
    Q_PROPERTY(bool tagCloseButtonVisible READ tagCloseButtonVisible WRITE setTagCloseButtonVisible)
    Q_PROPERTY(QIcon tagCloseIcon READ tagCloseIcon WRITE setTagCloseIcon)
    Q_PROPERTY(QSize tagCloseIconSize READ tagCloseIconSize WRITE setTagCloseIconSize)
    Q_PROPERTY(int tagCloseButtonSize READ tagCloseButtonSize WRITE setTagCloseButtonSize)
    Q_PROPERTY(bool clearButtonVisible READ clearButtonVisible WRITE setClearButtonVisible)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible)
    Q_PROPERTY(QIcon arrowIcon READ arrowIcon WRITE setArrowIcon)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool tagIconHint READ tagIconHint WRITE setTagIconHint)
    Q_PROPERTY(bool clearIconHint READ clearIconHint WRITE setClearIconHint)
    Q_PROPERTY(bool arrowIconHint READ arrowIconHint WRITE setArrowIconHint)
    Q_PROPERTY(bool popupIconHint READ popupIconHint WRITE setPopupIconHint)
    Q_PROPERTY(QSize arrowIconSize READ arrowIconSize WRITE setArrowIconSize)
    Q_PROPERTY(int popupWidth READ popupWidth WRITE setPopupWidth)
    Q_PROPERTY(int maxVisibleItems READ maxVisibleItems WRITE setMaxVisibleItems)

    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)
    Q_PROPERTY(QColor popupScrollBarHandleNormal READ popupScrollBarHandleNormal WRITE setPopupScrollBarHandleNormal)
    Q_PROPERTY(QColor popupScrollBarHandleHover READ popupScrollBarHandleHover WRITE setPopupScrollBarHandleHover)
    Q_PROPERTY(QColor popupScrollBarHandlePressed READ popupScrollBarHandlePressed WRITE setPopupScrollBarHandlePressed)
    Q_PROPERTY(QColor popupScrollBarHandleDisabled READ popupScrollBarHandleDisabled WRITE setPopupScrollBarHandleDisabled)
    Q_PROPERTY(int popupScrollBarExtent READ popupScrollBarExtent WRITE setPopupScrollBarExtent)
    Q_PROPERTY(int popupScrollBarHandleThickness READ popupScrollBarHandleThickness WRITE setPopupScrollBarHandleThickness)
    Q_PROPERTY(int popupScrollBarMinimumHandleLength READ popupScrollBarMinimumHandleLength WRITE setPopupScrollBarMinimumHandleLength)
    Q_PROPERTY(int popupScrollBarCornerRadius READ popupScrollBarCornerRadius WRITE setPopupScrollBarCornerRadius)
    Q_PROPERTY(int popupScrollBarEndInset READ popupScrollBarEndInset WRITE setPopupScrollBarEndInset)
    Q_PROPERTY(int popupScrollBarAnimationDuration READ popupScrollBarAnimationDuration WRITE setPopupScrollBarAnimationDuration)
    Q_PROPERTY(bool popupScrollBarAutoHideEnabled READ popupScrollBarAutoHideEnabled WRITE setPopupScrollBarAutoHideEnabled)
    Q_PROPERTY(int popupScrollBarAutoHideDelay READ popupScrollBarAutoHideDelay WRITE setPopupScrollBarAutoHideDelay)
    Q_PROPERTY(int popupScrollBarAutoHideAnimationDuration READ popupScrollBarAutoHideAnimationDuration WRITE setPopupScrollBarAutoHideAnimationDuration)
    Q_PROPERTY(double popupScrollBarIdleOpacity READ popupScrollBarIdleOpacity WRITE setPopupScrollBarIdleOpacity)

public:
    using TagStyleFactory = std::function<TagStyle(const QModelIndex&)>;

    explicit MultiSelectComboBox(QWidget* parent = nullptr);
    ~MultiSelectComboBox() override;

    void setStrings(const QStringList& strings);
    void setItems(const QList<PopupMenuItem>& items);
    DefaultPopupMenuModel* model() const;
    PopupMenuFilterModel* filterModel() const;
    LineEdit* editor() const;
    HoverIconButton* clearButton() const;
    HoverIconButton* arrowButton() const;
    PopupMenu* currentPopup() const;

    QList<int> selectedIndexes() const;
    void setSelectedIndexes(const QList<int>& indexes);

    bool isSearchable() const;
    void setSearchable(bool searchable);
    QString placeholderText() const;
    void setPlaceholderText(const QString& text);
    QString searchText() const;
    void setSearchText(const QString& text);

    int contentPadding() const;
    void setContentPadding(int padding);
    int tagSpacing() const;
    void setTagSpacing(int spacing);
    TagStyle tagStyle() const;
    void setTagStyle(const TagStyle& style);
    // Receives a source-model index; an empty factory restores the shared tag style.
    void setTagStyleFactory(TagStyleFactory factory);
    void refreshTags();

    QColor tagBackground() const;
    void setTagBackground(const QColor& color);
    QColor tagBorder() const;
    void setTagBorder(const QColor& color);
    QColor tagContent() const;
    void setTagContent(const QColor& color);
    int tagCornerRadius() const;
    void setTagCornerRadius(int radius);
    int tagBorderWidth() const;
    void setTagBorderWidth(int width);
    int tagContentPadding() const;
    void setTagContentPadding(int padding);
    QSize tagIconSize() const;
    void setTagIconSize(const QSize& size);
    int tagIconSpacing() const;
    void setTagIconSpacing(int spacing);

    bool tagCloseButtonVisible() const;
    void setTagCloseButtonVisible(bool visible);
    QIcon tagCloseIcon() const;
    void setTagCloseIcon(const QIcon& icon);
    QSize tagCloseIconSize() const;
    void setTagCloseIconSize(const QSize& size);
    int tagCloseButtonSize() const;
    void setTagCloseButtonSize(int size);
    bool clearButtonVisible() const;
    void setClearButtonVisible(bool visible);
    bool arrowVisible() const;
    void setArrowVisible(bool visible);
    QIcon arrowIcon() const;
    void setArrowIcon(const QIcon& icon);
    bool iconHint() const;
    void setIconHint(bool enabled);
    bool tagIconHint() const;
    void setTagIconHint(bool enabled);
    bool clearIconHint() const;
    void setClearIconHint(bool enabled);
    bool arrowIconHint() const;
    void setArrowIconHint(bool enabled);
    bool popupIconHint() const;
    void setPopupIconHint(bool enabled);
    QSize arrowIconSize() const;
    void setArrowIconSize(const QSize& size);

    int popupWidth() const;
    void setPopupWidth(int width);
    int maxVisibleItems() const;
    void setMaxVisibleItems(int count);
    ScrollBarStyle popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarStyle& style);

    QColor popupScrollBarHandleNormal() const;
    void setPopupScrollBarHandleNormal(const QColor& value);
    QColor popupScrollBarHandleHover() const;
    void setPopupScrollBarHandleHover(const QColor& value);
    QColor popupScrollBarHandlePressed() const;
    void setPopupScrollBarHandlePressed(const QColor& value);
    QColor popupScrollBarHandleDisabled() const;
    void setPopupScrollBarHandleDisabled(const QColor& value);

    int popupScrollBarExtent() const;
    void setPopupScrollBarExtent(int value);
    int popupScrollBarHandleThickness() const;
    void setPopupScrollBarHandleThickness(int value);
    int popupScrollBarMinimumHandleLength() const;
    void setPopupScrollBarMinimumHandleLength(int value);
    int popupScrollBarCornerRadius() const;
    void setPopupScrollBarCornerRadius(int value);
    int popupScrollBarEndInset() const;
    void setPopupScrollBarEndInset(int value);

    int popupScrollBarAnimationDuration() const;
    void setPopupScrollBarAnimationDuration(int value);

    bool popupScrollBarAutoHideEnabled() const;
    void setPopupScrollBarAutoHideEnabled(bool value);
    int popupScrollBarAutoHideDelay() const;
    void setPopupScrollBarAutoHideDelay(int value);
    int popupScrollBarAutoHideAnimationDuration() const;
    void setPopupScrollBarAutoHideAnimationDuration(int value);
    double popupScrollBarIdleOpacity() const;
    void setPopupScrollBarIdleOpacity(double value);

    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void clearSelection();
    void showPopup();
    void hidePopup();

signals:
    void selectedIndexesChanged(const QList<int>& indexes);
    void searchTextChanged(const QString& text);
    void popupAboutToShow(PopupMenu* popup);

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void updateContentLayout();
    void ensureEditorVisible();
    void schedulePopupLayout();
    void updatePopupLayout();
    void movePopupSelection(int direction);
    void removeTag(int itemIndex);

    DefaultPopupMenuModel* m_model = nullptr;
    PopupMenuFilterModel* m_filterModel = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_content = nullptr;
    QWidget* m_body = nullptr;
    QHBoxLayout* m_contentLayout = nullptr;
    QHBoxLayout* m_bodyLayout = nullptr;
    LineEdit* m_editor = nullptr;
    QLabel* m_placeholder = nullptr;
    HoverIconButton* m_clearButton = nullptr;
    HoverIconButton* m_arrowButton = nullptr;
    QList<TagWidget*> m_tags;
    QPointer<PopupMenu> m_popup;
    QPointer<QLabel> m_emptyLabel;

    TagStyle m_tagStyle;
    TagStyleFactory m_tagStyleFactory;
    std::optional<ScrollBarStyle> m_popupScrollBarStyle;
    QString m_scrollBarStyleSheet;
    int m_contentPadding = 6;
    int m_tagSpacing = 4;
    int m_popupWidth = 0;
    int m_maxVisibleItems = 8;
    bool m_searchable = true;
    bool m_clearButtonVisible = true;
    bool m_arrowVisible = true;
    bool m_popupIconHint = false;
    bool m_popupLayoutPending = false;
    bool m_preediting = false;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using MultiSelectComboBox = animatedwidgets::MultiSelectComboBox;
#endif

#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/labels/tagappearance.h"

#include <QScopedPointer>
#include <QModelIndex>
#include <QStringList>
#include <functional>


namespace animatedwidgets {

class DefaultPopupMenuModel;
class HoverIconButton;
class LineEdit;
class PopupMenuFilterModel;

class MultiSelectComboBox : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(bool searchable READ isSearchable WRITE setSearchable)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(int tagSpacing READ tagSpacing WRITE setTagSpacing)
    Q_PROPERTY(QString tagBackground READ tagBackground WRITE setTagBackground)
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
    Q_PROPERTY(QIcon clearIcon READ clearIcon WRITE setClearIcon)
    Q_PROPERTY(QSize clearIconSize READ clearIconSize WRITE setClearIconSize)
    Q_PROPERTY(int clearButtonSize READ clearButtonSize WRITE setClearButtonSize)
    Q_PROPERTY(QColor clearButtonNormalColor READ clearButtonNormalColor WRITE setClearButtonNormalColor)
    Q_PROPERTY(QColor clearButtonHoverColor READ clearButtonHoverColor WRITE setClearButtonHoverColor)
    Q_PROPERTY(QColor clearButtonPressedColor READ clearButtonPressedColor WRITE setClearButtonPressedColor)
    Q_PROPERTY(QColor clearButtonBackgroundHover READ clearButtonBackgroundHover WRITE setClearButtonBackgroundHover)
    Q_PROPERTY(QColor clearButtonBackgroundPressed READ clearButtonBackgroundPressed WRITE setClearButtonBackgroundPressed)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible)
    Q_PROPERTY(QIcon arrowIcon READ arrowIcon WRITE setArrowIcon)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool tagIconHint READ tagIconHint WRITE setTagIconHint)
    Q_PROPERTY(bool clearIconHint READ clearIconHint WRITE setClearIconHint)
    Q_PROPERTY(bool arrowIconHint READ arrowIconHint WRITE setArrowIconHint)
    Q_PROPERTY(bool popupIconHint READ popupIconHint WRITE setPopupIconHint)
    Q_PROPERTY(QSize arrowIconSize READ arrowIconSize WRITE setArrowIconSize)
    Q_PROPERTY(int popupWidth READ popupWidth WRITE setPopupWidth)
    Q_PROPERTY(bool fitPopupItems READ fitPopupItems WRITE setFitPopupItems)
    Q_PROPERTY(int maxVisibleItems READ maxVisibleItems WRITE setMaxVisibleItems)
    Q_PROPERTY(QString emptyText READ emptyText WRITE setEmptyText)

    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)

public:
    using TagStyleFactory = std::function<TagAppearance(const QModelIndex&)>;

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
    TagAppearance tagStyle() const;
    void setTagStyle(const TagAppearance& style);
    // Receives a source-model index; an empty factory restores the shared tag style.
    void setTagStyleFactory(TagStyleFactory factory);
    void refreshTags();

    QString tagBackground() const;
    void setTagBackground(const QString& css);
    void setTagBackground(const QColor& color);
    void setTagBackground(const SurfaceFill& fill);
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
    QIcon clearIcon() const;
    void setClearIcon(const QIcon& icon);
    QSize clearIconSize() const;
    void setClearIconSize(const QSize& size);
    int clearButtonSize() const;
    void setClearButtonSize(int size);
    QColor clearButtonNormalColor() const;
    void setClearButtonNormalColor(const QColor& color);
    QColor clearButtonHoverColor() const;
    void setClearButtonHoverColor(const QColor& color);
    QColor clearButtonPressedColor() const;
    void setClearButtonPressedColor(const QColor& color);
    QColor clearButtonBackgroundHover() const;
    void setClearButtonBackgroundHover(const QColor& color);
    QColor clearButtonBackgroundPressed() const;
    void setClearButtonBackgroundPressed(const QColor& color);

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
    bool fitPopupItems() const;
    void setFitPopupItems(bool enabled);
    int maxVisibleItems() const;
    void setMaxVisibleItems(int count);
    QString emptyText() const;
    void setEmptyText(const QString& text);
    DefaultPopupMenuStyle popupStyle() const;
    void setPopupStyle(const DefaultPopupMenuStyle& style);
    DefaultPopupMenuListStyle popupListStyle() const;
    void setPopupListStyle(const DefaultPopupMenuListStyle& style);
    ScrollBarAppearance popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarAppearance& style);
    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void clearSelection();
    void showPopup();
    void hidePopup();

signals:
    void selectedIndexesChanged(const QList<int>& indexes);
    void searchTextChanged(const QString& text);
    void popupAboutToShow(PopupMenu* popup);

protected:
    QVector<SemanticPropertyBinding> compositeSemanticBindings(const QString& widgetType) const override;
    void captureCompositeThemeDefaults(WidgetStyleData& defaults) const override;
    void applyCompositeThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                  bool& geometryChanged, bool& visualChanged) override;
    bool event(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void onGlassChanged() override;

private:
    void syncManagedChildrenTheme();
    void syncTagTheme(class TagWidget* tag) const;
    void updateContentLayout();
    void ensureEditorVisible();
    void schedulePopupLayout();
    void updatePopupLayout();
    void movePopupSelection(int direction);
    void removeTag(int itemIndex);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using MultiSelectComboBox = animatedwidgets::MultiSelectComboBox;
#endif

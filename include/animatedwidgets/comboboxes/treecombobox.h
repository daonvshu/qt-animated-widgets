#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QColor>
#include <QScopedPointer>
#include <QString>

#include "animatedwidgets/comboboxes/hierarchicalcombobox.h"

namespace animatedwidgets {

class TreePopupMenu;

class TreeComboBox : public HierarchicalComboBox {
    Q_OBJECT
    Q_PROPERTY(bool searchable READ searchable WRITE setSearchable)
    Q_PROPERTY(QString searchPlaceholderText READ searchPlaceholderText WRITE setSearchPlaceholderText)
    Q_PROPERTY(int searchSpacing READ searchSpacing WRITE setSearchSpacing)
    Q_PROPERTY(QString emptyText READ emptyText WRITE setEmptyText)
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)
    Q_PROPERTY(QColor searchBackgroundNormal READ searchBackgroundNormal WRITE setSearchBackgroundNormal)
    Q_PROPERTY(QColor searchBackgroundHover READ searchBackgroundHover WRITE setSearchBackgroundHover)
    Q_PROPERTY(QColor searchBackgroundFocus READ searchBackgroundFocus WRITE setSearchBackgroundFocus)
    Q_PROPERTY(QColor searchBorderNormal READ searchBorderNormal WRITE setSearchBorderNormal)
    Q_PROPERTY(QColor searchBorderHover READ searchBorderHover WRITE setSearchBorderHover)
    Q_PROPERTY(QColor searchBorderFocus READ searchBorderFocus WRITE setSearchBorderFocus)
    Q_PROPERTY(QColor searchTextColor READ searchTextColor WRITE setSearchTextColor)
    Q_PROPERTY(QColor searchIconColor READ searchIconColor WRITE setSearchIconColor)
    Q_PROPERTY(int searchBorderWidth READ searchBorderWidth WRITE setSearchBorderWidth)
    Q_PROPERTY(bool searchBorderVisible READ isSearchBorderVisible WRITE setSearchBorderVisible)
    Q_PROPERTY(int searchCornerRadius READ searchCornerRadius WRITE setSearchCornerRadius)

public:
    explicit TreeComboBox(QWidget* parent = nullptr);
    ~TreeComboBox() override;

    bool searchable() const;
    void setSearchable(bool enabled);

    QString searchPlaceholderText() const;
    void setSearchPlaceholderText(const QString& text);
    int searchSpacing() const;
    void setSearchSpacing(int spacing);
    QString emptyText() const;
    void setEmptyText(const QString& text);

    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);

    QColor searchBackgroundNormal() const;
    void setSearchBackgroundNormal(const QColor& color);
    QColor searchBackgroundHover() const;
    void setSearchBackgroundHover(const QColor& color);
    QColor searchBackgroundFocus() const;
    void setSearchBackgroundFocus(const QColor& color);

    QColor searchBorderNormal() const;
    void setSearchBorderNormal(const QColor& color);
    QColor searchBorderHover() const;
    void setSearchBorderHover(const QColor& color);
    QColor searchBorderFocus() const;
    void setSearchBorderFocus(const QColor& color);

    QColor searchTextColor() const;
    void setSearchTextColor(const QColor& color);
    QColor searchIconColor() const;
    void setSearchIconColor(const QColor& color);

    int searchBorderWidth() const;
    void setSearchBorderWidth(int width);
    bool isSearchBorderVisible() const;
    void setSearchBorderVisible(bool visible);
    int searchCornerRadius() const;
    void setSearchCornerRadius(int radius);

protected:
    QStringList themeTypeChain() const override;
    void captureComboThemeDefaults(WidgetStyleData& defaults) const override;
    void applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                              bool& geometryChanged, bool& visualChanged) override;
    ComboListPopup* createPopup() override;
    void configurePopup(ComboListPopup* popup) override;

private:
    void applySearchEditorStyle(TreePopupMenu* popup) const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using TreeComboBox = animatedwidgets::TreeComboBox;
#endif

#pragma once

#include "animatedwidgets/popups/popupmenu.h"
#include <QScopedPointer>
#include <QColor>


namespace animatedwidgets {

class IconLineEdit;
class PopupMenuFilterModel;

class SearchPopupMenu : public PopupMenu {
    Q_OBJECT
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int searchSpacing READ searchSpacing WRITE setSearchSpacing)
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)
    Q_PROPERTY(QString emptyText READ emptyText WRITE setEmptyText)

public:
    explicit SearchPopupMenu(QWidget* parent = nullptr);
    ~SearchPopupMenu() override;

    IconLineEdit* searchEditor() const;
    void setIconHint(bool enabled) override;
    PopupMenuFilterModel* filterModel() const;
    QAbstractItemModel* sourceModel() const;
    void setModel(QAbstractItemModel* model) override;

    void setPopupSize(const QSize& size) override;
    void setAdaptiveHeight(int width, int maximumVisibleItems = 0) override;

    QString emptyText() const;
    void setEmptyText(const QString& text);

    QWidget* emptyWidget() const;
    // Takes ownership; replacing or clearing the empty widget deletes the previous widget.
    void setEmptyWidget(QWidget* widget);

    QString searchText() const;
    void setSearchText(const QString& text);

    int searchSpacing() const;
    void setSearchSpacing(int spacing);

    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);

    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void searchTextChanged(const QString& text);
    void sourceItemTriggered(const QModelIndex& index);

protected:
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void onThemeContextChanged(ThemeContext* context) override;
    void onThemeAnchorChanged(QWidget* anchor) override;
    void onStyleApplied() override;
    bool event(QEvent* event) override;
    bool includeListInAdaptiveHeight() const override;

private:
    void updateDefaultEmptyLabelStyle();
    void scheduleAdaptiveHeight();
    void updateEmptyState();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/comboboxes/combolistpopup.h"

#include <QColor>
#include <QScopedPointer>
#include <QString>

class QTreeView;

namespace animatedwidgets {

class IconLineEdit;

class TreePopupMenu : public ComboListPopup {
    Q_OBJECT
    Q_PROPERTY(bool leafOnly READ leafOnly WRITE setLeafOnly)
    Q_PROPERTY(bool searchable READ searchable WRITE setSearchable)
    Q_PROPERTY(QString searchPlaceholderText READ searchPlaceholderText WRITE setSearchPlaceholderText)
    Q_PROPERTY(int searchSpacing READ searchSpacing WRITE setSearchSpacing)
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)

public:
    explicit TreePopupMenu(QWidget* parent = nullptr);
    ~TreePopupMenu() override;

    QTreeView* treeView() const;
    IconLineEdit* searchEditor() const;
    void setIconHint(bool enabled) override;

    bool leafOnly() const;
    void setLeafOnly(bool enabled);
    bool searchable() const;
    void setSearchable(bool enabled);
    QString searchPlaceholderText() const;
    void setSearchPlaceholderText(const QString& text);
    int searchSpacing() const;
    void setSearchSpacing(int spacing);
    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);

    void setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) override;
    void setAdaptiveHeight(int width, int maximumVisibleItems = 0) override;
    void moveSelection(int direction) override;
    void triggerCurrentItem() override;
    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void onThemeContextChanged(ThemeContext* context) override;
    void onThemeAnchorChanged(QWidget* anchor) override;
    void onStyleApplied() override;
    void showEvent(QShowEvent* event) override;

private:
    void applyHighlight();
    void scheduleTreeLayout();
    void updateTreeLayout();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

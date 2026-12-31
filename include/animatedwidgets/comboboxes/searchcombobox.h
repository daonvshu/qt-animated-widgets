#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/comboboxes/combobox.h"

namespace animatedwidgets {

class SearchComboBox : public ComboBox {
    Q_OBJECT
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)
    Q_PROPERTY(QString emptyText READ emptyText WRITE setEmptyText)

public:
    explicit SearchComboBox(QWidget* parent = nullptr);
    ~SearchComboBox() override;

    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);

    QString emptyText() const;
    void setEmptyText(const QString& text);

    QWidget* emptyWidget() const;
    // Takes ownership; nullptr restores the default empty-state label.
    void setEmptyWidget(QWidget* widget);

    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    explicit SearchComboBox(InitMode initMode, QWidget* parent = nullptr);
    QStringList themeTypeChain() const override;
    void captureComboThemeDefaults(WidgetStyleData& defaults) const override;
    void applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                              bool& geometryChanged, bool& visualChanged) override;
    bool event(QEvent* event) override;
    void configurePopup(ComboListPopup* popup) override;
    void popupClosed() override;

private:
    void syncSearchEditor();
    void applyHighlight();
    void restoreSelectionText();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using SearchComboBox = animatedwidgets::SearchComboBox;
#endif

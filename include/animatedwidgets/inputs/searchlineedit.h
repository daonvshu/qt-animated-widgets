#pragma once

#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"

#include <QScopedPointer>
#include <QColor>
#include <QStringList>


namespace animatedwidgets {


// 带输入建议的搜索输入框：业务侧只需调用 setSuggestions 填充候选项
class SearchLineEdit : public IconLineEdit {
    Q_OBJECT
    Q_PROPERTY(int maximumVisibleItems READ maximumVisibleItems WRITE setMaximumVisibleItems)
    Q_PROPERTY(int popupWidth READ popupWidth WRITE setPopupWidth)
    Q_PROPERTY(Qt::Alignment popupAlign READ popupAlign WRITE setPopupAlign)
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)
    Q_PROPERTY(QString popupBackground READ popupBackground WRITE setPopupBackground)
    Q_PROPERTY(QColor popupBorder READ popupBorder WRITE setPopupBorder)
    Q_PROPERTY(QColor itemText READ itemText WRITE setItemText)
    Q_PROPERTY(QColor itemHoverBackground READ itemHoverBackground WRITE setItemHoverBackground)
    Q_PROPERTY(QColor itemSelectedBackground READ itemSelectedBackground WRITE setItemSelectedBackground)
    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)

public:
    explicit SearchLineEdit(QWidget* parent = nullptr);
    ~SearchLineEdit() override;

    // 用候选项填充提示层；空列表会收起提示层
    void setSuggestions(const QStringList& suggestions);
    QStringList suggestions() const;
    void clearSuggestions();
    bool suggestionsVisible() const;

    int maximumVisibleItems() const;
    void setMaximumVisibleItems(int count);
    int popupWidth() const;
    void setPopupWidth(int width);
    Qt::Alignment popupAlign() const;
    void setPopupAlign(Qt::Alignment align);

    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);
    void clearHighlightOverride();

    QString popupBackground() const;
    void setPopupBackground(const QString& css);
    void setPopupBackground(const QColor& color);
    void setPopupBackground(const SurfaceFill& fill);
    QColor popupBorder() const;
    void setPopupBorder(const QColor& color);
    QColor itemText() const;
    void setItemText(const QColor& color);
    QColor itemHoverBackground() const;
    void setItemHoverBackground(const QColor& color);
    QColor itemSelectedBackground() const;
    void setItemSelectedBackground(const QColor& color);

    DefaultPopupMenuStyle popupStyle() const;
    void setPopupStyle(const DefaultPopupMenuStyle& style);
    DefaultPopupMenuListStyle popupListStyle() const;
    void setPopupListStyle(const DefaultPopupMenuListStyle& style);

    ScrollBarAppearance popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarAppearance& style);
    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

signals:
    // 用户选中候选项后发出，文本已经写入输入框
    void suggestionActivated(const QString& suggestion);
    void popupAboutToShow(PopupMenu* popup);

protected:
    QStringList themeTypeChain() const override;
    void captureInputThemeDefaults(WidgetStyleData& defaults) const override;
    void applyInputThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                              bool& geometryChanged, bool& visualChanged) override;

    void keyPressEvent(QKeyEvent* event) override;
    void inputMethodEvent(QInputMethodEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void onThemeGlassChanged() override;

private:
    void ensurePopup();
    void rebuildSuggestionModel();
    void updateSuggestionHighlights();
    void hideSuggestions();
    void moveCurrentSuggestion(int delta);
    bool activateCurrentSuggestion();
    int resolvedPopupWidth() const;
    void applyPopupStyle();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

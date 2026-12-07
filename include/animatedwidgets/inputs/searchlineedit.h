#pragma once

#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"

#include <QScopedPointer>
#include <QColor>
#include <QStringList>

#include <optional>


namespace animatedwidgets {


// 带输入建议的搜索输入框：业务侧只需调用 setSuggestions 填充候选项
class SearchLineEdit : public IconLineEdit {
    Q_OBJECT
    Q_PROPERTY(int maximumVisibleItems READ maximumVisibleItems WRITE setMaximumVisibleItems)
    Q_PROPERTY(bool highlightEnabled READ highlightEnabled WRITE setHighlightEnabled)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor)
    Q_PROPERTY(bool highlightBold READ highlightBold WRITE setHighlightBold)
    Q_PROPERTY(QColor popupBackground READ popupBackground WRITE setPopupBackground)
    Q_PROPERTY(QColor popupBorder READ popupBorder WRITE setPopupBorder)
    Q_PROPERTY(QColor itemText READ itemText WRITE setItemText)
    Q_PROPERTY(QColor itemHoverBackground READ itemHoverBackground WRITE setItemHoverBackground)
    Q_PROPERTY(QColor itemSelectedBackground READ itemSelectedBackground WRITE setItemSelectedBackground)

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

    bool highlightEnabled() const;
    void setHighlightEnabled(bool enabled);
    QColor highlightColor() const;
    void setHighlightColor(const QColor& color);
    bool highlightBold() const;
    void setHighlightBold(bool bold);

    QColor popupBackground() const;
    void setPopupBackground(const QColor& color);
    QColor popupBorder() const;
    void setPopupBorder(const QColor& color);
    QColor itemText() const;
    void setItemText(const QColor& color);
    QColor itemHoverBackground() const;
    void setItemHoverBackground(const QColor& color);
    QColor itemSelectedBackground() const;
    void setItemSelectedBackground(const QColor& color);

    ScrollBarStyle popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarStyle& style);

signals:
    // 用户选中候选项后发出，文本已经写入输入框
    void suggestionActivated(const QString& suggestion);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void inputMethodEvent(QInputMethodEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void ensurePopup();
    void rebuildSuggestionModel();
    void hideSuggestions();
    void moveCurrentSuggestion(int delta);
    bool activateCurrentSuggestion();
    void applyPopupStyle();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

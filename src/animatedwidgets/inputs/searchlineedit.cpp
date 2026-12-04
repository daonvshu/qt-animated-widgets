#include "animatedwidgets/inputs/searchlineedit.h"

#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/utils/textsearchutils.h"

#include <QAbstractItemModel>
#include <QPointer>
#include <QAbstractItemView>
#include <QFocusEvent>
#include <QHideEvent>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QStandardItem>
#include <QStandardItemModel>

namespace animatedwidgets {

struct SearchLineEdit::Private {
    QStringList suggestionItems;
    QPointer<PopupMenu> popup;
    std::optional<ScrollBarStyle> m_popupScrollBarStyle;
    QPointer<QStandardItemModel> suggestionModel;
    int maximumVisibleItemsValue = 8;
    bool highlightEnabledValue = true;
    QColor highlightColorValue = QColor(QStringLiteral("#1778ff"));
    bool highlightBoldValue = true;
    bool m_preediting = false;
    QColor popupBackgroundColor = QColor(Qt::white);
    QColor popupBorderColor = QColor(QStringLiteral("#d5dae0"));
    QColor itemTextColor = QColor(QStringLiteral("#20242a"));
    QColor itemHoverBackgroundColor = QColor(QStringLiteral("#F2F3F5"));
    QColor itemSelectedBackgroundColor = QColor(QStringLiteral("#E3F3FF"));
};

SearchLineEdit::SearchLineEdit(QWidget* parent)
    : IconLineEdit(parent)
    , d(new Private)
{
    // 输入内容清空时不再保留旧候选项，等待业务侧重新填充
    connect(this, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (text.trimmed().isEmpty()) {
            hideSuggestions();
        }
    });
}

SearchLineEdit::~SearchLineEdit() = default;

void SearchLineEdit::setSuggestions(const QStringList& suggestions) {
    d->suggestionItems = suggestions;
    if (d->suggestionItems.isEmpty() || !hasFocus() || !isVisible()) {
        hideSuggestions();
        return;
    }

    ensurePopup();
    if (!d->popup || !d->suggestionModel) {
        return;
    }

    rebuildSuggestionModel();
    d->popup->setAdaptiveHeight(qMax(200, width()), d->maximumVisibleItemsValue);
    d->popup->moveToTargetBottom(this, Qt::AlignLeft, 2);
    d->popup->show();
    d->popup->raise();
}

QStringList SearchLineEdit::suggestions() const {
    return d->suggestionItems;
}

void SearchLineEdit::clearSuggestions() {
    d->suggestionItems.clear();
    hideSuggestions();
}

bool SearchLineEdit::suggestionsVisible() const {
    return d->popup && d->popup->isVisible();
}

int SearchLineEdit::maximumVisibleItems() const {
    return d->maximumVisibleItemsValue;
}

void SearchLineEdit::setMaximumVisibleItems(int count) {
    d->maximumVisibleItemsValue = qMax(1, count);
    if (d->popup) {
        d->popup->setAdaptiveHeight(qMax(200, width()), d->maximumVisibleItemsValue);
    }
}

bool SearchLineEdit::highlightEnabled() const {
    return d->highlightEnabledValue;
}

void SearchLineEdit::setHighlightEnabled(bool enabled) {
    d->highlightEnabledValue = enabled;
    if (d->popup && d->popup->isVisible()) {
        rebuildSuggestionModel();
    }
}

QColor SearchLineEdit::highlightColor() const {
    return d->highlightColorValue;
}

void SearchLineEdit::setHighlightColor(const QColor& color) {
    if (!color.isValid()) {
        return;
    }
    d->highlightColorValue = color;
    if (d->popup && d->popup->isVisible()) {
        rebuildSuggestionModel();
    }
}

bool SearchLineEdit::highlightBold() const {
    return d->highlightBoldValue;
}

void SearchLineEdit::setHighlightBold(bool bold) {
    d->highlightBoldValue = bold;
    if (d->popup && d->popup->isVisible()) {
        rebuildSuggestionModel();
    }
}

QColor SearchLineEdit::popupBackground() const {
    return d->popupBackgroundColor;
}

void SearchLineEdit::setPopupBackground(const QColor& color) {
    d->popupBackgroundColor = color;
    applyPopupStyle();
}

QColor SearchLineEdit::popupBorder() const {
    return d->popupBorderColor;
}

void SearchLineEdit::setPopupBorder(const QColor& color) {
    d->popupBorderColor = color;
    applyPopupStyle();
}

QColor SearchLineEdit::itemText() const {
    return d->itemTextColor;
}

void SearchLineEdit::setItemText(const QColor& color) {
    d->itemTextColor = color;
    applyPopupStyle();
}

QColor SearchLineEdit::itemHoverBackground() const {
    return d->itemHoverBackgroundColor;
}

void SearchLineEdit::setItemHoverBackground(const QColor& color) {
    d->itemHoverBackgroundColor = color;
    applyPopupStyle();
}

QColor SearchLineEdit::itemSelectedBackground() const {
    return d->itemSelectedBackgroundColor;
}

void SearchLineEdit::setItemSelectedBackground(const QColor& color) {
    d->itemSelectedBackgroundColor = color;
    applyPopupStyle();
}

ScrollBarStyle SearchLineEdit::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarStyle{});
}

void SearchLineEdit::setPopupScrollBarStyle(const ScrollBarStyle& style) {
    d->m_popupScrollBarStyle = style;
    if (d->popup)
        d->popup->setScrollBarStyle(style);
}

QColor SearchLineEdit::popupScrollBarHandleNormal() const {
    return popupScrollBarStyle().handleNormal;
}

void SearchLineEdit::setPopupScrollBarHandleNormal(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleNormal = value;
    setPopupScrollBarStyle(style);
}

QColor SearchLineEdit::popupScrollBarHandleHover() const {
    return popupScrollBarStyle().handleHover;
}

void SearchLineEdit::setPopupScrollBarHandleHover(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleHover = value;
    setPopupScrollBarStyle(style);
}

QColor SearchLineEdit::popupScrollBarHandlePressed() const {
    return popupScrollBarStyle().handlePressed;
}

void SearchLineEdit::setPopupScrollBarHandlePressed(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handlePressed = value;
    setPopupScrollBarStyle(style);
}

QColor SearchLineEdit::popupScrollBarHandleDisabled() const {
    return popupScrollBarStyle().handleDisabled;
}

void SearchLineEdit::setPopupScrollBarHandleDisabled(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleDisabled = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarExtent() const {
    return popupScrollBarStyle().extent;
}

void SearchLineEdit::setPopupScrollBarExtent(int value) {
    auto style = popupScrollBarStyle();
    style.extent = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarHandleThickness() const {
    return popupScrollBarStyle().handleThickness;
}

void SearchLineEdit::setPopupScrollBarHandleThickness(int value) {
    auto style = popupScrollBarStyle();
    style.handleThickness = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarMinimumHandleLength() const {
    return popupScrollBarStyle().minimumHandleLength;
}

void SearchLineEdit::setPopupScrollBarMinimumHandleLength(int value) {
    auto style = popupScrollBarStyle();
    style.minimumHandleLength = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarCornerRadius() const {
    return popupScrollBarStyle().cornerRadius;
}

void SearchLineEdit::setPopupScrollBarCornerRadius(int value) {
    auto style = popupScrollBarStyle();
    style.cornerRadius = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarEndInset() const {
    return popupScrollBarStyle().endInset;
}

void SearchLineEdit::setPopupScrollBarEndInset(int value) {
    auto style = popupScrollBarStyle();
    style.endInset = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarAnimationDuration() const {
    return popupScrollBarStyle().animationDuration;
}

void SearchLineEdit::setPopupScrollBarAnimationDuration(int value) {
    auto style = popupScrollBarStyle();
    style.animationDuration = qMax(0, value);
    setPopupScrollBarStyle(style);
}

bool SearchLineEdit::popupScrollBarAutoHideEnabled() const {
    return popupScrollBarStyle().autoHideEnabled;
}

void SearchLineEdit::setPopupScrollBarAutoHideEnabled(bool value) {
    auto style = popupScrollBarStyle();
    style.autoHideEnabled = value;
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarAutoHideDelay() const {
    return popupScrollBarStyle().autoHideDelay;
}

void SearchLineEdit::setPopupScrollBarAutoHideDelay(int value) {
    auto style = popupScrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setPopupScrollBarStyle(style);
}

int SearchLineEdit::popupScrollBarAutoHideAnimationDuration() const {
    return popupScrollBarStyle().autoHideAnimationDuration;
}

void SearchLineEdit::setPopupScrollBarAutoHideAnimationDuration(int value) {
    auto style = popupScrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setPopupScrollBarStyle(style);
}

double SearchLineEdit::popupScrollBarIdleOpacity() const {
    return popupScrollBarStyle().idleOpacity;
}

void SearchLineEdit::setPopupScrollBarIdleOpacity(double value) {
    auto style = popupScrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setPopupScrollBarStyle(style);
}

void SearchLineEdit::ensurePopup() {
    // 提示层关闭后会自行销毁，这里按需重建
    if (d->popup && !d->popup->isVisible()) {
        d->popup->deleteLater();
        d->popup = nullptr;
        d->suggestionModel = nullptr;
    }
    if (d->popup) {
        return;
    }

    d->popup = new PopupMenu(this);
    // 与 ComboBox 一致：去掉 Qt::Popup，改用不接受焦点的工具窗口
    d->popup->setWindowFlags((d->popup->windowFlags() & ~Qt::WindowFlags(Qt::WindowType_Mask))
                          | Qt::Tool | Qt::WindowDoesNotAcceptFocus);
    d->popup->setAttribute(Qt::WA_ShowWithoutActivating);
    applyPopupStyle();
    if (d->m_popupScrollBarStyle)
        d->popup->setScrollBarStyle(*d->m_popupScrollBarStyle);

    d->suggestionModel = new QStandardItemModel(d->popup);
    d->popup->setModel(d->suggestionModel);
    connect(d->popup, &PopupMenu::itemTriggered, this, [this](const QModelIndex& index) {
        const QString text = index.data(Qt::DisplayRole).toString();
        if (text.isEmpty()) {
            return;
        }
        setText(text);
        emit suggestionActivated(text);
        clearFocus();
    });
}

void SearchLineEdit::rebuildSuggestionModel() {
    if (!d->suggestionModel) {
        return;
    }
    d->suggestionModel->clear();
    const QString query = text().trimmed();
    for (const QString& suggestion : d->suggestionItems) {
        auto* item = new QStandardItem(suggestion);
        item->setEditable(false);
        item->setData(static_cast<int>(PopupMenuRowType::Option), PopupMenuItem::TypeRole);
        if (d->highlightEnabledValue && !query.isEmpty()) {
            bool matched = false;
            const QString html = TextSearchUtils::searchAndHighlight(
                    suggestion, query, d->highlightColorValue, d->highlightBoldValue, &matched);
            if (matched) {
                item->setData(html, PopupMenuItem::HighlightRole);
            }
        }
        d->suggestionModel->appendRow(item);
    }
}

void SearchLineEdit::applyPopupStyle() {
    if (!d->popup) {
        return;
    }
    auto* popupStyle = new DefaultPopupMenuStyle();
    popupStyle->popupBackground = d->popupBackgroundColor;
    popupStyle->popupBorder = d->popupBorderColor;
    auto* listStyle = new DefaultPopupMenuListStyle();
    listStyle->itemText = d->itemTextColor;
    listStyle->itemHoverBackground = d->itemHoverBackgroundColor;
    listStyle->itemSelectedBackground = d->itemSelectedBackgroundColor;
    d->popup->setPopupStyle(popupStyle);
    d->popup->setListStyle(listStyle);
}

void SearchLineEdit::hideSuggestions() {
    if (d->popup) {
        d->popup->hide();
    }
}

void SearchLineEdit::moveCurrentSuggestion(int delta) {
    if (!d->popup) {
        return;
    }
    QAbstractItemView* view = d->popup->view();
    if (!view || !view->model()) {
        return;
    }
    const int rows = view->model()->rowCount();
    if (rows <= 0) {
        return;
    }
    int row = view->currentIndex().isValid() ? view->currentIndex().row()
                                             : (delta > 0 ? -1 : rows);
    row = qBound(0, row + delta, rows - 1);
    const QModelIndex index = view->model()->index(row, 0);
    view->setCurrentIndex(index);
    view->scrollTo(index);
}

bool SearchLineEdit::activateCurrentSuggestion() {
    if (!d->popup) {
        return false;
    }
    QAbstractItemView* view = d->popup->view();
    if (!view || !view->model() || view->model()->rowCount() <= 0) {
        return false;
    }
    QModelIndex index = view->currentIndex();
    if (!index.isValid()) {
        index = view->model()->index(0, 0);
    }
    const QString text = index.data(Qt::DisplayRole).toString();
    if (text.isEmpty()) {
        return false;
    }
    const QPointer<SearchLineEdit> guard(this);
    hideSuggestions();
    if (!guard)
        return true;
    setText(text);
    if (!guard)
        return true;
    emit suggestionActivated(text);
    if (guard)
        clearFocus();
    return true;
}

void SearchLineEdit::keyPressEvent(QKeyEvent* event) {
    if (!d->m_preediting && d->popup && d->popup->isVisible()) {
        switch (event->key()) {
        case Qt::Key_Down:
            moveCurrentSuggestion(1);
            event->accept();
            return;
        case Qt::Key_Up:
            moveCurrentSuggestion(-1);
            event->accept();
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (activateCurrentSuggestion()) {
                event->accept();
                return;
            }
            break;
        case Qt::Key_Escape:
            hideSuggestions();
            event->accept();
            return;
        default:
            break;
        }
    }
    IconLineEdit::keyPressEvent(event);
}

void SearchLineEdit::inputMethodEvent(QInputMethodEvent* event) {
    d->m_preediting = !event->preeditString().isEmpty();
    IconLineEdit::inputMethodEvent(event);
}

void SearchLineEdit::focusOutEvent(QFocusEvent* event) {
    d->m_preediting = false;
    hideSuggestions();
    IconLineEdit::focusOutEvent(event);
}

void SearchLineEdit::hideEvent(QHideEvent* event) {
    hideSuggestions();
    IconLineEdit::hideEvent(event);
}

} // namespace animatedwidgets

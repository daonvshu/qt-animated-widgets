#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/effects/surfaceeffects.h"

#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenuitem.h"
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/theme/themebinding.h"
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

#include <optional>

namespace animatedwidgets {

struct SearchLineEdit::Private {
    static DefaultPopupMenuStyle mergePopupStyle(const DefaultPopupMenuStyle& target, const IPopupMenuStyle* existing) {
        DefaultPopupMenuStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        if (!merged.hasPopupBackgroundFill && merged.popupBackground == defaults.popupBackground
            && (current->hasPopupBackgroundFill || current->popupBackground != defaults.popupBackground)) {
            merged.popupBackground = current->popupBackground;
            merged.popupBackgroundFill = current->popupBackgroundFill;
            merged.hasPopupBackgroundFill = current->hasPopupBackgroundFill;
        }
        keepQss(&DefaultPopupMenuStyle::popupBorder);
        keepQss(&DefaultPopupMenuStyle::shadowColor);
        keepQss(&DefaultPopupMenuStyle::popupBorderWidth);
        keepQss(&DefaultPopupMenuStyle::popupCornerRadius);
        keepQss(&DefaultPopupMenuStyle::shadowRadius);
        keepQss(&DefaultPopupMenuStyle::shadowVisible);
        keepQss(&DefaultPopupMenuStyle::borderVisible);
        return merged;
    }

    static DefaultPopupMenuListStyle mergePopupListStyle(const DefaultPopupMenuListStyle& target, const PopupMenuListStyle* existing) {
        DefaultPopupMenuListStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuListStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuListStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        keepQss(&DefaultPopupMenuListStyle::background);
        keepQss(&DefaultPopupMenuListStyle::itemBackground);
        keepQss(&DefaultPopupMenuListStyle::itemHoverBackground);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBackground);
        keepQss(&DefaultPopupMenuListStyle::itemText);
        keepQss(&DefaultPopupMenuListStyle::itemHoverText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedText);
        keepQss(&DefaultPopupMenuListStyle::itemDisabledText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBold);
        keepQss(&DefaultPopupMenuListStyle::separator);
        keepQss(&DefaultPopupMenuListStyle::groupTitleText);
        return merged;
    }

    QStringList suggestionItems;
    QPointer<PopupMenu> popup;
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarAppearance> m_popupScrollBarStyle;
    QString m_popupScrollBarStyleSheet;
    QPointer<QStandardItemModel> suggestionModel;
    int maximumVisibleItemsValue = 8;
    int m_popupWidth = 0;
    Qt::Alignment m_popupAlign = Qt::AlignLeft;
    bool highlightEnabledValue = true;
    QColor highlightColorValue = QColor(QStringLiteral("#1778ff"));
    bool highlightBoldValue = true;
    bool m_preediting = false;
};

SearchLineEdit::SearchLineEdit(QWidget* parent)
    : IconLineEdit(InitMode::Subclassed, parent)
    , d(new Private)
{
    // 输入内容清空时不再保留旧候选项，等待业务侧重新填充
    connect(this, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (text.trimmed().isEmpty()) {
            hideSuggestions();
        }
    });
    initThemeBinding();
}

SearchLineEdit::~SearchLineEdit() = default;

QStringList SearchLineEdit::themeTypeChain() const {
    return {
        QStringLiteral("SearchLineEdit"),
        QStringLiteral("IconLineEdit"),
        QStringLiteral("LineEdit"),
        QStringLiteral("Input")
    };
}

void SearchLineEdit::captureInputThemeDefaults(WidgetStyleData& defaults) const {
    IconLineEdit::captureInputThemeDefaults(defaults);
    defaults.setProperty(StylePropertyNames::highlightEnabled(), true);
    defaults.setProperty(StylePropertyNames::highlightColor(), QColor(QStringLiteral("#1778ff")));
    defaults.setProperty(StylePropertyNames::highlightBold(), true);
}

void SearchLineEdit::applyInputThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          bool& geometryChanged, bool& visualChanged) {
    IconLineEdit::applyInputThemeStyle(target, diff, geometryChanged, visualChanged);

    if (diff.categories.testFlag(StyleChangeCategory::Color)
        || diff.categories.testFlag(StyleChangeCategory::Extras)) {
        bool highlightChanged = false;
        const bool nextEnabled = target.hasProperty(StylePropertyNames::highlightEnabled())
            ? target.property(StylePropertyNames::highlightEnabled()).toBool()
            : true;
        if (d->highlightEnabledValue != nextEnabled) {
            d->highlightEnabledValue = nextEnabled;
            highlightChanged = true;
        }

        const QColor nextColor = target.hasProperty(StylePropertyNames::highlightColor())
            ? target.property(StylePropertyNames::highlightColor()).value<QColor>()
            : QColor(QStringLiteral("#1778ff"));
        if (nextColor.isValid() && d->highlightColorValue != nextColor) {
            d->highlightColorValue = nextColor;
            highlightChanged = true;
        }

        const bool nextBold = target.hasProperty(StylePropertyNames::highlightBold())
            ? target.property(StylePropertyNames::highlightBold()).toBool()
            : true;
        if (d->highlightBoldValue != nextBold) {
            d->highlightBoldValue = nextBold;
            highlightChanged = true;
        }

        if (highlightChanged) {
            visualChanged = true;
            if (d->popup && d->popup->isVisible())
                updateSuggestionHighlights();
        }
    }
}

void SearchLineEdit::setSuggestions(const QStringList& suggestions) {
    d->suggestionItems = suggestions;
    if (d->suggestionItems.isEmpty() || !hasFocus() || !isVisible()) {
        hideSuggestions();
        return;
    }

    const bool wasVisible = d->popup && d->popup->isVisible();
    const QPointer<SearchLineEdit> selfGuard(this);
    ensurePopup();
    if (!selfGuard || !d->popup || !d->suggestionModel) {
        return;
    }

    rebuildSuggestionModel();
    const QPointer<PopupMenu> popup = d->popup;
    if (!wasVisible) {
        emit popupAboutToShow(popup);
        if (!selfGuard || !popup || d->popup != popup)
            return;
    }
    popup->setAdaptiveHeight(resolvedPopupWidth(), d->maximumVisibleItemsValue);
    if (!selfGuard || !popup || d->popup != popup)
        return;
    popup->moveToTargetBottom(this, d->m_popupAlign, 2);
    popup->show();
    if (popup)
        popup->raise();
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
        const QPointer<SearchLineEdit> selfGuard(this);
        const QPointer<PopupMenu> popup(d->popup);
        popup->setAdaptiveHeight(resolvedPopupWidth(), d->maximumVisibleItemsValue);
        if (!selfGuard || !popup || d->popup != popup)
            return;
        if (popup->isVisible())
            popup->moveToTargetBottom(this, d->m_popupAlign, 2);
    }
}

int SearchLineEdit::popupWidth() const {
    return d->m_popupWidth;
}

void SearchLineEdit::setPopupWidth(int width) {
    d->m_popupWidth = qMax(0, width);
    if (d->popup) {
        const QPointer<SearchLineEdit> selfGuard(this);
        const QPointer<PopupMenu> popup(d->popup);
        popup->setAdaptiveHeight(resolvedPopupWidth(), d->maximumVisibleItemsValue);
        if (!selfGuard || !popup || d->popup != popup)
            return;
        if (popup->isVisible())
            popup->moveToTargetBottom(this, d->m_popupAlign, 2);
    }
}

Qt::Alignment SearchLineEdit::popupAlign() const {
    return d->m_popupAlign;
}

void SearchLineEdit::setPopupAlign(Qt::Alignment align) {
    d->m_popupAlign = align;
    if (d->popup && d->popup->isVisible())
        d->popup->moveToTargetBottom(this, d->m_popupAlign, 2);
}

bool SearchLineEdit::highlightEnabled() const {
    return d->highlightEnabledValue;
}

void SearchLineEdit::setHighlightEnabled(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightEnabled(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle(true);
}

QColor SearchLineEdit::highlightColor() const {
    return d->highlightColorValue;
}

void SearchLineEdit::setHighlightColor(const QColor& color) {
    if (!color.isValid()) {
        return;
    }
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightColor(), color);
            },
            false);
    }
    recomputeLocalResolvedStyle(true);
}

bool SearchLineEdit::highlightBold() const {
    return d->highlightBoldValue;
}

void SearchLineEdit::setHighlightBold(bool bold) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [bold](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightBold(), bold);
            },
            false);
    }
    recomputeLocalResolvedStyle(true);
}

void SearchLineEdit::clearHighlightOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) {
                overrides.clearProperty(StylePropertyNames::highlightEnabled());
                overrides.clearProperty(StylePropertyNames::highlightColor());
                overrides.clearProperty(StylePropertyNames::highlightBold());
            },
            true);
    }
}

QString SearchLineEdit::popupBackground() const {
    return popupStyle().popupBackgroundCss();
}

void SearchLineEdit::setPopupBackground(const QString& css) {
    auto style = popupStyle();
    if (!style.setPopupBackgroundCss(css))
        return;
    setPopupStyle(style);
}

void SearchLineEdit::setPopupBackground(const QColor& color) {
    setPopupBackground(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SearchLineEdit::setPopupBackground(const SurfaceFill& fill) {
    auto style = popupStyle();
    style.setPopupBackgroundFillValue(fill);
    setPopupStyle(style);
}

QColor SearchLineEdit::popupBorder() const {
    return popupStyle().popupBorder;
}

void SearchLineEdit::setPopupBorder(const QColor& color) {
    auto style = popupStyle();
    style.popupBorder = color;
    setPopupStyle(style);
}

QColor SearchLineEdit::itemText() const {
    return popupListStyle().itemText;
}

void SearchLineEdit::setItemText(const QColor& color) {
    auto style = popupListStyle();
    style.itemText = color;
    setPopupListStyle(style);
}

QColor SearchLineEdit::itemHoverBackground() const {
    return popupListStyle().itemHoverBackground;
}

void SearchLineEdit::setItemHoverBackground(const QColor& color) {
    auto style = popupListStyle();
    style.itemHoverBackground = color;
    setPopupListStyle(style);
}

QColor SearchLineEdit::itemSelectedBackground() const {
    return popupListStyle().itemSelectedBackground;
}

void SearchLineEdit::setItemSelectedBackground(const QColor& color) {
    auto style = popupListStyle();
    style.itemSelectedBackground = color;
    setPopupListStyle(style);
}

DefaultPopupMenuStyle SearchLineEdit::popupStyle() const {
    return d->m_popupStyle.value_or(DefaultPopupMenuStyle{});
}

void SearchLineEdit::setPopupStyle(const DefaultPopupMenuStyle& style) {
    d->m_popupStyle = style;
    if (d->popup) {
        const QPointer<SearchLineEdit> selfGuard(this);
        const QPointer<PopupMenu> popup(d->popup);
        popup->setPopupStyle(new DefaultPopupMenuStyle(style));
        if (!selfGuard || !popup || d->popup != popup)
            return;
        if (popup->isVisible()) {
            popup->setAdaptiveHeight(resolvedPopupWidth(), d->maximumVisibleItemsValue);
            if (!selfGuard || !popup || d->popup != popup)
                return;
            popup->moveToTargetBottom(this, d->m_popupAlign, 2);
        }
    }
}

DefaultPopupMenuListStyle SearchLineEdit::popupListStyle() const {
    return d->m_popupListStyle.value_or(DefaultPopupMenuListStyle{});
}

void SearchLineEdit::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    d->m_popupListStyle = style;
    if (d->popup) {
        const QPointer<SearchLineEdit> selfGuard(this);
        const QPointer<PopupMenu> popup(d->popup);
        popup->setListStyle(new DefaultPopupMenuListStyle(style));
        if (!selfGuard || !popup || d->popup != popup)
            return;
        if (popup->isVisible()) {
            popup->setAdaptiveHeight(resolvedPopupWidth(), d->maximumVisibleItemsValue);
            if (!selfGuard || !popup || d->popup != popup)
                return;
            popup->moveToTargetBottom(this, d->m_popupAlign, 2);
        }
    }
}

ScrollBarAppearance SearchLineEdit::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarAppearance{});
}

void SearchLineEdit::setPopupScrollBarStyle(const ScrollBarAppearance& style) {
    d->m_popupScrollBarStyle = style;
    if (d->popup)
        d->popup->setScrollBarStyle(style);
}

QString SearchLineEdit::popupScrollBarStyleSheet() const {
    return d->m_popupScrollBarStyleSheet;
}

void SearchLineEdit::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    d->m_popupScrollBarStyleSheet = styleSheet;
    if (d->popup)
        d->popup->setScrollBarStyleSheet(styleSheet);
}

void SearchLineEdit::onThemeGlassChanged() {
    if (d->popup)
        d->popup->setInheritedGlassBase(effects()->glassStyle());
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
    const QPointer<SearchLineEdit> selfGuard(this);
    const QPointer<PopupMenu> popupGuard(d->popup);
    if (ThemeBinding::ensureCurrentOutcome(this, nullptr, true) == ThemeBinding::SyncOutcome::Destroyed
        || !selfGuard || !popupGuard || d->popup != popupGuard) {
        return;
    }
    d->popup->effects()->setGlassBackdropOwner(this);
    if (const ThemeBinding* binding = themeBinding(); binding && binding->explicitContext())
        d->popup->setThemeContext(binding->explicitContext());
    if (effects()->isGlassEnabled())
        d->popup->setInheritedGlassBase(effects()->glassStyle());
    applyPopupStyle();
    if (d->m_popupScrollBarStyle)
        d->popup->setScrollBarStyle(*d->m_popupScrollBarStyle);
    if (!d->m_popupScrollBarStyleSheet.isNull())
        d->popup->setScrollBarStyleSheet(d->m_popupScrollBarStyleSheet);
    if (ThemeBinding::ensureCurrentOutcome(d->popup, this, true) == ThemeBinding::SyncOutcome::Destroyed
        || !selfGuard || !popupGuard || d->popup != popupGuard) {
        return;
    }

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

void SearchLineEdit::updateSuggestionHighlights() {
    if (!d->suggestionModel) {
        return;
    }

    const QPointer<SearchLineEdit> selfGuard(this);
    const QPointer<PopupMenu> popupGuard(d->popup);
    const QPointer<QStandardItemModel> modelGuard(d->suggestionModel);

    const QString query = text().trimmed();
    const int rows = modelGuard->rowCount();
    for (int row = 0; row < rows; ++row) {
        if (!selfGuard || !modelGuard || d->suggestionModel != modelGuard)
            return;
        QStandardItem* item = modelGuard->item(row, 0);
        if (!item)
            continue;

        QVariant nextHighlight;
        if (d->highlightEnabledValue && !query.isEmpty()) {
            bool matched = false;
            const QString html = TextSearchUtils::searchAndHighlight(
                item->text(), query, d->highlightColorValue, d->highlightBoldValue, &matched);
            if (matched)
                nextHighlight = html;
        }

        if (item->data(PopupMenuItem::HighlightRole) != nextHighlight) {
            item->setData(nextHighlight, PopupMenuItem::HighlightRole);
            if (!selfGuard || !modelGuard || d->suggestionModel != modelGuard
                || (popupGuard && d->popup != popupGuard)) {
                return;
            }
        }
    }
}

int SearchLineEdit::resolvedPopupWidth() const {
    return d->m_popupWidth > 0 ? d->m_popupWidth : qMax(200, width());
}

void SearchLineEdit::applyPopupStyle() {
    if (!d->popup)
        return;

    if (d->m_popupStyle)
        d->popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, d->popup->popupStyle())));
    if (d->m_popupListStyle)
        d->popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, d->popup->listStyle())));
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

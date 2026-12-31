#include "animatedwidgets/comboboxes/searchcombobox.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QAbstractItemView>
#include <QLineEdit>
#include <QPointer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>

namespace animatedwidgets {

struct SearchComboBox::Private {
    QPointer<QLineEdit> m_searchEditor;
    QPointer<ComboListPopup> m_searchPopup;
    QPointer<QWidget> m_emptyWidget;
    QString m_emptyText = SearchComboBox::tr("No results");
    QString m_query;
    QColor m_highlightColor = QColor(QStringLiteral("#1778ff"));
    bool m_highlightEnabled = true;
    bool m_highlightBold = true;
    bool m_editing = false;
};

SearchComboBox::SearchComboBox(QWidget* parent)
    : SearchComboBox(InitMode::Standalone, parent)
{
}

SearchComboBox::SearchComboBox(InitMode initMode, QWidget* parent)
    : ComboBox(InitMode::Subclassed, parent)
    , d(new Private)
{
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    setCompleter(nullptr);
    syncSearchEditor();

    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        d->m_editing = false;
        d->m_query.clear();
        restoreSelectionText();
        if (d->m_searchPopup)
            d->m_searchPopup->setSearchText(QString());
    });

    if (initMode == InitMode::Standalone)
        initThemeBinding();
}

SearchComboBox::~SearchComboBox() {
    disconnect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, nullptr);
    if (d->m_searchEditor) {
        d->m_searchEditor->removeEventFilter(this);
        disconnect(d->m_searchEditor, &QLineEdit::textEdited, this, nullptr);
    }
}

bool SearchComboBox::highlightEnabled() const {
    return d->m_highlightEnabled;
}

void SearchComboBox::setHighlightEnabled(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightEnabled(), enabled);
            },
            false);
    }
    d->m_highlightEnabled = enabled;
    applyHighlight();
}

QColor SearchComboBox::highlightColor() const {
    return d->m_highlightColor;
}

void SearchComboBox::setHighlightColor(const QColor& color) {
    if (!color.isValid())
        return;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightColor(), color);
            },
            false);
    }
    d->m_highlightColor = color;
    applyHighlight();
}

bool SearchComboBox::highlightBold() const {
    return d->m_highlightBold;
}

void SearchComboBox::setHighlightBold(bool bold) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bold](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightBold(), bold);
            },
            false);
    }
    d->m_highlightBold = bold;
    applyHighlight();
}

QStringList SearchComboBox::themeTypeChain() const {
    return QStringList{QStringLiteral("SearchComboBox"), QStringLiteral("ComboBox"), QStringLiteral("Input")};
}

void SearchComboBox::captureComboThemeDefaults(WidgetStyleData& defaults) const {
    ComboBox::captureComboThemeDefaults(defaults);
    defaults.setProperty(StylePropertyNames::highlightEnabled(), d->m_highlightEnabled);
    defaults.setProperty(StylePropertyNames::highlightColor(), d->m_highlightColor);
    defaults.setProperty(StylePropertyNames::highlightBold(), d->m_highlightBold);
}

void SearchComboBox::applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          bool& geometryChanged, bool& visualChanged) {
    ComboBox::applyComboThemeStyle(target, diff, geometryChanged, visualChanged);
    bool changed = false;
    if (target.hasProperty(StylePropertyNames::highlightEnabled())) {
        const bool nextEnabled = target.property(StylePropertyNames::highlightEnabled()).toBool();
        if (d->m_highlightEnabled != nextEnabled) {
            d->m_highlightEnabled = nextEnabled;
            changed = true;
        }
    }
    const QColor nextColor = target.property(StylePropertyNames::highlightColor()).value<QColor>();
    if (nextColor.isValid() && d->m_highlightColor != nextColor) {
        d->m_highlightColor = nextColor;
        changed = true;
    }
    if (target.hasProperty(StylePropertyNames::highlightBold())) {
        const bool nextBold = target.property(StylePropertyNames::highlightBold()).toBool();
        if (d->m_highlightBold != nextBold) {
            d->m_highlightBold = nextBold;
            changed = true;
        }
    }
    if (changed) {
        applyHighlight();
        visualChanged = true;
    }
}

QString SearchComboBox::emptyText() const {
    return d->m_emptyText;
}

void SearchComboBox::setEmptyText(const QString& text) {
    d->m_emptyText = text;
    if (d->m_searchPopup)
        d->m_searchPopup->setEmptyText(text);
}

QWidget* SearchComboBox::emptyWidget() const {
    return d->m_emptyWidget;
}

void SearchComboBox::setEmptyWidget(QWidget* widget) {
    if (widget == d->m_emptyWidget || widget == this || widget == lineEdit()
        || (widget && (widget->isAncestorOf(this) || (d->m_searchPopup
            && (widget == d->m_searchPopup || widget->isAncestorOf(d->m_searchPopup) || d->m_searchPopup->isAncestorOf(widget))))))
        return;
    hidePopup();
    if (d->m_emptyWidget)
        d->m_emptyWidget->deleteLater();
    d->m_emptyWidget = widget;
    if (widget) {
        widget->setParent(this);
        widget->hide();
    }
}

bool SearchComboBox::eventFilter(QObject* watched, QEvent* event) {
    const bool editorEvent = isEditable() && (watched == d->m_searchEditor || watched == this);
    if (!editorEvent)
        return ComboBox::eventFilter(watched, event);

    if (watched == d->m_searchEditor && event->type() == QEvent::MouseButtonRelease
        && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
        // Finish the editor's mouse handling before showing the result window.
        QTimer::singleShot(0, this, [this] {
            if (isEnabled() && d->m_searchEditor && d->m_searchEditor->hasFocus()
                && !d->m_searchEditor->isReadOnly() && !currentPopup())
                showPopup();
        });
    }

    if (editorEvent && event->type() == QEvent::FocusOut) {
        QTimer::singleShot(0, this, [this] {
            if (d->m_searchEditor && !d->m_searchEditor->hasFocus() && currentPopup()) {
                hidePopup();
                return;
            }
            if (!currentPopup() && d->m_editing) {
                d->m_editing = false;
                d->m_query.clear();
                restoreSelectionText();
            }
        });
    }

    if (event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (editorIsComposing())
            return false;
        if (key->key() == Qt::Key_Escape && currentPopup()) {
            hidePopup();
            return true;
        }
        if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up) {
            QPointer<SearchComboBox> guard(this);
            if (!currentPopup())
                showPopup();
            if (guard && d->m_searchPopup)
                d->m_searchPopup->moveSelection(key->key() == Qt::Key_Down ? 1 : -1);
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
            if (d->m_searchPopup) {
                if (!d->m_searchPopup->view()->currentIndex().isValid())
                    d->m_searchPopup->moveSelection(1);
                commitCurrentPopupItem();
            } else {
                d->m_editing = false;
                d->m_query.clear();
                const QPointer<SearchComboBox> guard(this);
                restoreSelectionText();
                if (guard)
                    clearFocus();
            }
            return true;
        }
        if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
            hidePopup();
            focusNextPrevChild(key->key() == Qt::Key_Tab);
            return true;
        }
    }

    return ComboBox::eventFilter(watched, event);
}

void SearchComboBox::applyHighlight() {
    if (!d->m_searchPopup)
        return;
    auto* filter = d->m_searchPopup->enableFiltering();
    filter->setHighlightEnabled(d->m_highlightEnabled);
    filter->setHighlightColor(d->m_highlightColor);
    filter->setHighlightBold(d->m_highlightBold);
}

void SearchComboBox::syncSearchEditor() {
    if (lineEdit() == d->m_searchEditor)
        return;
    if (d->m_searchEditor) {
        d->m_searchEditor->removeEventFilter(this);
        disconnect(d->m_searchEditor, nullptr, this, nullptr);
    }
    d->m_searchEditor = lineEdit();
    if (!d->m_searchEditor)
        return;

    setCompleter(nullptr);
    d->m_searchEditor->installEventFilter(this);
    connect(d->m_searchEditor.data(), &QLineEdit::textEdited, this, [this](const QString& text) {
        d->m_editing = true;
        d->m_query = text;
        QPointer<SearchComboBox> guard(this);
        if (popupOnEdit() && !currentPopup())
            showPopup();
        if (guard && d->m_searchPopup) {
            d->m_searchPopup->setSearchText(d->m_query);
            d->m_searchPopup->view()->setCurrentIndex(QModelIndex());
        }
    });
}

void SearchComboBox::configurePopup(ComboListPopup* popup) {
    ComboBox::configurePopup(popup);
    d->m_searchPopup = popup;
    popup->setEmptyText(d->m_emptyText);
    popup->enableFiltering();
    if (d->m_emptyWidget)
        popup->setEmptyWidget(d->m_emptyWidget);
    applyHighlight();
    popup->setSearchText(d->m_editing ? d->m_query : QString());
    popup->setCurrentRow(currentIndex());
}

void SearchComboBox::restoreSelectionText() {
    if (lineEdit())
        lineEdit()->setText(currentIndex() >= 0 ? itemText(currentIndex()) : QString());
}

void SearchComboBox::popupClosed() {
    if (d->m_searchPopup && d->m_emptyWidget && d->m_searchPopup->emptyWidget() == d->m_emptyWidget) {
        d->m_searchPopup->releaseEmptyWidget();
        d->m_emptyWidget->setParent(this);
        d->m_emptyWidget->hide();
    }
    d->m_searchPopup = nullptr;
    d->m_editing = false;
    d->m_query.clear();
    restoreSelectionText();
}

bool SearchComboBox::event(QEvent* event) {
    const bool handled = ComboBox::event(event);
    if (event->type() == QEvent::ChildAdded || event->type() == QEvent::Show
        || event->type() == QEvent::LayoutRequest)
        syncSearchEditor();
    return handled;
}

} // namespace animatedwidgets

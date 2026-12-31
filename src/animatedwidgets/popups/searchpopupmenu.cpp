#include "animatedwidgets/popups/searchpopupmenu.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/popups/defaultpopupmenumodel.h"
#include "animatedwidgets/popups/groupedpopupmenumodel.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"
#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QAbstractItemView>
#include <QEvent>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <QTimer>
#include <QLabel>
#include <QListView>

namespace animatedwidgets {

struct SearchPopupMenu::Private {
    QPointer<IconLineEdit> m_searchEditor;
    QPointer<QVBoxLayout> m_searchHeaderLayout;
    PopupMenuFilterModel* m_filterModel = nullptr;
    QPointer<QWidget> m_emptyWidget;
    QPointer<QLabel> m_defaultEmptyLabel;
    QString m_emptyText = SearchPopupMenu::tr("No results");
    int m_searchSpacing = 8;
    int m_adaptiveWidth = 0;
    int m_maximumVisibleItems = 0;
    bool m_heightUpdatePending = false;
};

SearchPopupMenu::SearchPopupMenu(QWidget* parent)
    : PopupMenu(parent, true)
    , d(new Private)
{
    d->m_filterModel = new PopupMenuFilterModel(this);
    SearchPopupMenu::setModel(defaultModel());

    d->m_searchEditor = new IconLineEdit(this);
    d->m_searchEditor->setObjectName(QStringLiteral("searchEditor"));
    // Keep the native text layer transparent so it cannot cover LineEdit's animated frame.
    d->m_searchEditor->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; }"));
    d->m_searchEditor->setLeadingIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/search.svg")));
    d->m_searchEditor->setPlaceholderText(tr("Search"));
    d->m_searchEditor->installEventFilter(this);
    auto* header = new QWidget(this);
    auto* headerLayout = new QVBoxLayout(header);
    d->m_searchHeaderLayout = headerLayout;
    headerLayout->setContentsMargins(0, 0, 0, d->m_searchSpacing);
    headerLayout->addWidget(d->m_searchEditor);
    setTopWidget(header);
    setFocusProxy(d->m_searchEditor);

    auto* emptyLabel = new QLabel(d->m_emptyText, this);
    emptyLabel->setObjectName(QStringLiteral("emptyLabel"));
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setMinimumHeight(64);
    d->m_defaultEmptyLabel = emptyLabel;
    setEmptyWidget(emptyLabel);
    updateDefaultEmptyLabelStyle();

    connect(d->m_filterModel, &QAbstractItemModel::rowsInserted, this, &SearchPopupMenu::scheduleAdaptiveHeight);
    connect(d->m_filterModel, &QAbstractItemModel::rowsRemoved, this, &SearchPopupMenu::scheduleAdaptiveHeight);
    connect(d->m_filterModel, &QAbstractItemModel::modelReset, this, &SearchPopupMenu::scheduleAdaptiveHeight);
    connect(d->m_filterModel, &QAbstractItemModel::layoutChanged, this, &SearchPopupMenu::scheduleAdaptiveHeight);
    connect(d->m_filterModel, &QAbstractItemModel::dataChanged, this, &SearchPopupMenu::scheduleAdaptiveHeight);

    connect(d->m_searchEditor.data(), &QLineEdit::textChanged, this, [this](const QString& text) {
        d->m_filterModel->setSearchText(text);
        emit searchTextChanged(text);
    });
    connect(this, &PopupMenu::itemTriggered, this, [this](const QModelIndex& index) {
        const QPersistentModelIndex source = d->m_filterModel->mapToSource(index);
        QPointer<SearchPopupMenu> guard(this);
        if (auto* model = qobject_cast<DefaultPopupMenuModel*>(sourceModel()))
            model->triggerItem(source);
        else if (auto* model = qobject_cast<GroupedPopupMenuModel*>(sourceModel()))
            model->triggerItem(source);
        if (guard && source.isValid())
            emit sourceItemTriggered(source);
    });

    initThemeBinding();
}

SearchPopupMenu::~SearchPopupMenu() {
    if (d->m_searchEditor) {
        d->m_searchEditor->removeEventFilter(this);
        disconnect(d->m_searchEditor, &QLineEdit::textChanged, this, nullptr);
    }
    if (auto* filter = findChild<PopupMenuFilterModel*>(QString(), Qt::FindDirectChildrenOnly))
        disconnect(filter, nullptr, this, nullptr);
    disconnect(this, &PopupMenu::itemTriggered, this, nullptr);
}

IconLineEdit* SearchPopupMenu::searchEditor() const {
    return d->m_searchEditor;
}

void SearchPopupMenu::setIconHint(bool enabled) {
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor)) {
            editorBinding->editHostManagedProperties(
                [enabled](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::leadingIconHint(), enabled);
                },
                true);
        } else {
            d->m_searchEditor->setLeadingIconHint(enabled);
        }
    }
    PopupMenu::setIconHint(enabled);
}

PopupMenuFilterModel* SearchPopupMenu::filterModel() const {
    return d->m_filterModel;
}

QAbstractItemModel* SearchPopupMenu::sourceModel() const {
    return d->m_filterModel->sourceModel();
}

void SearchPopupMenu::setModel(QAbstractItemModel* model) {
    if (model == d->m_filterModel || (model == sourceModel() && this->model() == d->m_filterModel))
        return;
    d->m_filterModel->setSourceModel(model);
    PopupMenu::setModel(d->m_filterModel);
}

QString SearchPopupMenu::searchText() const {
    return d->m_searchEditor ? d->m_searchEditor->text() : QString();
}

void SearchPopupMenu::setPopupSize(const QSize& size) {
    d->m_adaptiveWidth = 0;
    updateEmptyState();
    PopupMenu::setPopupSize(size);
}

void SearchPopupMenu::setAdaptiveHeight(int width, int maximumVisibleItems) {
    d->m_adaptiveWidth = qMax(1, width);
    d->m_maximumVisibleItems = qMax(0, maximumVisibleItems);
    updateEmptyState();
    PopupMenu::setAdaptiveHeight(d->m_adaptiveWidth, d->m_maximumVisibleItems);
}

void SearchPopupMenu::scheduleAdaptiveHeight() {
    if (d->m_heightUpdatePending)
        return;

    // Coalesce proxy updates and measure only after the filtering operation has finished.
    d->m_heightUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_heightUpdatePending = false;
        updateEmptyState();
        if (d->m_adaptiveWidth > 0)
            setAdaptiveHeight(d->m_adaptiveWidth, d->m_maximumVisibleItems);
    });
}

QString SearchPopupMenu::emptyText() const {
    return d->m_emptyText;
}

void SearchPopupMenu::setEmptyText(const QString& text) {
    d->m_emptyText = text;
    if (d->m_defaultEmptyLabel) {
        d->m_defaultEmptyLabel->setText(text);
        scheduleAdaptiveHeight();
    }
}

QWidget* SearchPopupMenu::emptyWidget() const {
    return d->m_emptyWidget;
}

void SearchPopupMenu::setEmptyWidget(QWidget* widget) {
    if (widget == d->m_emptyWidget || widget == this || widget == view() || widget == topWidget()
        || widget == bottomWidget() || widget == d->m_searchEditor || (widget && widget->isAncestorOf(this)))
        return;

    if (d->m_emptyWidget) {
        if (d->m_emptyWidget == d->m_defaultEmptyLabel)
            d->m_defaultEmptyLabel = nullptr;
        layout()->removeWidget(d->m_emptyWidget);
        d->m_emptyWidget->hide();
        d->m_emptyWidget->deleteLater();
    }
    d->m_emptyWidget = widget;
    if (widget) {
        widget->setParent(this);
        widget->ensurePolished();
        auto* boxLayout = qobject_cast<QVBoxLayout*>(layout());
        boxLayout->insertWidget(boxLayout->indexOf(view()), widget, 1);
    }
    updateEmptyState();
    scheduleAdaptiveHeight();
}

void SearchPopupMenu::updateDefaultEmptyLabelStyle() {
    if (!d->m_defaultEmptyLabel)
        return;
    const auto* style = dynamic_cast<const DefaultPopupMenuListStyle*>(listStyle());
    if (!style)
        return;
    QPalette pal = d->m_defaultEmptyLabel->palette();
    pal.setColor(QPalette::WindowText, style->itemDisabledText);
    d->m_defaultEmptyLabel->setPalette(pal);
}

void SearchPopupMenu::updateEmptyState() {
    bool hasItems = false;
    if (view() && model()) {
        const QModelIndex root = view()->rootIndex();
        const auto* list = qobject_cast<QListView*>(view());
        for (int row = 0; row < model()->rowCount(root); ++row) {
            if (list && list->isRowHidden(row))
                continue;
            const QModelIndex index = model()->index(row, list ? list->modelColumn() : 0, root);
            if (index.data(PopupMenuItem::TypeRole).toInt() == static_cast<int>(PopupMenuRowType::Option)
                && !index.data(PopupMenuItem::SeparatorRole).toBool()) {
                hasItems = true;
                break;
            }
        }
    }

    if (view())
        view()->setVisible(hasItems);
    if (d->m_emptyWidget) {
        if (!hasItems)
            updateDefaultEmptyLabelStyle();
        d->m_emptyWidget->setVisible(!hasItems);
    }
}

void SearchPopupMenu::setSearchText(const QString& text) {
    if (d->m_searchEditor)
        d->m_searchEditor->setText(text);
}

int SearchPopupMenu::searchSpacing() const {
    return d->m_searchSpacing;
}

void SearchPopupMenu::setSearchSpacing(int spacing) {
    spacing = qMax(0, spacing);
    if (d->m_searchSpacing == spacing)
        return;

    d->m_searchSpacing = spacing;
    if (d->m_searchHeaderLayout) {
        QMargins margins = d->m_searchHeaderLayout->contentsMargins();
        margins.setBottom(spacing);
        d->m_searchHeaderLayout->setContentsMargins(margins);
    }
    scheduleAdaptiveHeight();
}

bool SearchPopupMenu::highlightEnabled() const {
    return d->m_filterModel->highlightEnabled();
}

void SearchPopupMenu::setHighlightEnabled(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightEnabled(), enabled);
            },
            false);
    }
    d->m_filterModel->setHighlightEnabled(enabled);
}

QColor SearchPopupMenu::highlightColor() const {
    return d->m_filterModel->highlightColor();
}

void SearchPopupMenu::setHighlightColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightColor(), color);
            },
            false);
    }
    d->m_filterModel->setHighlightColor(color);
}

bool SearchPopupMenu::highlightBold() const {
    return d->m_filterModel->highlightBold();
}

void SearchPopupMenu::setHighlightBold(bool bold) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bold](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::highlightBold(), bold);
            },
            false);
    }
    d->m_filterModel->setHighlightBold(bold);
}

WidgetThemeSpec SearchPopupMenu::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec = PopupMenu::buildSurfaceWidgetSpec();
    spec.typeChain = QStringList{
        QStringLiteral("SearchPopupMenu"),
        QStringLiteral("PopupMenu"),
        QStringLiteral("Popup"),
        QStringLiteral("ShadowWidget")
    };
    spec.semanticBindings = StyleResolverV2::standardPopupBindings(QStringLiteral("SearchPopupMenu"));
    return spec;
}

void SearchPopupMenu::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    PopupMenu::captureSurfaceThemeDefaults(defaults);
    if (d->m_filterModel) {
        defaults.style.setProperty(StylePropertyNames::highlightEnabled(), d->m_filterModel->highlightEnabled());
        defaults.style.setProperty(StylePropertyNames::highlightColor(), d->m_filterModel->highlightColor());
        defaults.style.setProperty(StylePropertyNames::highlightBold(), d->m_filterModel->highlightBold());
    }
}

void SearchPopupMenu::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                        bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    PopupMenu::applySurfaceTheme(target, diff, forceFullSync, geometryChanged, visualChanged);
    if (!d->m_filterModel)
        return;

    const bool nextEnabled = target.hasProperty(StylePropertyNames::highlightEnabled())
        ? target.property(StylePropertyNames::highlightEnabled()).toBool()
        : d->m_filterModel->highlightEnabled();
    const QColor nextColor = target.property(StylePropertyNames::highlightColor()).value<QColor>();
    const bool nextBold = target.hasProperty(StylePropertyNames::highlightBold())
        ? target.property(StylePropertyNames::highlightBold()).toBool()
        : d->m_filterModel->highlightBold();

    if (d->m_filterModel->highlightEnabled() != nextEnabled) {
        d->m_filterModel->setHighlightEnabled(nextEnabled);
        visualChanged = true;
    }
    if (nextColor.isValid() && d->m_filterModel->highlightColor() != nextColor) {
        d->m_filterModel->setHighlightColor(nextColor);
        visualChanged = true;
    }
    if (d->m_filterModel->highlightBold() != nextBold) {
        d->m_filterModel->setHighlightBold(nextBold);
        visualChanged = true;
    }
}

void SearchPopupMenu::onThemeContextChanged(ThemeContext* context) {
    PopupMenu::onThemeContextChanged(context);
    if (d->m_searchEditor)
        d->m_searchEditor->setThemeContext(context);
}

void SearchPopupMenu::onThemeAnchorChanged(QWidget* anchor) {
    PopupMenu::onThemeAnchorChanged(anchor);
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor))
            editorBinding->setAnchorWidget(anchor);
    }
}

void SearchPopupMenu::onStyleApplied() {
    PopupMenu::onStyleApplied();
    updateDefaultEmptyLabelStyle();
    if (d->m_searchEditor) {
        if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_searchEditor)) {
            const bool hint = iconHint();
            editorBinding->editHostManagedProperties(
                [hint](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::leadingIconHint(), hint);
                },
                true);
        }
    }
}

bool SearchPopupMenu::eventFilter(QObject* watched, QEvent* event) {
    if (watched == d->m_searchEditor && event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Escape) {
            close();
            return true;
        }
        if (key->key() == Qt::Key_Down) {
            for (int row = 0; row < model()->rowCount(); ++row) {
                const QModelIndex index = model()->index(row, 0);
                if (index.flags().testFlag(Qt::ItemIsEnabled) && index.flags().testFlag(Qt::ItemIsSelectable)) {
                    view()->setCurrentIndex(index);
                    view()->setFocus();
                    break;
                }
            }
            return true;
        }
    }
    return PopupMenu::eventFilter(watched, event);
}

bool SearchPopupMenu::event(QEvent* event) {
    const bool handled = PopupMenu::event(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::Polish)
        updateDefaultEmptyLabelStyle();
    return handled;
}

bool SearchPopupMenu::includeListInAdaptiveHeight() const {
    return view() && !view()->isHidden();
}

} // namespace animatedwidgets

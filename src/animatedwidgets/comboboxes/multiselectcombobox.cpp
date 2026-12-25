#include "animatedwidgets/comboboxes/multiselectcombobox.h"

#include "animatedwidgets/effects/surfaceeffects.h"
#include <optional>

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenumodel.h"
#include "animatedwidgets/popups/internal/popupdismissfilter.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/utils/widgetresources.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QWheelEvent>
#include <QtMath>
#include <utility>

namespace animatedwidgets {

namespace {

class CompactScrollArea final : public QScrollArea {
public:
    explicit CompactScrollArea(QWidget* parent = nullptr)
        : QScrollArea(parent)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }

    QSize sizeHint() const override {
        const int contentWidth = m_fitContent && widget() ? widget()->sizeHint().width() : 0;
        return QSize(contentWidth, QScrollArea::sizeHint().height());
    }

    QSize minimumSizeHint() const override {
        return QSize(0, QScrollArea::minimumSizeHint().height());
    }

    void setFitContent(bool enabled) {
        if (m_fitContent == enabled)
            return;
        m_fitContent = enabled;
        updateGeometry();
    }

private:
    bool m_fitContent = true;
};

} // namespace

struct MultiSelectComboBox::Private {
    static DefaultPopupMenuStyle mergePopupStyle(const DefaultPopupMenuStyle& target, const PopupMenuStyle* existing) {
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

    DefaultPopupMenuModel* m_model = nullptr;
    PopupMenuFilterModel* m_filterModel = nullptr;
    CompactScrollArea* m_scrollArea = nullptr;
    QWidget* m_content = nullptr;
    QWidget* m_body = nullptr;
    QHBoxLayout* m_contentLayout = nullptr;
    QHBoxLayout* m_bodyLayout = nullptr;
    LineEdit* m_editor = nullptr;
    QLabel* m_placeholder = nullptr;
    HoverIconButton* m_clearButton = nullptr;
    HoverIconButton* m_arrowButton = nullptr;
    QList<TagWidget*> m_tags;
    QPointer<PopupMenu> m_popup;
    QPointer<QLabel> m_emptyLabel;
    QString m_emptyText = MultiSelectComboBox::tr("No results");
    TagStyle m_tagStyle;
    TagStyleFactory m_tagStyleFactory;
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarStyle> m_popupScrollBarStyle;
    QString m_scrollBarStyleSheet;
    int m_contentPadding = 6;
    int m_tagSpacing = 4;
    int m_clearButtonSize = 24;
    int m_popupWidth = 0;
    int m_maxVisibleItems = 8;
    bool m_searchable = true;
    bool m_clearButtonVisible = true;
    bool m_arrowVisible = true;
    bool m_popupIconHint = false;
    bool m_fitPopupItems = true;
    bool m_popupLayoutPending = false;
    bool m_preediting = false;
};

MultiSelectComboBox::MultiSelectComboBox(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    WidgetResources::initializeComboBoxes();
    WidgetResources::initializeInputs();
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    d->m_model = new DefaultPopupMenuModel(this);
    d->m_model->setSelectionMode(DefaultPopupMenuModel::MultiSelection);
    d->m_filterModel = new PopupMenuFilterModel(this);
    d->m_filterModel->setSourceModel(d->m_model);

    d->m_body = new QWidget(this);
    d->m_bodyLayout = new QHBoxLayout(d->m_body);
    d->m_bodyLayout->setSpacing(4);
    d->m_scrollArea = new CompactScrollArea(d->m_body);
    d->m_scrollArea->setFrameShape(QFrame::NoFrame);
    d->m_scrollArea->setFocusPolicy(Qt::NoFocus);
    d->m_scrollArea->setWidgetResizable(true);
    d->m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    d->m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    d->m_scrollArea->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    d->m_scrollArea->viewport()->setAutoFillBackground(false);
    d->m_content = new QWidget;
    d->m_content->setFocusPolicy(Qt::ClickFocus);
    d->m_contentLayout = new QHBoxLayout(d->m_content);
    d->m_contentLayout->setContentsMargins(0, 0, 0, 0);
    d->m_contentLayout->setSpacing(d->m_tagSpacing);
    d->m_contentLayout->setSizeConstraint(QLayout::SetMinimumSize);
    d->m_scrollArea->setWidget(d->m_content);
    d->m_content->setAutoFillBackground(false);

    d->m_editor = new LineEdit(d->m_content);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setContentPadding(0);
    d->m_editor->setAnimationDuration(0);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; }"));
    d->m_placeholder = new QLabel(d->m_content);
    d->m_placeholder->setAttribute(Qt::WA_TransparentForMouseEvents);
    d->m_placeholder->setForegroundRole(QPalette::PlaceholderText);
    d->m_contentLayout->addWidget(d->m_editor);
    d->m_contentLayout->addWidget(d->m_placeholder);
    d->m_contentLayout->addStretch();

    d->m_clearButton = new HoverIconButton(d->m_body);
    d->m_clearButton->setObjectName(QStringLiteral("clearButton"));
    d->m_arrowButton = new HoverIconButton(d->m_body);
    d->m_arrowButton->setObjectName(QStringLiteral("arrowButton"));
    for (auto* button : {d->m_clearButton, d->m_arrowButton}) {
        button->setFocusPolicy(Qt::NoFocus);
        button->setFixedSize(d->m_clearButtonSize, d->m_clearButtonSize);
        button->setIconSize(QSize(14, 14));
        button->setContentNormal(QColor(QStringLiteral("#64748b")));
        button->setContentHover(QColor(QStringLiteral("#3478f6")));
        button->setBackgroundHover(QColor(QStringLiteral("#e9effb")));
        button->setAnimateContentColor(true);
        button->setCursor(Qt::PointingHandCursor);
    }
    d->m_clearButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/clear.svg")));
    d->m_clearButton->setAccessibleName(tr("Clear selection"));
    d->m_arrowButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/comboboxes/dropdown.svg")));
    d->m_arrowButton->setAccessibleName(tr("Show options"));
    d->m_bodyLayout->addWidget(d->m_scrollArea);
    d->m_bodyLayout->addWidget(d->m_clearButton);
    d->m_bodyLayout->addWidget(d->m_arrowButton);
    setEditorWidget(d->m_body);
    setFocusProxy(d->m_editor);
    setFocusPolicy(Qt::ClickFocus);

    for (auto* widget : {static_cast<QWidget*>(d->m_editor), d->m_content, d->m_scrollArea->viewport()})
        widget->installEventFilter(this);
    SmoothScrolling::install(d->m_scrollArea);
    connect(d->m_clearButton, &QPushButton::clicked, this, &MultiSelectComboBox::clearSelection);
    connect(d->m_arrowButton, &QPushButton::clicked, this, [this] {
        if (d->m_popup)
            hidePopup();
        else
            showPopup();
    });
    connect(d->m_model, &DefaultPopupMenuModel::selectedIndexesChanged, this, [this](const QList<int>& indexes) {
        refreshTags();
        emit selectedIndexesChanged(indexes);
    });
    connect(d->m_model, &QAbstractItemModel::modelReset, this, &MultiSelectComboBox::refreshTags);
    connect(d->m_model, &QAbstractItemModel::dataChanged, this, [this](const QModelIndex&, const QModelIndex&, const QVector<int>& roles) {
        if (roles.size() != 1 || roles.first() != Qt::CheckStateRole)
            refreshTags();
    });
    connect(d->m_editor, &QLineEdit::textChanged, this, [this](const QString& text) {
        d->m_filterModel->setSearchText(d->m_searchable ? text : QString());
        if (d->m_popup)
            d->m_popup->view()->setCurrentIndex(QModelIndex());
        updateContentLayout();
        emit searchTextChanged(text);
    });
    connect(d->m_editor, &QLineEdit::textEdited, this, [this] { showPopup(); });
    connect(d->m_filterModel, &QAbstractItemModel::modelReset, this, &MultiSelectComboBox::schedulePopupLayout);
    connect(d->m_filterModel, &QAbstractItemModel::layoutChanged, this, &MultiSelectComboBox::schedulePopupLayout);
    connect(d->m_filterModel, &QAbstractItemModel::rowsInserted, this, &MultiSelectComboBox::schedulePopupLayout);
    connect(d->m_filterModel, &QAbstractItemModel::rowsRemoved, this, &MultiSelectComboBox::schedulePopupLayout);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* current) {
        if (!current || !isAncestorOf(current))
            hidePopup();
    });
    setPlaceholderText(tr("Select options"));
    updateContentLayout();
}

MultiSelectComboBox::~MultiSelectComboBox() {
    disconnect(qApp, nullptr, this, nullptr);

    // QWidget destroys children after derived members, so detach their callbacks first.
    const auto descendants = findChildren<QObject*>();
    for (auto* child : descendants) {
        child->removeEventFilter(this);
        disconnect(child, nullptr, this, nullptr);
    }

    // Closing popups may still be alive after m_popup was cleared for their hide animation.
    const auto popups = findChildren<PopupMenu*>(QString(), Qt::FindDirectChildrenOnly);
    for (auto* popup : popups)
        delete popup;
}

void MultiSelectComboBox::setStrings(const QStringList& strings) {
    d->m_model->setStrings(strings);
}

void MultiSelectComboBox::setItems(const QList<PopupMenuItem>& items) {
    d->m_model->setItems(items);
}

DefaultPopupMenuModel* MultiSelectComboBox::model() const {
    return d->m_model;
}

PopupMenuFilterModel* MultiSelectComboBox::filterModel() const {
    return d->m_filterModel;
}

LineEdit* MultiSelectComboBox::editor() const {
    return d->m_editor;
}

HoverIconButton* MultiSelectComboBox::clearButton() const {
    return d->m_clearButton;
}

HoverIconButton* MultiSelectComboBox::arrowButton() const {
    return d->m_arrowButton;
}

PopupMenu* MultiSelectComboBox::currentPopup() const {
    return d->m_popup;
}

QList<int> MultiSelectComboBox::selectedIndexes() const {
    return d->m_model->selectedIndexes();
}

void MultiSelectComboBox::setSelectedIndexes(const QList<int>& indexes) {
    d->m_model->setSelectedIndexes(indexes);
}

bool MultiSelectComboBox::isSearchable() const {
    return d->m_searchable;
}

void MultiSelectComboBox::setSearchable(bool searchable) {
    if (d->m_searchable == searchable)
        return;
    QPointer<MultiSelectComboBox> guard(this);
    hidePopup();
    if (!guard)
        return;
    d->m_searchable = searchable;
    setFocusProxy(searchable ? static_cast<QWidget*>(d->m_editor) : d->m_content);
    updateContentLayout();
}

QString MultiSelectComboBox::placeholderText() const {
    return d->m_editor->placeholderText();
}

void MultiSelectComboBox::setPlaceholderText(const QString& text) {
    d->m_editor->setPlaceholderText(text);
    d->m_placeholder->setText(text);
    updateContentLayout();
}

QString MultiSelectComboBox::searchText() const {
    return d->m_editor->text();
}

void MultiSelectComboBox::setSearchText(const QString& text) {
    d->m_editor->setText(d->m_searchable ? text : QString());
}

bool MultiSelectComboBox::iconHint() const {
    return tagIconHint() && clearIconHint() && arrowIconHint() && popupIconHint();
}

void MultiSelectComboBox::setIconHint(bool enabled) {
    setClearIconHint(enabled);
    setArrowIconHint(enabled);
    setPopupIconHint(enabled);
    setTagIconHint(enabled);
}

bool MultiSelectComboBox::tagIconHint() const {
    return d->m_tagStyle.iconHint;
}

void MultiSelectComboBox::setTagIconHint(bool enabled) {
    if (d->m_tagStyle.iconHint == enabled)
        return;
    d->m_tagStyle.iconHint = enabled;
    refreshTags();
}

bool MultiSelectComboBox::clearIconHint() const {
    return d->m_clearButton->iconHint();
}

void MultiSelectComboBox::setClearIconHint(bool enabled) {
    d->m_clearButton->setIconHint(enabled);
}

bool MultiSelectComboBox::arrowIconHint() const {
    return d->m_arrowButton->iconHint();
}

void MultiSelectComboBox::setArrowIconHint(bool enabled) {
    d->m_arrowButton->setIconHint(enabled);
}

bool MultiSelectComboBox::popupIconHint() const {
    return d->m_popupIconHint;
}

void MultiSelectComboBox::setPopupIconHint(bool enabled) {
    if (d->m_popupIconHint == enabled)
        return;
    d->m_popupIconHint = enabled;
    if (d->m_popup)
        d->m_popup->setIconHint(enabled);
}

int MultiSelectComboBox::contentPadding() const {
    return d->m_contentPadding;
}

void MultiSelectComboBox::setContentPadding(int padding) {
    d->m_contentPadding = qMax(0, padding);
    updateContentLayout();
}

int MultiSelectComboBox::tagSpacing() const {
    return d->m_tagSpacing;
}

void MultiSelectComboBox::setTagSpacing(int spacing) {
    d->m_tagSpacing = qMax(0, spacing);
    d->m_contentLayout->setSpacing(d->m_tagSpacing);
    ensureEditorVisible();
}

TagStyle MultiSelectComboBox::tagStyle() const {
    return d->m_tagStyle;
}

void MultiSelectComboBox::setTagStyle(const TagStyle& style) {
    d->m_tagStyle = style;
    refreshTags();
}

void MultiSelectComboBox::setTagStyleFactory(TagStyleFactory factory) {
    d->m_tagStyleFactory = std::move(factory);
    refreshTags();
}

void MultiSelectComboBox::refreshTags() {
    for (auto* tag : d->m_tags) {
        d->m_contentLayout->removeWidget(tag);
        tag->hide();
        tag->deleteLater();
    }
    d->m_tags.clear();

    for (int itemIndex : selectedIndexes()) {
        const QModelIndex index = d->m_model->indexForItem(itemIndex);
        auto* tag = new TagWidget(d->m_content);
        tag->setText(index.data(Qt::DisplayRole).toString());
        tag->setIcon(qvariant_cast<QIcon>(index.data(Qt::DecorationRole)));
        tag->setTagStyle(d->m_tagStyleFactory ? d->m_tagStyleFactory(index) : d->m_tagStyle);
        tag->setEnabled(isEnabled() && index.flags().testFlag(Qt::ItemIsEnabled));
        tag->installEventFilter(this);
        connect(tag, &TagWidget::closeRequested, this, [this, itemIndex] { removeTag(itemIndex); });
        d->m_contentLayout->insertWidget(static_cast<int>(d->m_tags.size()), tag, 0, Qt::AlignVCenter);
        d->m_tags.append(tag);
        tag->show();
    }
    updateContentLayout();
}

QString MultiSelectComboBox::tagBackground() const {
    return d->m_tagStyle.resolvedBackgroundFill().toCssString();
}

void MultiSelectComboBox::setTagBackground(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setTagBackground(fill);
}

void MultiSelectComboBox::setTagBackground(const QColor& color) {
    setTagBackground(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultiSelectComboBox::setTagBackground(const SurfaceFill& fill) {
    d->m_tagStyle.setBackgroundFillValue(fill);
    refreshTags();
}

QColor MultiSelectComboBox::tagBorder() const {
    return d->m_tagStyle.border;
}

void MultiSelectComboBox::setTagBorder(const QColor& color) {
    d->m_tagStyle.border = color;
    refreshTags();
}

QColor MultiSelectComboBox::tagContent() const {
    return d->m_tagStyle.content;
}

void MultiSelectComboBox::setTagContent(const QColor& color) {
    d->m_tagStyle.content = color;
    refreshTags();
}

int MultiSelectComboBox::tagCornerRadius() const {
    return d->m_tagStyle.cornerRadius;
}

void MultiSelectComboBox::setTagCornerRadius(int radius) {
    d->m_tagStyle.cornerRadius = qMax(0, radius);
    refreshTags();
}

int MultiSelectComboBox::tagBorderWidth() const {
    return d->m_tagStyle.borderWidth;
}

void MultiSelectComboBox::setTagBorderWidth(int width) {
    d->m_tagStyle.borderWidth = qMax(0, width);
    refreshTags();
}

int MultiSelectComboBox::tagContentPadding() const {
    return d->m_tagStyle.contentPadding;
}

void MultiSelectComboBox::setTagContentPadding(int padding) {
    d->m_tagStyle.contentPadding = qMax(0, padding);
    refreshTags();
}

QSize MultiSelectComboBox::tagIconSize() const {
    return d->m_tagStyle.iconSize;
}

void MultiSelectComboBox::setTagIconSize(const QSize& size) {
    d->m_tagStyle.iconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    refreshTags();
}

int MultiSelectComboBox::tagIconSpacing() const {
    return d->m_tagStyle.iconSpacing;
}

void MultiSelectComboBox::setTagIconSpacing(int spacing) {
    d->m_tagStyle.iconSpacing = qMax(0, spacing);
    refreshTags();
}

bool MultiSelectComboBox::tagCloseButtonVisible() const {
    return d->m_tagStyle.closeButtonVisible;
}

void MultiSelectComboBox::setTagCloseButtonVisible(bool visible) {
    d->m_tagStyle.closeButtonVisible = visible;
    refreshTags();
}

QIcon MultiSelectComboBox::tagCloseIcon() const {
    return d->m_tagStyle.closeIcon;
}

void MultiSelectComboBox::setTagCloseIcon(const QIcon& icon) {
    d->m_tagStyle.closeIcon = icon;
    refreshTags();
}

QSize MultiSelectComboBox::tagCloseIconSize() const {
    return d->m_tagStyle.closeIconSize;
}

void MultiSelectComboBox::setTagCloseIconSize(const QSize& size) {
    d->m_tagStyle.closeIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    refreshTags();
}

int MultiSelectComboBox::tagCloseButtonSize() const {
    return d->m_tagStyle.closeButtonSize;
}

void MultiSelectComboBox::setTagCloseButtonSize(int size) {
    d->m_tagStyle.closeButtonSize = qMax(1, size);
    refreshTags();
}

bool MultiSelectComboBox::clearButtonVisible() const {
    return d->m_clearButtonVisible;
}

void MultiSelectComboBox::setClearButtonVisible(bool visible) {
    d->m_clearButtonVisible = visible;
    updateContentLayout();
}

QIcon MultiSelectComboBox::clearIcon() const {
    return d->m_clearButton->icon();
}

void MultiSelectComboBox::setClearIcon(const QIcon& icon) {
    d->m_clearButton->setIcon(icon);
}

QSize MultiSelectComboBox::clearIconSize() const {
    return d->m_clearButton->iconSize();
}

void MultiSelectComboBox::setClearIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    d->m_clearButton->setIconSize(bounded);
}

int MultiSelectComboBox::clearButtonSize() const {
    return d->m_clearButtonSize;
}

void MultiSelectComboBox::setClearButtonSize(int size) {
    const int bounded = qMax(1, size);
    if (d->m_clearButtonSize == bounded)
        return;
    d->m_clearButtonSize = bounded;
    d->m_clearButton->setFixedSize(bounded, bounded);
    updateContentLayout();
}

QColor MultiSelectComboBox::clearButtonNormalColor() const {
    return d->m_clearButton->contentNormal();
}

void MultiSelectComboBox::setClearButtonNormalColor(const QColor& color) {
    d->m_clearButton->setContentNormal(color);
}

QColor MultiSelectComboBox::clearButtonHoverColor() const {
    return d->m_clearButton->contentHover();
}

void MultiSelectComboBox::setClearButtonHoverColor(const QColor& color) {
    d->m_clearButton->setContentHover(color);
}

QColor MultiSelectComboBox::clearButtonPressedColor() const {
    return d->m_clearButton->contentPressed();
}

void MultiSelectComboBox::setClearButtonPressedColor(const QColor& color) {
    d->m_clearButton->setContentPressed(color);
}

QColor MultiSelectComboBox::clearButtonBackgroundHover() const {
    return d->m_clearButton->backgroundColor(ButtonState::Hover);
}

void MultiSelectComboBox::setClearButtonBackgroundHover(const QColor& color) {
    d->m_clearButton->setBackgroundHover(color);
}

QColor MultiSelectComboBox::clearButtonBackgroundPressed() const {
    return d->m_clearButton->backgroundColor(ButtonState::Pressed);
}

void MultiSelectComboBox::setClearButtonBackgroundPressed(const QColor& color) {
    d->m_clearButton->setBackgroundPressed(color);
}

bool MultiSelectComboBox::arrowVisible() const {
    return d->m_arrowVisible;
}

void MultiSelectComboBox::setArrowVisible(bool visible) {
    d->m_arrowVisible = visible;
    updateContentLayout();
}

QIcon MultiSelectComboBox::arrowIcon() const {
    return d->m_arrowButton->icon();
}

void MultiSelectComboBox::setArrowIcon(const QIcon& icon) {
    d->m_arrowButton->setIcon(icon);
}

QSize MultiSelectComboBox::arrowIconSize() const {
    return d->m_arrowButton->iconSize();
}

void MultiSelectComboBox::setArrowIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    d->m_arrowButton->setIconSize(bounded);
    d->m_arrowButton->setFixedSize(bounded + QSize(10, 10));
    updateContentLayout();
}

int MultiSelectComboBox::popupWidth() const {
    return d->m_popupWidth;
}

void MultiSelectComboBox::setPopupWidth(int width) {
    d->m_popupWidth = qMax(0, width);
    schedulePopupLayout();
}

bool MultiSelectComboBox::fitPopupItems() const {
    return d->m_fitPopupItems;
}

void MultiSelectComboBox::setFitPopupItems(bool enabled) {
    if (d->m_fitPopupItems == enabled)
        return;
    d->m_fitPopupItems = enabled;
    d->m_scrollArea->setFitContent(enabled);
    updateGeometry();
    schedulePopupLayout();
}

int MultiSelectComboBox::maxVisibleItems() const {
    return d->m_maxVisibleItems;
}

void MultiSelectComboBox::setMaxVisibleItems(int count) {
    d->m_maxVisibleItems = qMax(0, count);
    schedulePopupLayout();
}

QString MultiSelectComboBox::emptyText() const {
    return d->m_emptyText;
}

void MultiSelectComboBox::setEmptyText(const QString& text) {
    d->m_emptyText = text;
    if (d->m_emptyLabel) {
        d->m_emptyLabel->setText(text);
        schedulePopupLayout();
    }
}

DefaultPopupMenuStyle MultiSelectComboBox::popupStyle() const {
    return d->m_popupStyle.value_or(DefaultPopupMenuStyle{});
}

void MultiSelectComboBox::setPopupStyle(const DefaultPopupMenuStyle& style) {
    d->m_popupStyle = style;
    if (d->m_popup)
        d->m_popup->setPopupStyle(new DefaultPopupMenuStyle(style));
}

DefaultPopupMenuListStyle MultiSelectComboBox::popupListStyle() const {
    if (d->m_popupListStyle)
        return *d->m_popupListStyle;

    DefaultPopupMenuListStyle style;
    style.checkedIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/checked.svg"));
    style.checkedIconAlignment = Qt::AlignRight;
    return style;
}

void MultiSelectComboBox::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    d->m_popupListStyle = style;
    if (d->m_popup) {
        const QPointer<MultiSelectComboBox> selfGuard(this);
        const QPointer<PopupMenu> popup(d->m_popup);
        popup->setListStyle(new DefaultPopupMenuListStyle(style));
        if (!selfGuard || !popup || d->m_popup != popup)
            return;
        popup->setIconHint(d->m_popupIconHint);
    }
    if (d->m_emptyLabel) {
        QPalette pal = d->m_emptyLabel->palette();
        pal.setColor(QPalette::WindowText, style.itemDisabledText);
        d->m_emptyLabel->setPalette(pal);
    }
}

ScrollBarStyle MultiSelectComboBox::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarStyle{});
}

void MultiSelectComboBox::setPopupScrollBarStyle(const ScrollBarStyle& style) {
    d->m_popupScrollBarStyle = style;
    if (d->m_popup)
        d->m_popup->setScrollBarStyle(style);
}

QString MultiSelectComboBox::popupScrollBarStyleSheet() const {
    return d->m_scrollBarStyleSheet;
}

void MultiSelectComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    d->m_scrollBarStyleSheet = styleSheet;
    if (d->m_popup)
        d->m_popup->setScrollBarStyleSheet(styleSheet);
}

void MultiSelectComboBox::onGlassChanged() {
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(effects()->glassStyle());
}

bool MultiSelectComboBox::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::InputMethod && watched == d->m_editor)
        d->m_preediting = !static_cast<QInputMethodEvent*>(event)->preeditString().isEmpty();
    if (event->type() == QEvent::Wheel && watched == d->m_scrollArea->viewport()) {
        const auto* wheel = static_cast<QWheelEvent*>(event);
        if (wheel->modifiers().testFlag(Qt::ControlModifier))
            return false;
        const QPoint delta = wheel->pixelDelta().isNull() ? wheel->angleDelta() / 3 : wheel->pixelDelta();
        auto* bar = d->m_scrollArea->horizontalScrollBar();
        if (bar->maximum() == 0)
            return false;
        const int target = qBound(bar->minimum(), bar->value() - (delta.x() ? delta.x() : delta.y()), bar->maximum());
        if (target == bar->value())
            return false;
        bar->setValue(target);
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
        QTimer::singleShot(0, this, [this] { showPopup(); });
    }
    if (event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (d->m_preediting)
            return CompositeInputBase::eventFilter(watched, event);
        if (key->key() == Qt::Key_Escape && d->m_popup) {
            hidePopup();
            return true;
        }
        if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up) {
            QPointer<MultiSelectComboBox> guard(this);
            showPopup();
            if (guard)
                movePopupSelection(key->key() == Qt::Key_Down ? 1 : -1);
            return true;
        }
        const bool isReturn = key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter;
        if (isReturn || (!d->m_searchable && key->key() == Qt::Key_Space)) {
            if (!d->m_popup) {
                showPopup();
            } else {
                const QModelIndex index = d->m_popup->view()->currentIndex();
                if (!index.isValid())
                    movePopupSelection(1);
                const QModelIndex source = d->m_filterModel->mapToSource(d->m_popup->view()->currentIndex());
                if (source.isValid() && source.flags().testFlag(Qt::ItemIsEnabled) && source.flags().testFlag(Qt::ItemIsSelectable)) {
                    const QPointer<MultiSelectComboBox> guard(this);
                    d->m_model->triggerItem(source);
                    if (guard && d->m_searchable && isReturn)
                        clearFocus();
                }
            }
            return true;
        }
        if (key->key() == Qt::Key_Backspace && d->m_editor->text().isEmpty() && !d->m_preediting && key->modifiers() == Qt::NoModifier) {
            const QList<int> selected = selectedIndexes();
            if (!selected.isEmpty())
                removeTag(selected.last());
            return true;
        }
    }
    if (event->type() == QEvent::Resize && watched == d->m_scrollArea->viewport())
        ensureEditorVisible();
    if (event->type() == QEvent::FocusOut && watched == d->m_editor)
        d->m_preediting = false;
    return CompositeInputBase::eventFilter(watched, event);
}

void MultiSelectComboBox::clearSelection() {
    d->m_model->setSelectedIndexes({});
}

void MultiSelectComboBox::removeTag(int itemIndex) {
    QList<int> selected = selectedIndexes();
    selected.removeAll(itemIndex);
    setSelectedIndexes(selected);
}

void MultiSelectComboBox::updateContentLayout() {
    d->m_bodyLayout->setContentsMargins(d->m_contentPadding, 3, d->m_contentPadding, 3);
    d->m_editor->setVisible(d->m_searchable);
    d->m_placeholder->setVisible(!d->m_searchable && d->m_tags.isEmpty());
    d->m_clearButton->setVisible(d->m_clearButtonVisible && !d->m_tags.isEmpty());
    d->m_arrowButton->setVisible(d->m_arrowVisible);

    const QString text = d->m_editor->text().isEmpty() && d->m_tags.isEmpty() ? placeholderText() : d->m_editor->text();
    const QFontMetricsF metrics(d->m_editor->font());
    d->m_editor->setFixedWidth(qMax(64, qCeil(metrics.horizontalAdvance(text)) + 16));
    d->m_editor->setFixedHeight(d->m_editor->sizeHint().height());
    int height = d->m_searchable ? d->m_editor->height() : 0;
    if (!d->m_searchable && d->m_tags.isEmpty())
        height = d->m_placeholder->sizeHint().height();
    for (const auto* tag : d->m_tags)
        height = qMax(height, tag->sizeHint().height());
    d->m_scrollArea->setFixedHeight(height);
    d->m_scrollArea->updateGeometry();
    updateGeometry();
    ensureEditorVisible();
}

void MultiSelectComboBox::ensureEditorVisible() {
    QTimer::singleShot(0, this, [this] {
        d->m_contentLayout->activate();
        if (d->m_searchable)
            d->m_scrollArea->ensureWidgetVisible(d->m_editor, 4, 0);
        else if (!d->m_tags.isEmpty())
            d->m_scrollArea->ensureWidgetVisible(d->m_tags.last(), 4, 0);
    });
}

void MultiSelectComboBox::showPopup() {
    if (!isEnabled() || d->m_popup || d->m_model->rowCount() == 0)
        return;
    (d->m_searchable ? static_cast<QWidget*>(d->m_editor) : d->m_content)->setFocus(Qt::MouseFocusReason);

    auto* popup = new PopupMenu(this);
    d->m_popup = popup;
    popup->setWindowFlags((popup->windowFlags() & ~Qt::WindowFlags(Qt::WindowType_Mask)) | Qt::Tool | Qt::WindowDoesNotAcceptFocus);
    popup->setAttribute(Qt::WA_ShowWithoutActivating);
    popup->setFocusProxy(nullptr);
    popup->setFocusPolicy(Qt::NoFocus);
    popup->view()->setFocusPolicy(Qt::NoFocus);
    popup->setAutoClose(false);
    popup->setModel(d->m_filterModel);
    if (auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(popup->listStyle())) {
        style->checkedIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/checked.svg"));
        style->checkedIconAlignment = Qt::AlignRight;
        popup->refreshStyle();
    }
    popup->effects()->setGlassBackdropOwner(this);
    if (effects()->isGlassEnabled())
        popup->setInheritedGlassBase(effects()->glassStyle());
    if (d->m_popupStyle)
        popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, popup->popupStyle())));
    if (d->m_popupListStyle)
        popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, popup->listStyle())));
    popup->setIconHint(d->m_popupIconHint);
    if (d->m_popupScrollBarStyle)
        popup->setScrollBarStyle(*d->m_popupScrollBarStyle);
    if (!d->m_scrollBarStyleSheet.isNull())
        popup->setScrollBarStyleSheet(d->m_scrollBarStyleSheet);
    const QPointer<MultiSelectComboBox> selfGuard(this);
    const QPointer<PopupMenu> popupGuard(popup);
    if (ThemeBinding::ensureCurrentOutcome(popup, this, true) == ThemeBinding::SyncOutcome::Destroyed
        || !selfGuard || !popupGuard || d->m_popup != popupGuard) {
        return;
    }

    d->m_emptyLabel = new QLabel(d->m_emptyText, popup);
    d->m_emptyLabel->setObjectName(QStringLiteral("emptyLabel"));
    d->m_emptyLabel->setAlignment(Qt::AlignCenter);
    d->m_emptyLabel->setMinimumHeight(64);
    if (const auto* listStyle = dynamic_cast<const DefaultPopupMenuListStyle*>(popup->listStyle())) {
        QPalette pal = d->m_emptyLabel->palette();
        pal.setColor(QPalette::WindowText, listStyle->itemDisabledText);
        d->m_emptyLabel->setPalette(pal);
    }
    popup->setBottomWidget(d->m_emptyLabel);
    auto* dismiss = new PopupDismissFilter(popup, this);
    connect(dismiss, &PopupDismissFilter::dismissRequested, this, &MultiSelectComboBox::hidePopup);
    connect(popup, &BasePopupDlg::closeRequested, dismiss, &PopupDismissFilter::stop);
    connect(popup, &BasePopupDlg::closeRequested, this, [this, popup] {
        if (d->m_popup == popup) {
            d->m_popup = nullptr;
            d->m_emptyLabel = nullptr;
            d->m_editor->clear();
        }
    });
    connect(popup, &PopupMenu::itemTriggered, this, [this](const QModelIndex& index) { d->m_model->triggerItem(d->m_filterModel->mapToSource(index)); });

    QPointer<MultiSelectComboBox> guard(this);
    emit popupAboutToShow(popup);
    if (!guard || d->m_popup != popup)
        return;
    updatePopupLayout();
    popup->moveToTargetBottom(this);
    popup->show();
    popup->view()->setCurrentIndex(QModelIndex());
}

void MultiSelectComboBox::hidePopup() {
    if (!d->m_popup)
        return;
    PopupMenu* popup = d->m_popup;
    d->m_popup = nullptr;
    d->m_emptyLabel = nullptr;
    popup->close();
    d->m_editor->clear();
}

void MultiSelectComboBox::schedulePopupLayout() {
    if (!d->m_popup || d->m_popupLayoutPending)
        return;
    d->m_popupLayoutPending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_popupLayoutPending = false;
        updatePopupLayout();
    });
}

void MultiSelectComboBox::updatePopupLayout() {
    if (!d->m_popup)
        return;
    const bool empty = d->m_filterModel->rowCount() == 0;
    d->m_popup->view()->setVisible(!empty);
    if (d->m_emptyLabel)
        d->m_emptyLabel->setVisible(empty);
    const int popupWidth = d->m_popupWidth > 0 ? d->m_popupWidth : (d->m_fitPopupItems ? width() : 0);
    d->m_popup->setAdaptiveHeight(popupWidth, d->m_maxVisibleItems);
}

void MultiSelectComboBox::movePopupSelection(int direction) {
    if (!d->m_popup)
        return;
    const int count = d->m_filterModel->rowCount();
    int row = d->m_popup->view()->currentIndex().row();
    if (row < 0)
        row = direction > 0 ? -1 : count;
    for (int i = 0; i < count; ++i) {
        row = (row + direction + count) % count;
        const QModelIndex index = d->m_filterModel->index(row, 0);
        if (index.flags().testFlag(Qt::ItemIsEnabled) && index.flags().testFlag(Qt::ItemIsSelectable)) {
            d->m_popup->view()->setCurrentIndex(index);
            d->m_popup->view()->scrollTo(index);
            return;
        }
    }
}

bool MultiSelectComboBox::event(QEvent* event) {
    const bool handled = CompositeInputBase::event(event);
    if (d->m_editor && (event->type() == QEvent::FontChange || event->type() == QEvent::EnabledChange)) {
        if (!isEnabled())
            hidePopup();
        refreshTags();
    }
    return handled;
}

void MultiSelectComboBox::mousePressEvent(QMouseEvent* event) {
    CompositeInputBase::mousePressEvent(event);
    if (event->button() == Qt::LeftButton)
        showPopup();
}

} // namespace animatedwidgets

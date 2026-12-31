#include "animatedwidgets/comboboxes/multiselectcombobox.h"

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenumodel.h"
#include "animatedwidgets/popups/internal/popupdismissfilter.h"
#include "animatedwidgets/popups/ipopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/smoothscrolling.h"
#include "animatedwidgets/utils/widgetresources.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QWheelEvent>
#include <QtMath>

#include <optional>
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

WidgetStyleData buildEmbeddedLineEditManagedProperties() {
    WidgetStyleData props;
    const QVariant transparent = QVariant::fromValue(SurfaceFill::none());
    props.setProperty(StylePropertyNames::backgroundColor(), transparent);
    props.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), transparent);
    props.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(), transparent);
    props.setStateProperty(StateSet(StyleState::ReadOnly), StylePropertyNames::backgroundColor(), transparent);
    props.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(), transparent);
    props.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(), transparent);
    props.setProperty(StylePropertyNames::contentPadding(), 0);
    props.setProperty(StylePropertyNames::animationDuration(), 0);
    props.disableEffect(GlassStyle::staticEffectId());
    props.disableEffect(DropShadowEffect::staticEffectId());
    props.disableEffect(SheenEffect::staticEffectId());
    props.disableEffect(SpotlightEffect::staticEffectId());
    return props;
}

} // namespace

struct MultiSelectComboBox::Private {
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

    void applyTagLayout(TagWidget* tag) const {
        tag->setContentPadding(m_tagStyle.contentPadding);
        tag->setIconSize(m_tagStyle.iconSize);
        tag->setIconSpacing(m_tagStyle.iconSpacing);
        tag->setCloseButtonVisible(m_tagStyle.closeButtonVisible);
        tag->setCloseIcon(m_tagStyle.closeIcon);
        tag->setCloseIconSize(m_tagStyle.closeIconSize);
        tag->setCloseButtonSize(m_tagStyle.closeButtonSize);
    }

    void syncTagLayouts() const {
        if (m_tagStyleFactory)
            return;
        for (const auto& tag : m_tags) {
            if (tag)
                applyTagLayout(tag);
        }
    }

    DefaultPopupMenuModel* m_model = nullptr;
    PopupMenuFilterModel* m_filterModel = nullptr;
    CompactScrollArea* m_scrollArea = nullptr;
    QWidget* m_content = nullptr;
    QWidget* m_body = nullptr;
    QHBoxLayout* m_contentLayout = nullptr;
    QHBoxLayout* m_bodyLayout = nullptr;
    QPointer<LineEdit> m_editor;
    QLabel* m_placeholder = nullptr;
    QPointer<HoverIconButton> m_clearButton;
    QPointer<HoverIconButton> m_arrowButton;
    QList<QPointer<TagWidget>> m_tags;
    QPointer<PopupMenu> m_popup;
    QPointer<QLabel> m_emptyLabel;
    QString m_emptyText = MultiSelectComboBox::tr("No results");
    TagAppearance m_tagStyle;
    TagStyleFactory m_tagStyleFactory;
    QColor m_clearNormalColor = QColor(QStringLiteral("#64748b"));
    QColor m_clearHoverColor = QColor(QStringLiteral("#3478f6"));
    QColor m_clearPressedColor;
    QColor m_clearHoverBackground = QColor(QStringLiteral("#e9effb"));
    QColor m_clearPressedBackground;
    QColor m_arrowNormalColor = QColor(QStringLiteral("#64748b"));
    QColor m_arrowHoverColor = QColor(QStringLiteral("#3478f6"));
    QColor m_arrowHoverBackground = QColor(QStringLiteral("#e9effb"));
    bool m_clearIconHint = false;
    bool m_arrowIconHint = false;
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarAppearance> m_popupScrollBarStyle;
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
    : CompositeInputBase(InitMode::DeferredBinding, parent)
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
    d->m_editor->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; }"));
    if (ThemeBinding* editorBinding = ThemeBinding::find(d->m_editor)) {
        editorBinding->setAnchorWidget(this);
        editorBinding->setHostManagedProperties(buildEmbeddedLineEditManagedProperties(), true);
    }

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
    for (auto* button : {d->m_clearButton.data(), d->m_arrowButton.data()}) {
        button->setFocusPolicy(Qt::NoFocus);
        button->setFixedSize(d->m_clearButtonSize, d->m_clearButtonSize);
        button->setIconSize(QSize(14, 14));
        button->setAnimateContentColor(true);
        button->setCursor(Qt::PointingHandCursor);
        if (ThemeBinding* btnBinding = ThemeBinding::find(button))
            btnBinding->setAnchorWidget(this);
    }
    d->m_clearButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/inputs/clear.svg")));
    d->m_clearButton->setAccessibleName(tr("Clear selection"));
    d->m_arrowButton->setIcon(QIcon(QStringLiteral(":/animatedwidgets/comboboxes/dropdown.svg")));
    d->m_arrowButton->setAccessibleName(tr("Show options"));
    d->m_bodyLayout->addWidget(d->m_scrollArea);
    d->m_bodyLayout->addWidget(d->m_clearButton);
    d->m_bodyLayout->addWidget(d->m_arrowButton);

    const QPointer<MultiSelectComboBox> selfGuard(this);
    ManagedEditorHooks hooks;
    hooks.readOnlyProvider = [selfGuard]() {
        return selfGuard && selfGuard->d->m_editor && selfGuard->d->m_editor->isReadOnly();
    };
    hooks.contextSync = [selfGuard](ThemeContext* context) {
        if (!selfGuard)
            return;
        if (selfGuard->d->m_editor)
            selfGuard->d->m_editor->setThemeContext(context);
        if (selfGuard->d->m_clearButton)
            selfGuard->d->m_clearButton->setThemeContext(context);
        if (selfGuard->d->m_arrowButton)
            selfGuard->d->m_arrowButton->setThemeContext(context);
        const auto tags = selfGuard->d->m_tags;
        for (const auto& tag : tags) {
            if (!selfGuard)
                return;
            if (tag)
                tag->setThemeContext(context);
        }
        if (selfGuard && selfGuard->d->m_popup)
            selfGuard->d->m_popup->setThemeContext(context);
    };
    configureManagedEditor(d->m_body, std::move(hooks));
    setFocusProxy(d->m_editor);
    setFocusPolicy(Qt::ClickFocus);

    for (auto* widget : {static_cast<QWidget*>(d->m_editor.data()), d->m_content, d->m_scrollArea->viewport()})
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

    initializeThemeBinding(QStringList{QStringLiteral("MultiSelectComboBox"), QStringLiteral("CompositeInput")});
    syncManagedChildrenTheme();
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
    return d->m_editor.data();
}

HoverIconButton* MultiSelectComboBox::clearButton() const {
    return d->m_clearButton.data();
}

HoverIconButton* MultiSelectComboBox::arrowButton() const {
    return d->m_arrowButton.data();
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
    setFocusProxy(searchable && d->m_editor ? static_cast<QWidget*>(d->m_editor.data()) : d->m_content);
    updateContentLayout();
}

QString MultiSelectComboBox::placeholderText() const {
    return d->m_editor ? d->m_editor->placeholderText() : QString();
}

void MultiSelectComboBox::setPlaceholderText(const QString& text) {
    if (d->m_editor)
        d->m_editor->setPlaceholderText(text);
    d->m_placeholder->setText(text);
    updateContentLayout();
}

QString MultiSelectComboBox::searchText() const {
    return d->m_editor ? d->m_editor->text() : QString();
}

void MultiSelectComboBox::setSearchText(const QString& text) {
    if (d->m_editor)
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
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagIconHint(), enabled);
            },
            true);
    }
}

bool MultiSelectComboBox::clearIconHint() const {
    return d->m_clearButton ? d->m_clearButton->iconHint() : d->m_clearIconHint;
}

void MultiSelectComboBox::setClearIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearIconHint(), enabled);
            },
            false);
    }
    d->m_clearIconHint = enabled;
    syncManagedChildrenTheme();
}

bool MultiSelectComboBox::arrowIconHint() const {
    return d->m_arrowButton ? d->m_arrowButton->iconHint() : d->m_arrowIconHint;
}

void MultiSelectComboBox::setArrowIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::arrowIconHint(), enabled);
            },
            false);
    }
    d->m_arrowIconHint = enabled;
    syncManagedChildrenTheme();
}

bool MultiSelectComboBox::popupIconHint() const {
    return d->m_popupIconHint;
}

void MultiSelectComboBox::setPopupIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides([enabled](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::popupIconHint(), enabled);
        }, true);
    }
}

int MultiSelectComboBox::contentPadding() const {
    return d->m_contentPadding;
}

void MultiSelectComboBox::setContentPadding(int padding) {
    const int bounded = qMax(0, padding);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::contentPadding(), bounded);
            },
            false);
    }
    d->m_contentPadding = bounded;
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

TagAppearance MultiSelectComboBox::tagStyle() const {
    return d->m_tagStyle;
}

void MultiSelectComboBox::setTagStyle(const TagAppearance& style) {
    d->m_tagStyle = style;
    d->syncTagLayouts();
    updateContentLayout();
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides([&style](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::tagBackgroundColor(), QVariant::fromValue(style.resolvedBackgroundFill()));
            overrides.setProperty(StylePropertyNames::tagBorderColor(), style.border);
            overrides.setProperty(StylePropertyNames::tagTextColor(), style.content);
            overrides.setProperty(StylePropertyNames::tagCornerRadius(), qMax(0, style.cornerRadius));
            overrides.setProperty(StylePropertyNames::tagBorderWidth(), qMax(0, style.borderWidth));
            overrides.setProperty(StylePropertyNames::tagIconHint(), style.iconHint);
        }, true);
    }
}

void MultiSelectComboBox::setTagStyleFactory(TagStyleFactory factory) {
    d->m_tagStyleFactory = std::move(factory);
    refreshTags();
}

void MultiSelectComboBox::syncTagTheme(TagWidget* tag) const {
    if (!tag)
        return;

    if (const ThemeBinding* selfBinding = themeBinding(); selfBinding && selfBinding->explicitContext())
        tag->setThemeContext(selfBinding->explicitContext());

    if (ThemeBinding* tagBinding = ThemeBinding::find(tag)) {
        tagBinding->setAnchorWidget(const_cast<MultiSelectComboBox*>(this));
        WidgetStyleData managed;
        if (resolvedStyle().hasProperty(StylePropertyNames::tagBackgroundColor())) {
            managed.setProperty(StylePropertyNames::backgroundColor(),
                                QVariant::fromValue(d->m_tagStyle.resolvedBackgroundFill()));
        }
        if (resolvedStyle().hasProperty(StylePropertyNames::tagBorderColor())) {
            managed.setProperty(StylePropertyNames::borderColor(), d->m_tagStyle.border);
        }
        if (resolvedStyle().hasProperty(StylePropertyNames::tagTextColor())) {
            managed.setProperty(StylePropertyNames::textColor(), d->m_tagStyle.content);
        }
        if (resolvedStyle().hasProperty(StylePropertyNames::tagCornerRadius())) {
            managed.setProperty(StylePropertyNames::cornerRadius(), d->m_tagStyle.cornerRadius);
        }
        if (resolvedStyle().hasProperty(StylePropertyNames::tagBorderWidth())) {
            managed.setProperty(StylePropertyNames::borderWidth(), qreal(d->m_tagStyle.borderWidth));
        }
        if (resolvedStyle().hasProperty(StylePropertyNames::tagIconHint())
            || resolvedStyle().hasProperty(StylePropertyNames::iconHint())) {
            managed.setProperty(StylePropertyNames::iconHint(), d->m_tagStyle.iconHint);
        }
        tagBinding->setHostManagedProperties(managed, true);
    }
}

void MultiSelectComboBox::syncManagedChildrenTheme() {
    auto applyButton = [this](HoverIconButton* btn,
                              const QColor& normalColor,
                              const QColor& hoverColor,
                              const QColor& pressedColor,
                              const QColor& hoverBg,
                              const QColor& pressedBg,
                              bool iconHintEnabled) {
        if (!btn)
            return;
        if (ThemeBinding* binding = ThemeBinding::find(btn)) {
            binding->setAnchorWidget(this);
            WidgetStyleData managed;
            if (normalColor.isValid())
                managed.setProperty(StylePropertyNames::textColor(), normalColor);
            if (hoverColor.isValid())
                managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::textColor(), hoverColor);
            if (pressedColor.isValid())
                managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::textColor(), pressedColor);
            if (hoverBg.isValid()) {
                managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(hoverBg)));
            }
            if (pressedBg.isValid()) {
                managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(pressedBg)));
            }
            managed.setProperty(StylePropertyNames::iconHint(), iconHintEnabled);
            binding->setHostManagedProperties(managed, true);
        }
    };

    applyButton(d->m_clearButton, d->m_clearNormalColor, d->m_clearHoverColor, d->m_clearPressedColor,
                d->m_clearHoverBackground, d->m_clearPressedBackground, d->m_clearIconHint);
    applyButton(d->m_arrowButton, d->m_arrowNormalColor, d->m_arrowHoverColor, QColor(),
                d->m_arrowHoverBackground, QColor(), d->m_arrowIconHint);

    if (!d->m_tagStyleFactory) {
        for (const auto& tag : d->m_tags) {
            if (tag)
                syncTagTheme(tag);
        }
    }
}

void MultiSelectComboBox::refreshTags() {
    for (const auto& tag : d->m_tags) {
        if (!tag)
            continue;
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
        if (d->m_tagStyleFactory) {
            if (const ThemeBinding* selfBinding = themeBinding(); selfBinding && selfBinding->explicitContext())
                tag->setThemeContext(selfBinding->explicitContext());
            if (ThemeBinding* tagBinding = ThemeBinding::find(tag))
                tagBinding->setAnchorWidget(this);
            tag->setTagStyle(d->m_tagStyleFactory(index));
        } else {
            d->applyTagLayout(tag);
            syncTagTheme(tag);
        }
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
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [fill](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagBackgroundColor(), QVariant::fromValue(fill));
            },
            true);
    }
}

QColor MultiSelectComboBox::tagBorder() const {
    return d->m_tagStyle.border;
}

void MultiSelectComboBox::setTagBorder(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagBorderColor(), color);
            },
            true);
    }
}

QColor MultiSelectComboBox::tagContent() const {
    return d->m_tagStyle.content;
}

void MultiSelectComboBox::setTagContent(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagTextColor(), color);
            },
            true);
    }
}

int MultiSelectComboBox::tagCornerRadius() const {
    return d->m_tagStyle.cornerRadius;
}

void MultiSelectComboBox::setTagCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagCornerRadius(), bounded);
            },
            true);
    }
}

int MultiSelectComboBox::tagBorderWidth() const {
    return d->m_tagStyle.borderWidth;
}

void MultiSelectComboBox::setTagBorderWidth(int width) {
    const int bounded = qMax(0, width);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::tagBorderWidth(), bounded);
            },
            true);
    }
}

int MultiSelectComboBox::tagContentPadding() const {
    return d->m_tagStyle.contentPadding;
}

void MultiSelectComboBox::setTagContentPadding(int padding) {
    d->m_tagStyle.contentPadding = qMax(0, padding);
    d->syncTagLayouts();
    updateContentLayout();
}

QSize MultiSelectComboBox::tagIconSize() const {
    return d->m_tagStyle.iconSize;
}

void MultiSelectComboBox::setTagIconSize(const QSize& size) {
    d->m_tagStyle.iconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    d->syncTagLayouts();
    updateContentLayout();
}

int MultiSelectComboBox::tagIconSpacing() const {
    return d->m_tagStyle.iconSpacing;
}

void MultiSelectComboBox::setTagIconSpacing(int spacing) {
    d->m_tagStyle.iconSpacing = qMax(0, spacing);
    d->syncTagLayouts();
    updateContentLayout();
}

bool MultiSelectComboBox::tagCloseButtonVisible() const {
    return d->m_tagStyle.closeButtonVisible;
}

void MultiSelectComboBox::setTagCloseButtonVisible(bool visible) {
    d->m_tagStyle.closeButtonVisible = visible;
    d->syncTagLayouts();
    updateContentLayout();
}

QIcon MultiSelectComboBox::tagCloseIcon() const {
    return d->m_tagStyle.closeIcon;
}

void MultiSelectComboBox::setTagCloseIcon(const QIcon& icon) {
    d->m_tagStyle.closeIcon = icon;
    d->syncTagLayouts();
    updateContentLayout();
}

QSize MultiSelectComboBox::tagCloseIconSize() const {
    return d->m_tagStyle.closeIconSize;
}

void MultiSelectComboBox::setTagCloseIconSize(const QSize& size) {
    d->m_tagStyle.closeIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    d->syncTagLayouts();
    updateContentLayout();
}

int MultiSelectComboBox::tagCloseButtonSize() const {
    return d->m_tagStyle.closeButtonSize;
}

void MultiSelectComboBox::setTagCloseButtonSize(int size) {
    d->m_tagStyle.closeButtonSize = qMax(1, size);
    d->syncTagLayouts();
    updateContentLayout();
}

bool MultiSelectComboBox::clearButtonVisible() const {
    return d->m_clearButtonVisible;
}

void MultiSelectComboBox::setClearButtonVisible(bool visible) {
    d->m_clearButtonVisible = visible;
    updateContentLayout();
}

QIcon MultiSelectComboBox::clearIcon() const {
    return d->m_clearButton ? d->m_clearButton->icon() : QIcon();
}

void MultiSelectComboBox::setClearIcon(const QIcon& icon) {
    if (d->m_clearButton)
        d->m_clearButton->setIcon(icon);
}

QSize MultiSelectComboBox::clearIconSize() const {
    return d->m_clearButton ? d->m_clearButton->iconSize() : QSize();
}

void MultiSelectComboBox::setClearIconSize(const QSize& size) {
    if (d->m_clearButton)
        d->m_clearButton->setIconSize(QSize(qMax(1, size.width()), qMax(1, size.height())));
}

int MultiSelectComboBox::clearButtonSize() const {
    return d->m_clearButtonSize;
}

void MultiSelectComboBox::setClearButtonSize(int size) {
    const int bounded = qMax(1, size);
    if (d->m_clearButtonSize == bounded)
        return;
    d->m_clearButtonSize = bounded;
    if (d->m_clearButton)
        d->m_clearButton->setFixedSize(bounded, bounded);
    updateContentLayout();
}

QColor MultiSelectComboBox::clearButtonNormalColor() const {
    return d->m_clearButton ? d->m_clearButton->contentNormal() : d->m_clearNormalColor;
}

void MultiSelectComboBox::setClearButtonNormalColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearButtonColor(), color);
            },
            false);
    }
    d->m_clearNormalColor = color;
    syncManagedChildrenTheme();
}

QColor MultiSelectComboBox::clearButtonHoverColor() const {
    return d->m_clearButton ? d->m_clearButton->contentHover() : d->m_clearHoverColor;
}

void MultiSelectComboBox::setClearButtonHoverColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearButtonHoverColor(), color);
            },
            false);
    }
    d->m_clearHoverColor = color;
    syncManagedChildrenTheme();
}

QColor MultiSelectComboBox::clearButtonPressedColor() const {
    return d->m_clearButton ? d->m_clearButton->contentPressed() : d->m_clearPressedColor;
}

void MultiSelectComboBox::setClearButtonPressedColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearButtonPressedColor(), color);
            },
            false);
    }
    d->m_clearPressedColor = color;
    syncManagedChildrenTheme();
}

QColor MultiSelectComboBox::clearButtonBackgroundHover() const {
    return d->m_clearButton ? d->m_clearButton->backgroundColor(ButtonState::Hover) : d->m_clearHoverBackground;
}

void MultiSelectComboBox::setClearButtonBackgroundHover(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearButtonHoverBackground(), color);
            },
            false);
    }
    d->m_clearHoverBackground = color;
    syncManagedChildrenTheme();
}

QColor MultiSelectComboBox::clearButtonBackgroundPressed() const {
    return d->m_clearButton ? d->m_clearButton->backgroundColor(ButtonState::Pressed) : d->m_clearPressedBackground;
}

void MultiSelectComboBox::setClearButtonBackgroundPressed(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::clearButtonPressedBackground(), color);
            },
            false);
    }
    d->m_clearPressedBackground = color;
    syncManagedChildrenTheme();
}

bool MultiSelectComboBox::arrowVisible() const {
    return d->m_arrowVisible;
}

void MultiSelectComboBox::setArrowVisible(bool visible) {
    d->m_arrowVisible = visible;
    updateContentLayout();
}

QIcon MultiSelectComboBox::arrowIcon() const {
    return d->m_arrowButton ? d->m_arrowButton->icon() : QIcon();
}

void MultiSelectComboBox::setArrowIcon(const QIcon& icon) {
    if (d->m_arrowButton)
        d->m_arrowButton->setIcon(icon);
}

QSize MultiSelectComboBox::arrowIconSize() const {
    return d->m_arrowButton ? d->m_arrowButton->iconSize() : QSize();
}

void MultiSelectComboBox::setArrowIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_arrowButton) {
        d->m_arrowButton->setIconSize(bounded);
        d->m_arrowButton->setFixedSize(bounded + QSize(10, 10));
    }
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
        if (d->m_popupIconHint) {
            if (ThemeBinding* popupBinding = ThemeBinding::find(popup)) {
                popupBinding->editHostManagedProperties(
                    [](WidgetStyleData& props) {
                        props.setProperty(StylePropertyNames::iconHint(), true);
                    },
                    true);
            }
        }
    }
    if (d->m_emptyLabel) {
        QPalette pal = d->m_emptyLabel->palette();
        pal.setColor(QPalette::WindowText, style.itemDisabledText);
        d->m_emptyLabel->setPalette(pal);
    }
}

ScrollBarAppearance MultiSelectComboBox::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarAppearance{});
}

void MultiSelectComboBox::setPopupScrollBarStyle(const ScrollBarAppearance& style) {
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

QVector<SemanticPropertyBinding> MultiSelectComboBox::compositeSemanticBindings(const QString& widgetType) const {
    return StyleResolverV2::standardComboBoxBindings(widgetType);
}

void MultiSelectComboBox::captureCompositeThemeDefaults(WidgetStyleData& defaults) const {
    defaults.setProperty(StylePropertyNames::contentPadding(), d->m_contentPadding);
    defaults.setProperty(StylePropertyNames::clearButtonColor(), d->m_clearNormalColor);
    defaults.setProperty(StylePropertyNames::clearButtonHoverColor(), d->m_clearHoverColor);
    defaults.setProperty(StylePropertyNames::clearButtonHoverBackground(), d->m_clearHoverBackground);
    defaults.setProperty(StylePropertyNames::arrowColor(), d->m_arrowNormalColor);
    defaults.setProperty(StylePropertyNames::arrowHoverColor(), d->m_arrowHoverColor);
    defaults.setProperty(StylePropertyNames::arrowHoverBackground(), d->m_arrowHoverBackground);
}

void MultiSelectComboBox::applyCompositeThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                                   bool& geometryChanged, bool& visualChanged) {
    const int nextPadding = qMax(0, target.contentPadding(d->m_contentPadding));
    if (d->m_contentPadding != nextPadding) {
        d->m_contentPadding = nextPadding;
        geometryChanged = true;
        visualChanged = true;
        updateContentLayout();
    }

    auto readColor = [&](const QString& prop, QColor& field) -> bool {
        const QColor next = target.property(prop).value<QColor>();
        if (field == next)
            return false;
        field = next;
        return true;
    };

    bool childrenChanged = false;
    childrenChanged |= readColor(StylePropertyNames::clearButtonColor(), d->m_clearNormalColor);
    childrenChanged |= readColor(StylePropertyNames::clearButtonHoverColor(), d->m_clearHoverColor);
    childrenChanged |= readColor(StylePropertyNames::clearButtonPressedColor(), d->m_clearPressedColor);
    childrenChanged |= readColor(StylePropertyNames::clearButtonHoverBackground(), d->m_clearHoverBackground);
    childrenChanged |= readColor(StylePropertyNames::clearButtonPressedBackground(), d->m_clearPressedBackground);
    childrenChanged |= readColor(StylePropertyNames::arrowColor(), d->m_arrowNormalColor);
    childrenChanged |= readColor(StylePropertyNames::arrowHoverColor(), d->m_arrowHoverColor);
    childrenChanged |= readColor(StylePropertyNames::arrowHoverBackground(), d->m_arrowHoverBackground);

    const bool nextClearHint = target.hasProperty(StylePropertyNames::clearIconHint())
        ? target.property(StylePropertyNames::clearIconHint()).toBool()
        : target.iconHint(false);
    if (d->m_clearIconHint != nextClearHint) {
        d->m_clearIconHint = nextClearHint;
        childrenChanged = true;
    }

    const bool nextArrowHint = target.hasProperty(StylePropertyNames::arrowIconHint())
        ? target.property(StylePropertyNames::arrowIconHint()).toBool()
        : target.iconHint(false);
    if (d->m_arrowIconHint != nextArrowHint) {
        d->m_arrowIconHint = nextArrowHint;
        childrenChanged = true;
    }

    const bool nextPopupHint = target.hasProperty(StylePropertyNames::popupIconHint())
        ? target.property(StylePropertyNames::popupIconHint()).toBool()
        : target.iconHint(false);
    visualChanged |= d->m_popupIconHint != nextPopupHint;
    d->m_popupIconHint = nextPopupHint;
    if (ThemeBinding* popupBinding = ThemeBinding::find(d->m_popup)) {
        popupBinding->editHostManagedProperties([&](WidgetStyleData& props) {
            if (target.hasProperty(StylePropertyNames::popupIconHint()) || target.hasProperty(StylePropertyNames::iconHint()))
                props.setProperty(StylePropertyNames::iconHint(), nextPopupHint);
            else
                props.clearProperty(StylePropertyNames::iconHint());
        }, true);
    }

    const TagAppearance defaults;
    const QVariant background = target.property(StylePropertyNames::tagBackgroundColor());
    if (background.isValid()) {
        d->m_tagStyle.setBackgroundFillValue(background.userType() == qMetaTypeId<SurfaceFill>()
            ? background.value<SurfaceFill>() : SurfaceFill::solid(background.value<QColor>()));
    } else {
        d->m_tagStyle.background = defaults.background;
        d->m_tagStyle.backgroundFill = defaults.backgroundFill;
        d->m_tagStyle.hasBackgroundFill = false;
    }
    d->m_tagStyle.border = target.hasProperty(StylePropertyNames::tagBorderColor())
        ? target.property(StylePropertyNames::tagBorderColor()).value<QColor>() : defaults.border;
    d->m_tagStyle.content = target.hasProperty(StylePropertyNames::tagTextColor())
        ? target.property(StylePropertyNames::tagTextColor()).value<QColor>() : defaults.content;
    d->m_tagStyle.cornerRadius = target.hasProperty(StylePropertyNames::tagCornerRadius())
        ? qMax(0, target.property(StylePropertyNames::tagCornerRadius()).toInt()) : defaults.cornerRadius;
    d->m_tagStyle.borderWidth = target.hasProperty(StylePropertyNames::tagBorderWidth())
        ? qMax(0, target.property(StylePropertyNames::tagBorderWidth()).toInt()) : defaults.borderWidth;
    d->m_tagStyle.iconHint = target.hasProperty(StylePropertyNames::tagIconHint())
        ? target.property(StylePropertyNames::tagIconHint()).toBool() : target.iconHint(defaults.iconHint);

    // A declaration can disappear without changing its value. Release the corresponding host field too.
    visualChanged |= childrenChanged;
    syncManagedChildrenTheme();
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
        if (key->key() == Qt::Key_Backspace && d->m_editor && d->m_editor->text().isEmpty()
            && !d->m_preediting && key->modifiers() == Qt::NoModifier) {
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
    if (d->m_editor)
        d->m_editor->setVisible(d->m_searchable);
    d->m_placeholder->setVisible(!d->m_searchable && d->m_tags.isEmpty());
    if (d->m_clearButton)
        d->m_clearButton->setVisible(d->m_clearButtonVisible && !d->m_tags.isEmpty());
    if (d->m_arrowButton)
        d->m_arrowButton->setVisible(d->m_arrowVisible);

    int height = 0;
    if (d->m_editor) {
        const QString text = d->m_editor->text().isEmpty() && d->m_tags.isEmpty() ? placeholderText() : d->m_editor->text();
        const QFontMetricsF metrics(d->m_editor->font());
        d->m_editor->setFixedWidth(qMax(64, qCeil(metrics.horizontalAdvance(text)) + 16));
        d->m_editor->setFixedHeight(d->m_editor->sizeHint().height());
        if (d->m_searchable)
            height = d->m_editor->height();
    }
    if (!d->m_searchable && d->m_tags.isEmpty())
        height = d->m_placeholder->sizeHint().height();
    for (const auto& tag : d->m_tags) {
        if (tag)
            height = qMax(height, tag->sizeHint().height());
    }
    d->m_scrollArea->setFixedHeight(height);
    d->m_scrollArea->updateGeometry();
    updateGeometry();
    ensureEditorVisible();
}

void MultiSelectComboBox::ensureEditorVisible() {
    QTimer::singleShot(0, this, [this] {
        d->m_contentLayout->activate();
        if (d->m_searchable && d->m_editor)
            d->m_scrollArea->ensureWidgetVisible(d->m_editor, 4, 0);
        else if (!d->m_tags.isEmpty() && d->m_tags.last())
            d->m_scrollArea->ensureWidgetVisible(d->m_tags.last(), 4, 0);
    });
}

void MultiSelectComboBox::showPopup() {
    if (!isEnabled() || d->m_popup || d->m_model->rowCount() == 0)
        return;

    if (ThemeBinding* binding = mutableThemeBinding();
        binding && binding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return;
    }

    if (d->m_searchable && d->m_editor)
        d->m_editor->setFocus(Qt::MouseFocusReason);
    else
        d->m_content->setFocus(Qt::MouseFocusReason);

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
    if (const ThemeBinding* selfBinding = themeBinding(); selfBinding && selfBinding->explicitContext())
        popup->setThemeContext(selfBinding->explicitContext());
    if (effects()->isGlassEnabled())
        popup->setInheritedGlassBase(effects()->glassStyle());
    if (d->m_popupStyle)
        popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, popup->popupStyle())));
    if (d->m_popupListStyle)
        popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, popup->listStyle())));
    if (resolvedStyle().hasProperty(StylePropertyNames::popupIconHint()) || resolvedStyle().hasProperty(StylePropertyNames::iconHint())) {
        if (ThemeBinding* popupBinding = ThemeBinding::find(popup)) {
            popupBinding->editHostManagedProperties(
                [hint = d->m_popupIconHint](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::iconHint(), hint);
                },
                false);
        }
    }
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
            if (d->m_editor)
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
    if (d->m_editor)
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
    const QEvent::Type eventType = event->type();
    QPointer<MultiSelectComboBox> selfGuard(this);
    const bool handled = CompositeInputBase::event(event);
    if (!selfGuard || !d)
        return handled;
    if (d->m_editor && (eventType == QEvent::FontChange || eventType == QEvent::EnabledChange)) {
        if (!isEnabled())
            hidePopup();
        if (selfGuard)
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

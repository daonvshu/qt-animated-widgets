#include "animatedwidgets/comboboxes/creatablecombobox.h"

#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/comboboxes/internal/combocreationutils.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QKeyEvent>
#include <QLineEdit>

#include <optional>

namespace animatedwidgets {

struct CreatableComboBox::Private {
    explicit Private()
        : m_createText(tr("Create \"%1\""))
    {
    }

    QPointer<HoverButton> m_createButton;
    QList<QMetaObject::Connection> m_modelConnections;
    QString m_createText;
    QColor m_createButtonContentNormal = QColor(QStringLiteral("#1778ff"));
    QColor m_createButtonContentHover;
    QColor m_createButtonContentPressed;
    std::optional<QColor> m_createButtonBackgroundHover;
    QColor m_createButtonBackgroundPressed;
    QColor m_appliedCreateButtonHoverBackground;
    Qt::CaseSensitivity m_creationCaseSensitivity = Qt::CaseInsensitive;
    int m_minimumCreateLength = 1;
    int m_createButtonCornerRadius = 6;
    bool m_creationEnabled = true;
    bool m_creationSelected = false;
};

CreatableComboBox::CreatableComboBox(QWidget* parent)
    : SearchComboBox(InitMode::Subclassed, parent)
    , d(new Private)
{
    connect(this, &QComboBox::editTextChanged, this, [this] {
        selectCreationEntry(false);
        updateCreationEntry();
    });
    initThemeBinding();
}

CreatableComboBox::~CreatableComboBox() {
    disconnectCreationModel();
    disconnect(this, nullptr, this, nullptr);
}

bool CreatableComboBox::creationEnabled() const {
    return d->m_creationEnabled;
}

void CreatableComboBox::setCreationEnabled(bool enabled) {
    d->m_creationEnabled = enabled;
    updateCreationEntry();
}

QString CreatableComboBox::createText() const {
    return d->m_createText;
}

void CreatableComboBox::setCreateText(const QString& text) {
    d->m_createText = text;
    updateCreationEntry();
}

Qt::CaseSensitivity CreatableComboBox::creationCaseSensitivity() const {
    return d->m_creationCaseSensitivity;
}

void CreatableComboBox::setCreationCaseSensitivity(Qt::CaseSensitivity sensitivity) {
    d->m_creationCaseSensitivity = sensitivity;
    updateCreationEntry();
}

int CreatableComboBox::minimumCreateLength() const {
    return d->m_minimumCreateLength;
}

void CreatableComboBox::setMinimumCreateLength(int length) {
    d->m_minimumCreateLength = qMax(1, length);
    updateCreationEntry();
}

QColor CreatableComboBox::createButtonContentNormal() const {
    return d->m_createButtonContentNormal;
}

void CreatableComboBox::setCreateButtonContentNormal(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonContentColor(), color);
            },
            false);
    }
    d->m_createButtonContentNormal = color;
    applyCreateButtonStyle();
}

QColor CreatableComboBox::createButtonContentHover() const {
    return d->m_createButtonContentHover;
}

void CreatableComboBox::setCreateButtonContentHover(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonHoverContentColor(), color);
            },
            false);
    }
    d->m_createButtonContentHover = color;
    applyCreateButtonStyle();
}

QColor CreatableComboBox::createButtonContentPressed() const {
    return d->m_createButtonContentPressed;
}

void CreatableComboBox::setCreateButtonContentPressed(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonPressedContentColor(), color);
            },
            false);
    }
    d->m_createButtonContentPressed = color;
    applyCreateButtonStyle();
}

QColor CreatableComboBox::createButtonBackgroundHover() const {
    return d->m_createButtonBackgroundHover.value_or(QColor(QStringLiteral("#f2f3f5")));
}

void CreatableComboBox::setCreateButtonBackgroundHover(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonHoverBackground(), color);
            },
            false);
    }
    d->m_createButtonBackgroundHover = color;
    applyCreateButtonStyle();
}

QColor CreatableComboBox::createButtonBackgroundPressed() const {
    return d->m_createButtonBackgroundPressed;
}

void CreatableComboBox::setCreateButtonBackgroundPressed(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonPressedBackground(), color);
            },
            false);
    }
    d->m_createButtonBackgroundPressed = color;
    applyCreateButtonStyle();
}

int CreatableComboBox::createButtonCornerRadius() const {
    return d->m_createButtonCornerRadius;
}

void CreatableComboBox::setCreateButtonCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::createButtonCornerRadius(), bounded);
            },
            false);
    }
    d->m_createButtonCornerRadius = bounded;
    applyCreateButtonStyle();
}

QStringList CreatableComboBox::themeTypeChain() const {
    return QStringList{
        QStringLiteral("CreatableComboBox"),
        QStringLiteral("SearchComboBox"),
        QStringLiteral("ComboBox"),
        QStringLiteral("Input")
    };
}

void CreatableComboBox::captureComboThemeDefaults(WidgetStyleData& defaults) const {
    SearchComboBox::captureComboThemeDefaults(defaults);
    defaults.setProperty(StylePropertyNames::createButtonContentColor(), d->m_createButtonContentNormal);
    defaults.setProperty(StylePropertyNames::createButtonCornerRadius(), d->m_createButtonCornerRadius);
}

void CreatableComboBox::applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                             bool& geometryChanged, bool& visualChanged) {
    SearchComboBox::applyComboThemeStyle(target, diff, geometryChanged, visualChanged);
    bool changed = false;

    const QColor nextNormal = target.property(StylePropertyNames::createButtonContentColor()).value<QColor>();
    if (nextNormal.isValid() && d->m_createButtonContentNormal != nextNormal) {
        d->m_createButtonContentNormal = nextNormal;
        changed = true;
    }

    const QColor nextHover = target.property(StylePropertyNames::createButtonHoverContentColor()).value<QColor>();
    if (d->m_createButtonContentHover != nextHover) {
        d->m_createButtonContentHover = nextHover;
        changed = true;
    }

    const QColor nextPressed = target.property(StylePropertyNames::createButtonPressedContentColor()).value<QColor>();
    if (d->m_createButtonContentPressed != nextPressed) {
        d->m_createButtonContentPressed = nextPressed;
        changed = true;
    }

    const std::optional<QColor> nextHoverBg =
        target.hasProperty(StylePropertyNames::createButtonHoverBackground())
        ? std::optional<QColor>(target.property(StylePropertyNames::createButtonHoverBackground()).value<QColor>())
        : std::nullopt;
    if (d->m_createButtonBackgroundHover != nextHoverBg) {
        d->m_createButtonBackgroundHover = nextHoverBg;
        changed = true;
    }

    const QColor nextPressedBg = target.property(StylePropertyNames::createButtonPressedBackground()).value<QColor>();
    if (d->m_createButtonBackgroundPressed != nextPressedBg) {
        d->m_createButtonBackgroundPressed = nextPressedBg;
        changed = true;
    }

    if (target.hasProperty(StylePropertyNames::createButtonCornerRadius())) {
        const int nextRadius = qMax(0, target.property(StylePropertyNames::createButtonCornerRadius()).toInt());
        if (d->m_createButtonCornerRadius != nextRadius) {
            d->m_createButtonCornerRadius = nextRadius;
            changed = true;
        }
    }

    if (changed) {
        applyCreateButtonStyle();
        visualChanged = true;
    }
}

void CreatableComboBox::onThemeContextChanged(ThemeContext* context) {
    SearchComboBox::onThemeContextChanged(context);
    if (d->m_createButton)
        d->m_createButton->setThemeContext(context);
}

QString CreatableComboBox::creationCandidate() const {
    if (!d->m_creationEnabled || !isEnabled() || !isEditable() || !lineEdit()
        || lineEdit()->isReadOnly() || !lineEdit()->hasAcceptableInput() || editorIsComposing())
        return QString();

    return ComboCreationUtils::candidate(model(), rootModelIndex(), modelColumn(), lineEdit()->text(),
                                         d->m_creationCaseSensitivity, d->m_minimumCreateLength);
}

HoverButton* CreatableComboBox::createButton() const {
    return d->m_createButton;
}

bool CreatableComboBox::eventFilter(QObject* watched, QEvent* event) {
    const bool editorEvent = isEditable() && (watched == lineEdit() || watched == this);
    if (editorEvent && event->type() == QEvent::InputMethod) {
        const bool handled = SearchComboBox::eventFilter(watched, event);
        updateCreationEntry();
        return handled;
    }

    if (editorEvent && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (editorIsComposing())
            return false;
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            auto* popup = currentPopup();
            if (!creationCandidate().isEmpty() && (d->m_creationSelected || !popup || !popup->view()->currentIndex().isValid())) {
                const QPointer<CreatableComboBox> guard(this);
                requestCreation();
                if (guard)
                    clearFocus();
                return true;
            }
        }
        if ((key == Qt::Key_Up || key == Qt::Key_Down) && navigateCreationEntry(key == Qt::Key_Down ? 1 : -1))
            return true;
    }

    return SearchComboBox::eventFilter(watched, event);
}

void CreatableComboBox::requestCreation() {
    const QString candidate = creationCandidate();
    if (candidate.isEmpty())
        return;

    QPointer<CreatableComboBox> guard(this);
    hidePopup();
    if (guard)
        emit createRequested(candidate);
}

ComboListPopup* CreatableComboBox::createPopup() {
    auto* popup = new ComboListPopup(this);
    auto* button = new HoverButton(popup);
    button->setObjectName(QStringLiteral("createButton"));
    button->setFocusPolicy(Qt::NoFocus);
    button->setCheckable(true);
    button->setMinimumHeight(34);

    popup->setBottomWidget(button);
    d->m_createButton = button;
    applyCreateButtonStyle(popup);
    connect(button, &QPushButton::clicked, this, &CreatableComboBox::requestCreation);
    return popup;
}

bool CreatableComboBox::canShowPopup() const {
    return SearchComboBox::canShowPopup() || d->m_creationEnabled;
}

void CreatableComboBox::configurePopup(ComboListPopup* popup) {
    SearchComboBox::configurePopup(popup);
    if (d->m_createButton)
        applyCreateButtonStyle(popup);
    disconnectCreationModel();

    auto* source = model();
    d->m_modelConnections.append(connect(source, &QAbstractItemModel::rowsInserted, this, &CreatableComboBox::updateCreationEntry));
    d->m_modelConnections.append(connect(source, &QAbstractItemModel::rowsRemoved, this, &CreatableComboBox::updateCreationEntry));
    d->m_modelConnections.append(connect(source, &QAbstractItemModel::dataChanged, this, &CreatableComboBox::updateCreationEntry));
    d->m_modelConnections.append(connect(source, &QAbstractItemModel::modelReset, this, &CreatableComboBox::updateCreationEntry));

    updateCreationEntry();
}

void CreatableComboBox::disconnectCreationModel() {
    for (const auto& connection : d->m_modelConnections)
        disconnect(connection);
    d->m_modelConnections.clear();
}

void CreatableComboBox::popupClosed() {
    disconnectCreationModel();
    d->m_createButton = nullptr;
    d->m_creationSelected = false;
    SearchComboBox::popupClosed();
}

void CreatableComboBox::applyCreateButtonStyle(const ComboListPopup* popup) {
    if (!d->m_createButton)
        return;

    const ComboListPopup* activePopup = popup ? popup : currentPopup();
    const auto* listStyle = activePopup ? dynamic_cast<const DefaultPopupMenuListStyle*>(activePopup->listStyle()) : nullptr;
    const QColor hoverBackground = d->m_createButtonBackgroundHover.has_value()
        ? *d->m_createButtonBackgroundHover
        : (listStyle ? listStyle->itemHoverBackground : QColor(QStringLiteral("#f2f3f5")));

    d->m_appliedCreateButtonHoverBackground = hoverBackground;

    if (const ThemeBinding* selfBinding = themeBinding(); selfBinding && selfBinding->explicitContext())
        d->m_createButton->setThemeContext(selfBinding->explicitContext());

    if (ThemeBinding* buttonBinding = ThemeBinding::find(d->m_createButton)) {
        buttonBinding->setAnchorWidget(this);
        WidgetStyleData managed;
        managed.setProperty(StylePropertyNames::textColor(), d->m_createButtonContentNormal);
        if (d->m_createButtonContentHover.isValid()) {
            managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::textColor(),
                                     d->m_createButtonContentHover);
            managed.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::textColor(),
                                     d->m_createButtonContentHover);
        }
        if (d->m_createButtonContentPressed.isValid()) {
            managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::textColor(),
                                     d->m_createButtonContentPressed);
        }
        if (hoverBackground.isValid()) {
            const QVariant fill = QVariant::fromValue(SurfaceFill::solid(hoverBackground));
            managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), fill);
            managed.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::backgroundColor(), fill);
        }
        if (d->m_createButtonBackgroundPressed.isValid()) {
            managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                     QVariant::fromValue(SurfaceFill::solid(d->m_createButtonBackgroundPressed)));
        }
        managed.setProperty(StylePropertyNames::cornerRadius(), d->m_createButtonCornerRadius);
        buttonBinding->setHostManagedProperties(managed, true);
    }
}

void CreatableComboBox::updateCreationEntry() {
    if (!d->m_createButton)
        return;

    const QString candidate = creationCandidate();
    const bool available = !candidate.isEmpty();
    d->m_createButton->setVisible(available);
    if (!available)
        selectCreationEntry(false);
    else
        d->m_createButton->setText(d->m_createText.contains(QStringLiteral("%1")) ? d->m_createText.arg(candidate) : d->m_createText);

    if (auto* popup = currentPopup())
        popup->setAdaptiveHeight(resolvedPopupWidth(), maxVisibleItems());
}

void CreatableComboBox::selectCreationEntry(bool selected) {
    d->m_creationSelected = selected;
    if (d->m_createButton)
        d->m_createButton->setChecked(selected);
}

bool CreatableComboBox::navigateCreationEntry(int direction) {
    auto* popup = currentPopup();
    if (!popup || creationCandidate().isEmpty())
        return false;

    auto* view = popup->view();
    if (d->m_creationSelected) {
        selectCreationEntry(false);
        popup->moveSelection(direction);
        if (!view->currentIndex().isValid())
            selectCreationEntry(true);
        return true;
    }

    const QModelIndex current = view->currentIndex();
    const int rows = view->model()->rowCount(view->rootIndex());
    int row = current.isValid() ? current.row() + direction : direction > 0 ? 0 : rows - 1;
    for (; row >= 0 && row < rows; row += direction) {
        const QModelIndex index = view->model()->index(row, modelColumn(), view->rootIndex());
        if (index.flags().testFlag(Qt::ItemIsEnabled) && index.flags().testFlag(Qt::ItemIsSelectable))
            return false;
    }

    view->setCurrentIndex(QModelIndex());
    selectCreationEntry(true);
    return true;
}

bool CreatableComboBox::event(QEvent* event) {
    const bool handled = SearchComboBox::event(event);
    if (event->type() == QEvent::EnabledChange)
        updateCreationEntry();
    return handled;
}

} // namespace animatedwidgets

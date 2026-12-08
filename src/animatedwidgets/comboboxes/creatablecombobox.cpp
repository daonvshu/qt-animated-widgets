#include "animatedwidgets/comboboxes/creatablecombobox.h"

#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/comboboxes/internal/combocreationutils.h"

#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QKeyEvent>
#include <QLineEdit>

namespace animatedwidgets {

struct CreatableComboBox::Private {
    explicit Private()
        : m_createText(tr("Create \"%1\""))
    {
    }

    QPointer<HoverButton> m_createButton;
    QList<QMetaObject::Connection> m_modelConnections;
    QString m_createText;
    Qt::CaseSensitivity m_creationCaseSensitivity = Qt::CaseInsensitive;
    int m_minimumCreateLength = 1;
    bool m_creationEnabled = true;
    bool m_creationSelected = false;
};

CreatableComboBox::CreatableComboBox(QWidget* parent)
    : SearchComboBox(parent)
    , d(new Private)
{
    connect(this, &QComboBox::editTextChanged, this, [this] {
        selectCreationEntry(false);
        updateCreationEntry();
    });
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
    button->setFocusPolicy(Qt::NoFocus);
    button->setCheckable(true);
    button->setMinimumHeight(34);
    button->setContentNormal(QColor(QStringLiteral("#1778ff")));
    button->setBackgroundHover(QColor(QStringLiteral("#f2f3f5")));
    button->setBackgroundChecked(QColor(QStringLiteral("#e3f3ff")));

    popup->setBottomWidget(button);
    d->m_createButton = button;
    connect(button, &QPushButton::clicked, this, &CreatableComboBox::requestCreation);
    return popup;
}

bool CreatableComboBox::canShowPopup() const {
    return SearchComboBox::canShowPopup() || d->m_creationEnabled;
}

void CreatableComboBox::configurePopup(ComboListPopup* popup) {
    SearchComboBox::configurePopup(popup);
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
        popup->setAdaptiveHeight(popupWidth() > 0 ? popupWidth() : width(), maxVisibleItems());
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

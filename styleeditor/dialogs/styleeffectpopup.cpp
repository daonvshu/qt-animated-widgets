#include "styleeffectpopup.h"

#include "colorpickerdialog.h"
#include "../panels/stylepropertyrow.h"
#include "../themes/stylethememanager.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/styleeditor/utils/stylepropertystateutils.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QAbstractButton>
#include <QMouseEvent>
#include <QScopedValueRollback>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyStateUtils;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

constexpr int kPopupWidth = 380;
constexpr int kMinPopupHeight = 220;
constexpr int kMaxPopupHeight = 520;

QPoint eventGlobalPos(const QMouseEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->globalPosition().toPoint();
#else
    return event->globalPos();
#endif
}

} // namespace

StyleEffectPopup::StyleEffectPopup(Mode mode, const QList<EffectEntry>& effects, const QString& initialEffectId,
                                   const QList<StyleProperty>& allProperties, QWidget* parent)
    : StylePopupDialog(parent)
    , m_mode(mode)
    , m_effects(effects)
    , m_allProperties(allProperties)
    , m_currentEffectId(initialEffectId)
{
    setWindowModality(Qt::NonModal);
    createLayout();

    connect(this, &BasePopupDlg::closeRequested, this, [this] {
        if (m_mode == Mode::Add && !m_committedAdd && !m_cancelledNotified && !m_currentEffectId.isEmpty()) {
            m_cancelledNotified = true;
            emit addCancelled(m_currentEffectId);
        }
    });
}

StyleEffectPopup::Mode StyleEffectPopup::mode() const {
    return m_mode;
}

QString StyleEffectPopup::currentEffectId() const {
    return m_currentEffectId;
}

void StyleEffectPopup::setAnchorWidget(QWidget* anchor) {
    m_anchor = anchor;
}

void StyleEffectPopup::createLayout() {
    ui.setupUi(this);

    animatedwidgets::ScrollBar::installOn(*ui.parametersScrollArea, Qt::Vertical);
    animatedwidgets::SmoothScrolling::install(ui.parametersScrollArea);
    ui.parametersScrollArea->viewport()->setAutoFillBackground(false);

    const bool addMode = m_mode == Mode::Add;
    ui.typeRow->setVisible(addMode);
    ui.cancelButton->setVisible(addMode);
    ui.acceptButton->setVisible(addMode);
    ui.closeFooterButton->setVisible(!addMode);

    if (addMode) {
        ui.titleLabel->setText(tr("Add effect"));
        ui.hintLabel->setText(tr("Choose an effect type and adjust parameters. Changes preview live."));

        const QScopedValueRollback<bool> guard(m_updatingCombo, true);
        int selectedIndex = 0;
        for (int i = 0; i < m_effects.size(); ++i) {
            const EffectEntry& entry = m_effects.at(i);
            ui.typeCombo->addItem(entry.title, entry.id);
            if (entry.id == m_currentEffectId)
                selectedIndex = i;
        }
        if (!m_effects.isEmpty()) {
            ui.typeCombo->setCurrentIndex(selectedIndex);
            m_currentEffectId = m_effects.at(selectedIndex).id;
        }
    } else {
        QString title = m_currentEffectId;
        for (const EffectEntry& entry : m_effects) {
            if (entry.id == m_currentEffectId) {
                title = entry.title;
                break;
            }
        }
        ui.titleLabel->setText(tr("%1 settings").arg(title));
        ui.hintLabel->setText(tr("Changes apply to the live preview immediately."));
    }

    rebuildParameterRows();
    resize(kPopupWidth, qBound(kMinPopupHeight, sizeHint().height(), kMaxPopupHeight));
}

void StyleEffectPopup::showDialog() {
    StyleThemeManager::prepareWidget(this);
    const int contentHeight = ui.parametersContainer->sizeHint().height();
    const int chromeHeight = m_mode == Mode::Add ? 186 : 148;
    const int desiredHeight = qBound(kMinPopupHeight, contentHeight + chromeHeight, kMaxPopupHeight);
    resize(kPopupWidth, desiredHeight);
    ensureShadowSizeExpanded();

    const QMargins margins = shadowMargins();
    if (m_anchor && m_anchor->isVisible()) {
        const QRect anchorRect(m_anchor->mapToGlobal(QPoint()), m_anchor->size());
        const QPoint position(anchorRect.left() + 8, anchorRect.center().y() - height() / 2);
        moveTo(position + QPoint(margins.left(), margins.top()), Qt::TopEdge, Qt::AlignLeft);
    } else if (const QWidget* owner = parentWidget()) {
        const QRect ownerRect(owner->mapToGlobal(QPoint()), owner->size());
        const QPoint position(ownerRect.left() + 48, ownerRect.center().y() - height() / 2);
        moveTo(position + QPoint(margins.left(), margins.top()), Qt::TopEdge, Qt::AlignLeft);
    }
    show();
}

void StyleEffectPopup::syncProperties(const QList<StyleProperty>& allProperties) {
    m_allProperties = allProperties;
    bindParameterRows();
}

void StyleEffectPopup::dismissWithoutAnimation() {
    if (m_colorPopup)
        m_colorPopup->close();
    if (m_mode == Mode::Add && !m_committedAdd && !m_cancelledNotified && !m_currentEffectId.isEmpty()) {
        m_cancelledNotified = true;
        emit addCancelled(m_currentEffectId);
    }
    close();
}

void StyleEffectPopup::rebuildParameterRows() {
    clearParameterRows();

    const EffectEntry* current = nullptr;
    for (const EffectEntry& entry : m_effects) {
        if (entry.id == m_currentEffectId) {
            current = &entry;
            break;
        }
    }
    if (!current)
        return;

    for (const QString& name : current->parameterNames) {
        const StyleProperty* prop = findProperty(name);
        if (!prop)
            continue;

        StylePropertyType rowType = prop->type;
        if (rowType == StylePropertyType::KeySequence)
            rowType = StylePropertyType::Text;

        auto* row = new StylePropertyRow(rowType, ui.parametersContainer);
        connect(row, &StylePropertyRow::valueEdited, this, [this](const QString& propName, const QVariant& value) {
            emit propertyEdited(propName, value);
        });
        connect(row, &StylePropertyRow::colorRequested, this, &StyleEffectPopup::openColorPicker);
        connect(row, &StylePropertyRow::resetRequested, this, [this](const QString& propName) {
            if (const StyleProperty* target = findProperty(propName))
                emit propertyEdited(propName, target->defaultValue);
        });
        ui.parametersLayout->addWidget(row);
        m_rows.insert(name, row);
    }
    ui.parametersLayout->addStretch(1);

    StyleThemeManager::prepareWidget(ui.parametersContainer);
    bindParameterRows();
}

void StyleEffectPopup::clearParameterRows() {
    m_rows.clear();
    while (QLayoutItem* item = ui.parametersLayout->takeAt(0)) {
        if (QWidget* widget = item->widget())
            delete widget;
        delete item;
    }
}

void StyleEffectPopup::bindParameterRows() {
    for (auto it = m_rows.cbegin(); it != m_rows.cend(); ++it) {
        StylePropertyRow* row = it.value();
        const StyleProperty* prop = findProperty(it.key());
        if (!row || !prop)
            continue;
        const bool enabled = StylePropertyStateUtils::isEnabled(*prop, m_allProperties);
        row->bind(*prop, QString(), enabled);
    }
}

const StyleProperty* StyleEffectPopup::findProperty(const QString& name) const {
    for (const StyleProperty& prop : m_allProperties) {
        if (prop.name == name)
            return &prop;
    }
    return nullptr;
}

void StyleEffectPopup::openColorPicker(const QString& propertyName, const QColor& color) {
    if (m_colorPopup)
        return;
    const StyleProperty* prop = findProperty(propertyName);
    if (!prop || !StylePropertyStateUtils::isEnabled(*prop, m_allProperties))
        return;

    auto* popup = new ColorPickerDialog(color, this);
    m_colorPopup = popup;
    connect(popup, &ColorPickerDialog::colorAccepted, this, [this, propertyName](const QColor& picked) {
        emit propertyEdited(propertyName, picked);
    });
    popup->showDialog();
}

void StyleEffectPopup::cancelAndClose() {
    if (m_mode == Mode::Add && !m_committedAdd && !m_cancelledNotified && !m_currentEffectId.isEmpty()) {
        m_cancelledNotified = true;
        emit addCancelled(m_currentEffectId);
    }
    finish(0);
}

void StyleEffectPopup::on_typeCombo_currentIndexChanged(int index) {
    if (m_updatingCombo || m_mode != Mode::Add || index < 0 || index >= m_effects.size())
        return;

    const QString nextId = m_effects.at(index).id;
    if (nextId == m_currentEffectId)
        return;

    const QString previousId = m_currentEffectId;
    m_currentEffectId = nextId;
    emit effectCandidateChanged(previousId, nextId);
    rebuildParameterRows();
}

void StyleEffectPopup::on_resetButton_clicked() {
    if (!m_currentEffectId.isEmpty())
        emit resetEffectRequested(m_currentEffectId);
}

void StyleEffectPopup::on_cancelButton_clicked() {
    cancelAndClose();
}

void StyleEffectPopup::on_acceptButton_clicked() {
    if (m_mode == Mode::Add && !m_currentEffectId.isEmpty()) {
        m_committedAdd = true;
        emit effectAdded(m_currentEffectId);
    }
    finish(1);
}

void StyleEffectPopup::on_closeButton_clicked() {
    if (m_mode == Mode::Add)
        cancelAndClose();
    else
        finish(1);
}

void StyleEffectPopup::on_closeFooterButton_clicked() {
    finish(1);
}

void StyleEffectPopup::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const bool inScrollArea = ui.parametersScrollArea
            && ui.parametersScrollArea->geometry().contains(event->pos());
        QWidget* child = childAt(event->pos());
        const bool onInteractive = inScrollArea
            || (child
                && (qobject_cast<QAbstractButton*>(child) || child->inherits("QLineEdit")
                    || child->inherits("QAbstractSpinBox") || child->inherits("QComboBox")));
        if (!onInteractive) {
            m_dragging = true;
            m_dragOffset = eventGlobalPos(event) - frameGeometry().topLeft();
            event->accept();
            return;
        }
    }
    StylePopupDialog::mousePressEvent(event);
}

void StyleEffectPopup::mouseMoveEvent(QMouseEvent* event) {
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(eventGlobalPos(event) - m_dragOffset);
        event->accept();
        return;
    }
    StylePopupDialog::mouseMoveEvent(event);
}

void StyleEffectPopup::mouseReleaseEvent(QMouseEvent* event) {
    if (m_dragging && event->button() == Qt::LeftButton) {
        m_dragging = false;
        event->accept();
        return;
    }
    StylePopupDialog::mouseReleaseEvent(event);
}

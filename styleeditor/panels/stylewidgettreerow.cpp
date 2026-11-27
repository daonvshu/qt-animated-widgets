#include "stylewidgettreerow.h"

#include "stylewidgettreemodel.h"
#include "../themes/stylethememanager.h"

#include "animatedwidgets/popups/popupmenu.h"

#include <QAbstractItemView>
#include <QFontMetrics>
#include <QPainter>
#include <QTimer>

#include <memory>

StyleWidgetTreeRow::StyleWidgetTreeRow(QWidget* parent)
    : QWidget(parent)
{
    createLayout();
}

void StyleWidgetTreeRow::createLayout() {
    ui.setupUi(this);
    ui.nameLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui.detailLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    StyleThemeManager::prepareWidget(this);
}

void StyleWidgetTreeRow::bind(const QModelIndex& index) {
    if (m_actionMenu && m_index != index)
        m_actionMenu->close();

    m_index = QPersistentModelIndex(index);
    const bool category = !index.parent().isValid();
    ui.nameLabel->setText(index.data().toString());
    ui.detailLabel->setText(index.data(StyleWidgetTreeModel::DetailRole).toString());
    setToolTip(index.data(Qt::ToolTipRole).toString());

    QFont font = ui.nameLabel->font();
    font.setBold(category);
    ui.nameLabel->setFont(font);
    static const QIcon moreIcon = [] {
        QPixmap pixmap(48, 48);
        pixmap.setDevicePixelRatio(2);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        for (int x : {4, 12, 20})
            painter.drawEllipse(QPointF(x, 12), 2.25, 2.25);
        painter.end();
        return QIcon(pixmap);
    }();
    ui.actionButton->setIcon(category ? QIcon(QStringLiteral(":/styleeditor/icons/add.svg")) : moreIcon);
    ui.actionButton->setToolTip(category ? tr("Add a style") : tr("Style actions"));
    ui.actionButton->setAccessibleName(ui.actionButton->toolTip());
    ui.actionButton->setEnabled(index.isValid() && (!category || index.data(StyleWidgetTreeModel::ActionEnabledRole).toBool()));
}

void StyleWidgetTreeRow::unbind() {
    m_index = QPersistentModelIndex();
    if (m_actionMenu)
        m_actionMenu->close();
    ui.nameLabel->clear();
    ui.detailLabel->clear();
    setToolTip(QString());
    ui.actionButton->setEnabled(false);
}

void StyleWidgetTreeRow::on_actionButton_clicked() {
    if (!m_index.isValid())
        return;
    if (m_index.parent().isValid())
        showActionMenu();
    else
        emit actionRequested(m_index);
}

void StyleWidgetTreeRow::showActionMenu() {
    if (m_actionMenu)
        return;

    enum Action { NoAction, Edit, Remove };
    static constexpr int actionRole = Qt::UserRole + 200;
    animatedwidgets::PopupMenuItem edit;
    edit.text = tr("Edit style");
    edit.icon = QIcon(QStringLiteral(":/styleeditor/icons/edit.svg"));
    edit.enabled = m_index.data(StyleWidgetTreeModel::ActionEnabledRole).toBool();
    edit.values.insert(actionRole, Edit);

    animatedwidgets::PopupMenuItem remove;
    remove.text = tr("Remove style");
    remove.icon = QIcon(QStringLiteral(":/styleeditor/icons/close.svg"));
    remove.values.insert(actionRole, Remove);

    auto* popup = new animatedwidgets::PopupMenu(this);
    m_actionMenu = popup;
    popup->setItems({edit, remove});
    StyleThemeManager::preparePopup(popup);
    const QFontMetrics metrics(popup->view() ? popup->view()->font() : popup->font());
    const int textWidth = qMax(metrics.horizontalAdvance(edit.text), metrics.horizontalAdvance(remove.text));
    popup->setAdaptiveHeight(qMax(124, textWidth + 52));
    popup->moveToTargetBottom(ui.actionButton, Qt::AlignRight);

    const QPersistentModelIndex itemIndex = m_index;
    const auto chosenAction = std::make_shared<int>(NoAction);
    connect(popup, &animatedwidgets::PopupMenu::itemTriggered, this, [chosenAction](const QModelIndex& index) {
        if (*chosenAction == NoAction)
            *chosenAction = index.data(actionRole).toInt();
    });
    connect(popup, &animatedwidgets::PopupMenu::popClosed, this, [this, itemIndex, chosenAction] {
        const int action = *chosenAction;
        if (action == NoAction || !itemIndex.isValid())
            return;
        // Release the popup's input grab before opening a modal style dialog.
        QTimer::singleShot(0, this, [this, itemIndex, action] {
            if (!itemIndex.isValid())
                return;
            if (action == Edit)
                emit actionRequested(itemIndex);
            else if (action == Remove)
                emit removeRequested(itemIndex);
        });
    });
    popup->show();
}

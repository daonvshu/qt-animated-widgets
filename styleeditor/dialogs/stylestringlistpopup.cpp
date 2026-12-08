#include "stylestringlistpopup.h"

#include <QKeyEvent>
#include <QTextCursor>

StyleStringListPopup::StyleStringListPopup(const QString& title, const QString& hint, const QStringList& items, QWidget* parent)
    : StylePopupDialog(parent)
{
    createLayout();

    const QString heading = title.trimmed().isEmpty() ? QStringLiteral("Edit items") : title.trimmed();
    setWindowTitle(heading);
    ui.titleLabel->setText(heading);
    ui.hintLabel->setText(hint.trimmed().isEmpty() ? QStringLiteral("Enter one item per line.") : hint.trimmed());

    ui.itemsEdit->setPlainText(items.join(QLatin1Char('\n')));
    QTextCursor cursor = ui.itemsEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    ui.itemsEdit->setTextCursor(cursor);
    refreshCount();

    connect(this, &StylePopupDialog::finished, this, [this](int result) {
        if (result == 1)
            emit itemsAccepted(m_items);
    });
}

void StyleStringListPopup::createLayout() {
    ui.setupUi(this);
    ui.itemsEdit->installEventFilter(this);
    setFocusProxy(ui.itemsEdit);
}

bool StyleStringListPopup::eventFilter(QObject* watched, QEvent* event) {
    if (watched == ui.itemsEdit && !ui.itemsEdit->isReadOnly() && event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if ((key->modifiers() & Qt::ControlModifier) && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)) {
            on_acceptButton_clicked();
            return true;
        }
    }
    return StylePopupDialog::eventFilter(watched, event);
}

void StyleStringListPopup::blockInputOnClose() {
    // Keep the editor palette active while the window fades out.
    ui.itemsEdit->setReadOnly(true);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

QStringList StyleStringListPopup::parsedItems() const {
    const QString raw = ui.itemsEdit->toPlainText();
    if (raw.isEmpty())
        return {};

    QStringList items;
    const QStringList lines = raw.split(QLatin1Char('\n'));
    items.reserve(lines.size());
    for (QString line : lines) {
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty())
            items.append(trimmed);
    }
    return items;
}

void StyleStringListPopup::refreshCount() {
    const int count = parsedItems().size();
    ui.countLabel->setText(count == 1 ? QStringLiteral("1 item") : QStringLiteral("%1 items").arg(count));
    ui.clearButton->setEnabled(!ui.itemsEdit->toPlainText().isEmpty());
}

void StyleStringListPopup::on_itemsEdit_textChanged() {
    refreshCount();
}

void StyleStringListPopup::on_clearButton_clicked() {
    ui.itemsEdit->clear();
    ui.itemsEdit->setFocus();
}

void StyleStringListPopup::on_cancelButton_clicked() {
    finish(0);
}

void StyleStringListPopup::on_acceptButton_clicked() {
    m_items = parsedItems();
    finish(1);
}

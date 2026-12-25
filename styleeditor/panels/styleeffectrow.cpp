#include "styleeffectrow.h"

#include "../themes/stylethememanager.h"

StyleEffectRow::StyleEffectRow(QWidget* parent)
    : QWidget(parent)
{
    createLayout();
}

void StyleEffectRow::createLayout() {
    ui.setupUi(this);
    ui.nameLabel->setTextFormat(Qt::PlainText);
    StyleThemeManager::prepareWidget(this);
}

void StyleEffectRow::bind(const QString& effectId, const QString& title) {
    m_effectId = effectId;
    ui.nameLabel->setText(title);
    ui.nameLabel->setToolTip(title);
    setAccessibleName(title);
    ui.settingsButton->setToolTip(tr("Configure %1").arg(title));
    ui.removeButton->setToolTip(tr("Remove %1").arg(title));
}

void StyleEffectRow::unbind() {
    m_effectId.clear();
    ui.nameLabel->clear();
    ui.nameLabel->setToolTip(QString());
    setAccessibleName(QString());
}

QSize StyleEffectRow::sizeHint() const {
    return QSize(QWidget::sizeHint().width(), 30);
}

QSize StyleEffectRow::minimumSizeHint() const {
    return QSize(0, 30);
}

void StyleEffectRow::on_settingsButton_clicked() {
    if (!m_effectId.isEmpty())
        emit settingsRequested(m_effectId);
}

void StyleEffectRow::on_removeButton_clicked() {
    if (!m_effectId.isEmpty())
        emit removeRequested(m_effectId);
}

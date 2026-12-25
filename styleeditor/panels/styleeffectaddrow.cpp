#include "styleeffectaddrow.h"

#include "../themes/stylethememanager.h"

#include "animatedwidgets/buttons/outlinebutton.h"

#include <QHBoxLayout>
#include <QIcon>

StyleEffectAddRow::StyleEffectAddRow(QWidget* parent)
    : QWidget(parent)
{
    createLayout();
}

void StyleEffectAddRow::createLayout() {
    setObjectName(QStringLiteral("StyleEffectAddRow"));
    setStyleSheet(QStringLiteral(
        "QWidget#StyleEffectAddRow { background: transparent; }"
        "#StyleEffectAddRow animatedwidgets--OutlineButton#addEffectButton {"
        "    font-size: 11px;"
        "    min-height: 24px;"
        "    max-height: 24px;"
        "    qproperty-cornerRadius: 4;"
        "    qproperty-contentHorizontalPadding: 8;"
        "    qproperty-contentVerticalPadding: 0;"
        "    qproperty-iconHint: true;"
        "    qproperty-animateContentColor: true;"
        "}"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(0);

    m_addButton = new animatedwidgets::OutlineButton(this);
    m_addButton->setObjectName(QStringLiteral("addEffectButton"));
    m_addButton->setIcon(QIcon(QStringLiteral(":/styleeditor/icons/add.svg")));
    m_addButton->setIconSize(QSize(12, 12));
    m_addButton->setText(tr("Add effect"));
    m_addButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    layout->addWidget(m_addButton);

    connect(m_addButton, &animatedwidgets::OutlineButton::clicked, this, &StyleEffectAddRow::addRequested);

    StyleThemeManager::prepareWidget(this);
}

void StyleEffectAddRow::bind(bool enabled) {
    m_addButton->setEnabled(enabled);
    m_addButton->setToolTip(enabled ? tr("Add a visual effect") : tr("All available effects have been added"));
}

void StyleEffectAddRow::unbind() {
    m_addButton->setEnabled(false);
}

QSize StyleEffectAddRow::sizeHint() const {
    return QSize(QWidget::sizeHint().width(), 32);
}

QSize StyleEffectAddRow::minimumSizeHint() const {
    return QSize(0, 32);
}

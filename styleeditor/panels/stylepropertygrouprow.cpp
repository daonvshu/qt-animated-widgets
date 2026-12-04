#include "stylepropertygrouprow.h"

#include "../themes/stylethememanager.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QModelIndex>

StylePropertyGroupRow::StylePropertyGroupRow(QWidget* parent)
    : QWidget(parent)
{
    createLayout();
}

void StylePropertyGroupRow::createLayout() {
    setObjectName(QStringLiteral("StylePropertyGroupRow"));
    setAttribute(Qt::WA_TransparentForMouseEvents);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 0, 8, 0);
    layout->setSpacing(0);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName(QStringLiteral("groupTitleLabel"));
    m_titleLabel->setTextFormat(Qt::PlainText);
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QFont font = m_titleLabel->font();
    font.setBold(true);
    m_titleLabel->setFont(font);
    layout->addWidget(m_titleLabel, 1);

    StyleThemeManager::prepareWidget(this);
}

void StylePropertyGroupRow::bind(const QModelIndex& index) {
    m_titleLabel->setText(index.data().toString());
    setAccessibleName(m_titleLabel->text());
}

void StylePropertyGroupRow::unbind() {
    m_titleLabel->clear();
    setAccessibleName(QString());
}

QSize StylePropertyGroupRow::sizeHint() const {
    return QSize(QWidget::sizeHint().width(), 32);
}

QSize StylePropertyGroupRow::minimumSizeHint() const {
    return QSize(0, 32);
}

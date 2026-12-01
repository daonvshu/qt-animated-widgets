#include "stylepropertyrow.h"

#include "../utils/stylepropertyeditorutils.h"
#include "../themes/stylethememanager.h"

#include <QEvent>
#include <QFileInfo>
#include <QFontMetrics>
#include <QTextLayout>

StylePropertyRow::StylePropertyRow(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent)
    : QWidget(parent)
    , m_property(property)
{
    createLayout();
}

void StylePropertyRow::createLayout() {
    ui.setupUi(this);
    const QString name = m_property.label.isEmpty() ? m_property.name : m_property.label;
    ui.nameLabel->setAccessibleName(name);
    ui.nameLabel->setToolTip(m_property.description.isEmpty() ? name : name + QLatin1Char('\n') + m_property.description);
    setToolTip(m_property.description);

    if (m_property.type == animatedwidgets::styleeditor::StylePropertyType::Color) {
        m_colorButton = new animatedwidgets::BorderedButton(ui.editorHost);
        m_colorButton->setObjectName(QStringLiteral("colorSwatch"));
        m_colorButton->setFixedSize(44, 24);
        ui.editorLayout->addWidget(m_colorButton);
        ui.editorLayout->addStretch();
        refreshColor();

        connect(m_colorButton, &animatedwidgets::BorderedButton::clicked, this, [this] {
            emit colorRequested(m_property.value.value<QColor>());
        });
    } else if (m_property.type == animatedwidgets::styleeditor::StylePropertyType::Icon) {
        m_iconButton = new animatedwidgets::BorderedButton(ui.editorHost);
        m_iconButton->setObjectName(QStringLiteral("iconResourceButton"));
        m_iconButton->setFixedHeight(24);
        m_iconButton->setIconSize(QSize(16, 16));
        m_iconButton->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        ui.editorLayout->addWidget(m_iconButton);
        setIconPreview(m_property.value.toString());
        connect(m_iconButton, &animatedwidgets::BorderedButton::clicked, this, [this] {
            emit iconRequested(m_property.value.toString());
        });
    } else {
        QWidget* editor = StylePropertyEditorUtils::createEditor(m_property, ui.editorHost, [this](const QVariant& value) {
            m_property.value = value;
            emit valueEdited(value);
        });
        const int editorHeight = m_property.type == animatedwidgets::styleeditor::StylePropertyType::Alignment ? editor->sizeHint().height() : 24;
        editor->setFixedHeight(editorHeight);
        ui.editorLayout->addWidget(editor);
        if (m_property.type == animatedwidgets::styleeditor::StylePropertyType::Boolean)
            ui.editorLayout->addStretch();
    }

    StyleThemeManager::prepareWidget(this);
    ui.nameLabel->installEventFilter(this);
    updateNameLayout();
}

bool StylePropertyRow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == ui.nameLabel && (event->type() == QEvent::Resize || event->type() == QEvent::FontChange))
        QMetaObject::invokeMethod(this, &StylePropertyRow::updateNameLayout, Qt::QueuedConnection);

    return QWidget::eventFilter(watched, event);
}

void StylePropertyRow::updateNameLayout() {
    const QString name = ui.nameLabel->accessibleName().simplified();
    const QFont font = ui.nameLabel->font();
    const QFontMetrics metrics(font);
    const int width = ui.nameLabel->contentsRect().width();
    QString displayName = name;
    if (width > 0 && metrics.horizontalAdvance(name) > width) {
        QTextLayout layout(name, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        layout.beginLayout();
        QTextLine firstLine = layout.createLine();
        firstLine.setLineWidth(width);
        layout.endLayout();

        const int firstLength = firstLine.textLength();
        const QString remaining = name.mid(firstLength).trimmed();
        if (!remaining.isEmpty())
            displayName = name.left(firstLength).trimmed() + QLatin1Char('\n') + metrics.elidedText(remaining, Qt::ElideRight, width);
    }

    if (ui.nameLabel->text() != displayName)
        ui.nameLabel->setText(displayName);
    emit rowHeightChanged(sizeHint().height());
}

void StylePropertyRow::setIconReference(const QString& reference, const QString& previewPath) {
    if (!isEnabled())
        return;
    m_property.value = reference;
    setIconPreview(previewPath);
    emit valueEdited(reference);
}

void StylePropertyRow::setIconPreview(const QString& previewPath) {
    if (!m_iconButton)
        return;
    const QString reference = m_property.value.toString();
    m_iconButton->setIcon(QIcon(previewPath));
    m_iconButton->setText(reference.isEmpty() ? QStringLiteral("Choose...") : QFileInfo(reference).fileName());
    m_iconButton->setToolTip(reference.isEmpty() ? QStringLiteral("Choose an icon from project resources") : reference);
}

void StylePropertyRow::setColor(const QColor& color) {
    if (!isEnabled())
        return;

    m_property.value = color;
    refreshColor();
    emit valueEdited(color);
}

void StylePropertyRow::setAutomaticColorBackground(const QColor& color) {
    m_automaticColorBackground = color;
    if (m_colorButton)
        refreshColor();
}

void StylePropertyRow::refreshColor() {
    const QColor color = m_property.value.value<QColor>();
    const QColor displayColor = color.isValid() ? color : m_automaticColorBackground;
    m_colorButton->setBackgroundNormal(displayColor);
    m_colorButton->setBackgroundHover(displayColor);
    m_colorButton->setBackgroundPressed(displayColor);
    m_colorButton->setText(color.isValid() ? QString() : QStringLiteral("Auto"));
    const QString description = color.isValid() ? color.name(QColor::HexArgb) : QStringLiteral("Automatic derived color");
    m_colorButton->setToolTip(description);
    m_colorButton->setAccessibleName(ui.nameLabel->accessibleName() + QStringLiteral(": ") + description);
}

void StylePropertyRow::on_resetButton_clicked() {
    emit resetRequested();
}

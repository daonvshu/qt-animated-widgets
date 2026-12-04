#include "stylepropertyrow.h"

#include "../utils/stylepropertyeditorutils.h"
#include "../themes/stylethememanager.h"

#include <QEvent>
#include <QFileInfo>
#include <QSignalBlocker>

#include <utility>

StylePropertyRow::StylePropertyRow(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent)
    : QWidget(parent)
    , m_property(property)
{
    createLayout();
}

void StylePropertyRow::createLayout() {
    ui.setupUi(this);
    const QString name = m_property.label.isEmpty() ? m_property.name : m_property.label;
    ui.nameLabel->setText(name);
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
        auto editor = StylePropertyEditorUtils::createEditor(m_property, ui.editorHost, [this](const QVariant& value) {
            m_property.value = value;
            emit valueEdited(value);
        });
        const int editorHeight = m_property.type == animatedwidgets::styleeditor::StylePropertyType::Alignment ? editor.widget->sizeHint().height() : 24;
        editor.widget->setFixedHeight(editorHeight);
        ui.editorLayout->addWidget(editor.widget);
        m_setEditorValue = std::move(editor.setValue);
        if (m_property.type == animatedwidgets::styleeditor::StylePropertyType::Boolean)
            ui.editorLayout->addStretch();
    }

    StyleThemeManager::prepareWidget(this);
    ui.nameLabel->installEventFilter(this);
}

bool StylePropertyRow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == ui.nameLabel && (event->type() == QEvent::Resize || event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange))
        scheduleRowHeightUpdate();

    return QWidget::eventFilter(watched, event);
}

void StylePropertyRow::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    scheduleRowHeightUpdate();
}

void StylePropertyRow::scheduleRowHeightUpdate() {
    QMetaObject::invokeMethod(this, [this] {
        if (!isVisible() || width() <= 0 || ui.nameLabel->width() <= 0)
            return;
        emit rowHeightChanged(rowHeight());
    }, Qt::QueuedConnection);
}

int StylePropertyRow::baseRowHeight() const {
    const auto margins = ui.rowLayout->contentsMargins();
    const int controlHeight = qMax(ui.editorHost->sizeHint().height(), ui.resetButton->minimumHeight());
    return qMax(ui.nameLabel->minimumSizeHint().height(), controlHeight) + margins.top() + margins.bottom();
}

int StylePropertyRow::rowHeight() const {
    const auto margins = ui.rowLayout->contentsMargins();
    const int labelHeight = ui.nameLabel->heightForWidth(ui.nameLabel->width());
    const int controlHeight = qMax(ui.editorHost->sizeHint().height(), ui.resetButton->minimumHeight());
    return qMax(labelHeight, controlHeight) + margins.top() + margins.bottom();
}

QSize StylePropertyRow::sizeHint() const {
    return QSize(QWidget::sizeHint().width(), baseRowHeight());
}

QSize StylePropertyRow::minimumSizeHint() const {
    return QSize(QWidget::minimumSizeHint().width(), baseRowHeight());
}

void StylePropertyRow::setValue(const QVariant& value, const QString& iconPreviewPath) {
    if (m_property.value == value)
        return;

    const QSignalBlocker blocker(this);
    if (m_setEditorValue)
        m_setEditorValue(value);
    m_property.value = value;
    if (m_colorButton)
        refreshColor();
    else if (m_iconButton)
        setIconPreview(iconPreviewPath);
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

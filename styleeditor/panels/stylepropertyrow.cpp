#include "stylepropertyrow.h"

#include "../themes/stylethememanager.h"
#include "../utils/stylepropertyeditorutils.h"

#include <QFileInfo>
#include <QtMath>

#include <utility>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

StylePropertyRow::StylePropertyRow(StylePropertyType type, QWidget* parent)
    : QWidget(parent)
    , m_type(type)
{
    createLayout();
}

void StylePropertyRow::createLayout() {
    ui.setupUi(this);
    QSizePolicy policy = sizePolicy();
    policy.setHeightForWidth(true);
    setSizePolicy(policy);

    if (m_type == StylePropertyType::Color) {
        m_colorButton = new animatedwidgets::BorderedButton(ui.editorHost);
        m_colorButton->setObjectName(QStringLiteral("colorSwatch"));
        m_colorButton->setFixedSize(44, 24);
        ui.editorLayout->addWidget(m_colorButton);
        ui.editorLayout->addStretch();

        connect(m_colorButton, &animatedwidgets::BorderedButton::clicked, this, [this] {
            if (!m_binding && !m_propertyName.isEmpty())
                emit colorRequested(m_propertyName, m_property.value.value<QColor>());
        });
    } else if (m_type == StylePropertyType::Icon) {
        m_iconButton = new animatedwidgets::BorderedButton(ui.editorHost);
        m_iconButton->setObjectName(QStringLiteral("iconResourceButton"));
        m_iconButton->setFixedHeight(24);
        m_iconButton->setIconSize(QSize(16, 16));
        m_iconButton->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        ui.editorLayout->addWidget(m_iconButton);

        connect(m_iconButton, &animatedwidgets::BorderedButton::clicked, this, [this] {
            if (!m_binding && !m_propertyName.isEmpty())
                emit iconRequested(m_propertyName, m_property.value.toString());
        });
    } else {
        auto editor = StylePropertyEditorUtils::createEditor(m_type, ui.editorHost, [this](const QVariant& value) {
            if (m_binding || m_propertyName.isEmpty())
                return;
            m_property.value = value;
            emit valueEdited(m_propertyName, value);
        });
        const int editorHeight = m_type == StylePropertyType::Alignment ? editor.widget->sizeHint().height() : 24;
        editor.widget->setFixedHeight(editorHeight);
        ui.editorLayout->addWidget(editor.widget);
        m_bindEditor = std::move(editor.bind);
        if (m_type == StylePropertyType::Boolean)
            ui.editorLayout->addStretch();
    }

    StyleThemeManager::prepareWidget(this);
}

void StylePropertyRow::bind(const StyleProperty& property, const QString& iconPreviewPath, bool enabled) {
    const bool switchedProperty = m_propertyName != property.name;
    m_binding = true;
    m_property = property;
    m_propertyName = property.name;

    const QString name = property.label.isEmpty() ? property.name : property.label;
    ui.nameLabel->setText(name);
    ui.nameLabel->setToolTip(property.description.isEmpty() ? name : name + QLatin1Char('\n') + property.description);
    setToolTip(property.description);
    setEnabled(enabled);

    if (m_colorButton)
        refreshColor(switchedProperty);
    else if (m_iconButton)
        setIconPreview(iconPreviewPath);
    else if (m_bindEditor)
        m_bindEditor(property, switchedProperty);

    m_binding = false;
}

void StylePropertyRow::unbind() {
    m_binding = true;
    m_propertyName.clear();
    m_property = {};
    if (QWidget* focused = focusWidget())
        focused->clearFocus();
    ui.nameLabel->setText(QString());
    ui.nameLabel->setToolTip(QString());
    setToolTip(QString());
    if (m_iconButton) {
        m_iconButton->setIcon(QIcon());
        m_iconButton->setText(QString());
        m_iconButton->setToolTip(QString());
    }
    m_binding = false;
}

bool StylePropertyRow::hasHeightForWidth() const {
    return true;
}

int StylePropertyRow::labelWidthForRowWidth(int rowWidth) const {
    const auto margins = ui.rowLayout->contentsMargins();
    const int spacing = qMax(0, ui.rowLayout->spacing());
    const int resetWidth = ui.resetButton->minimumWidth();
    const int available = rowWidth - margins.left() - margins.right() - 2 * spacing - resetWidth;
    const int minLabel = ui.nameLabel->minimumWidth();
    const int minEditor = ui.editorHost->minimumWidth();
    if (available <= minLabel + minEditor)
        return minLabel;

    const int labelStretch = ui.rowLayout->stretch(0);
    const int editorStretch = ui.rowLayout->stretch(1);
    const int totalStretch = qMax(1, labelStretch + editorStretch);
    const int editorWidth = qMax(minEditor, qRound(static_cast<double>(available) * editorStretch / totalStretch));
    return qMax(minLabel, available - editorWidth);
}

int StylePropertyRow::baseRowHeight() const {
    const auto margins = ui.rowLayout->contentsMargins();
    const int controlHeight = qMax(ui.editorHost->sizeHint().height(), ui.resetButton->minimumHeight());
    return qMax(ui.nameLabel->minimumSizeHint().height(), controlHeight) + margins.top() + margins.bottom();
}

int StylePropertyRow::heightForWidth(int width) const {
    const auto margins = ui.rowLayout->contentsMargins();
    const int labelWidth = width > 0 ? labelWidthForRowWidth(width) : ui.nameLabel->width();
    const int labelHeight = ui.nameLabel->heightForWidth(labelWidth);
    const int controlHeight = qMax(ui.editorHost->sizeHint().height(), ui.resetButton->minimumHeight());
    return qMax(labelHeight, controlHeight) + margins.top() + margins.bottom();
}

QSize StylePropertyRow::sizeHint() const {
    const int preferredWidth = QWidget::sizeHint().width();
    const int height = width() > 0 ? heightForWidth(width()) : baseRowHeight();
    return QSize(preferredWidth, height);
}

QSize StylePropertyRow::minimumSizeHint() const {
    return QSize(QWidget::minimumSizeHint().width(), baseRowHeight());
}

void StylePropertyRow::setAutomaticColorBackground(const QColor& color) {
    m_automaticColorBackground = color;
    if (m_colorButton && !m_propertyName.isEmpty())
        refreshColor();
}

void StylePropertyRow::setIconPreview(const QString& previewPath) {
    if (!m_iconButton)
        return;
    const QString reference = m_property.value.toString();
    m_iconButton->setIcon(QIcon(previewPath));
    m_iconButton->setText(reference.isEmpty() ? QStringLiteral("Choose...") : QFileInfo(reference).fileName());
    m_iconButton->setToolTip(reference.isEmpty() ? QStringLiteral("Choose an icon from project resources") : reference);
}

void StylePropertyRow::refreshColor(bool immediate) {
    const QColor color = m_property.value.value<QColor>();
    const QColor displayColor = color.isValid() ? color : m_automaticColorBackground;
    const int duration = m_colorButton->animationDuration();
    if (immediate && duration > 0)
        m_colorButton->setAnimationDuration(0);
    m_colorButton->setBackgroundNormal(displayColor);
    m_colorButton->setBackgroundHover(displayColor);
    m_colorButton->setBackgroundPressed(displayColor);
    if (immediate && duration > 0)
        m_colorButton->setAnimationDuration(duration);
    m_colorButton->setText(color.isValid() ? QString() : QStringLiteral("Auto"));
    const QString description = color.isValid() ? color.name(QColor::HexArgb) : QStringLiteral("Automatic derived color");
    m_colorButton->setToolTip(description);
    m_colorButton->setAccessibleName(ui.nameLabel->accessibleName() + QStringLiteral(": ") + description);
}

void StylePropertyRow::on_resetButton_clicked() {
    if (!m_binding && !m_propertyName.isEmpty())
        emit resetRequested(m_propertyName);
}

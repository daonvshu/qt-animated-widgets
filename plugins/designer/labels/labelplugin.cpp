#include "labelplugin.h"

#include "../designerwidgets.h"

#include <QPainter>

LabelPlugin::LabelPlugin(bool clickable, QObject* parent)
    : QObject(parent)
    , m_clickable(clickable)
{
}

bool LabelPlugin::isContainer() const {
    return false;
}

bool LabelPlugin::isInitialized() const {
    return m_initialized;
}

QIcon LabelPlugin::icon() const {
    QPixmap pixmap(48, 32);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor color(m_clickable ? QStringLiteral("#3478f6") : QStringLiteral("#64748b"));
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(2, 4, 8, 8), 2, 2);

    painter.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(13, 6), QPointF(22, 6));
    painter.drawLine(QPointF(13, 10), QPointF(m_clickable ? 22 : 19, 10));
    painter.end();
    return QIcon(pixmap);
}

QString LabelPlugin::domXml() const {
    const QString objectName = m_clickable ? QStringLiteral("clickableIconLabel") : QStringLiteral("iconLabel");
    const QString text = m_clickable ? QStringLiteral("Clickable label") : QStringLiteral("Icon label");
    return QStringLiteral("<widget class=\"%1\" name=\"%2\"><property name=\"text\"><string>%3</string></property></widget>")
            .arg(name(), objectName, text);
}

QString LabelPlugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString LabelPlugin::includeFile() const {
    return m_clickable ? QStringLiteral("animatedwidgets/labels/clickableiconlabel.h") : QStringLiteral("animatedwidgets/labels/iconlabel.h");
}

QString LabelPlugin::name() const {
    return m_clickable ? QStringLiteral("aw::ClickableIconLabel") : QStringLiteral("aw::IconLabel");
}

QString LabelPlugin::toolTip() const {
    return QString();
}

QString LabelPlugin::whatsThis() const {
    return QString();
}

QWidget* LabelPlugin::createWidget(QWidget* parent) {
    if (m_clickable)
        return new aw::ClickableIconLabel(parent);
    return new aw::IconLabel(parent);
}

void LabelPlugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

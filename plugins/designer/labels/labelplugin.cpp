#include "labelplugin.h"

#include "../designerwidgets.h"

#include <QPainter>

LabelPlugin::LabelPlugin(Kind kind, QObject* parent)
    : QObject(parent)
    , m_kind(kind)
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
    const bool clickable = m_kind == Kind::ClickableIcon;
    const QColor color(clickable ? QStringLiteral("#3478f6") : QStringLiteral("#64748b"));
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    if (m_kind != Kind::Multiline)
        painter.drawRoundedRect(QRectF(2, 4, 8, 8), 2, 2);

    painter.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
    const qreal left = m_kind == Kind::Multiline ? 3 : 13;
    painter.drawLine(QPointF(left, 6), QPointF(22, 6));
    painter.drawLine(QPointF(left, 10), QPointF(clickable ? 22 : 19, 10));
    painter.end();
    return QIcon(pixmap);
}

QString LabelPlugin::domXml() const {
    QString objectName = QStringLiteral("iconLabel");
    QString text = QStringLiteral("Icon label");
    if (m_kind == Kind::ClickableIcon) {
        objectName = QStringLiteral("clickableIconLabel");
        text = QStringLiteral("Clickable label");
    } else if (m_kind == Kind::Multiline) {
        objectName = QStringLiteral("multilineLabel");
        text = QStringLiteral("Multiline label");
    }
    return QStringLiteral("<widget class=\"%1\" name=\"%2\"><property name=\"text\"><string>%3</string></property></widget>")
            .arg(name(), objectName, text);
}

QString LabelPlugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString LabelPlugin::includeFile() const {
    if (m_kind == Kind::Multiline)
        return QStringLiteral("animatedwidgets/labels/multilinelabel.h");
    return m_kind == Kind::ClickableIcon ? QStringLiteral("animatedwidgets/labels/clickableiconlabel.h") : QStringLiteral("animatedwidgets/labels/iconlabel.h");
}

QString LabelPlugin::name() const {
    if (m_kind == Kind::Multiline)
        return QStringLiteral("aw::MultilineLabel");
    return m_kind == Kind::ClickableIcon ? QStringLiteral("aw::ClickableIconLabel") : QStringLiteral("aw::IconLabel");
}

QString LabelPlugin::toolTip() const {
    return QString();
}

QString LabelPlugin::whatsThis() const {
    return QString();
}

QWidget* LabelPlugin::createWidget(QWidget* parent) {
    if (m_kind == Kind::Multiline)
        return new aw::MultilineLabel(parent);
    if (m_kind == Kind::ClickableIcon)
        return new aw::ClickableIconLabel(parent);
    return new aw::IconLabel(parent);
}

void LabelPlugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

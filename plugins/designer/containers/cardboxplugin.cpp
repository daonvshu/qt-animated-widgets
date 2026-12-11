#include "cardboxplugin.h"

#include "../designerwidgets.h"

#include <QPainter>

CardBoxPlugin::CardBoxPlugin(QObject* parent)
    : QObject(parent)
{
}

bool CardBoxPlugin::isContainer() const {
    return true;
}

bool CardBoxPlugin::isInitialized() const {
    return m_initialized;
}

QIcon CardBoxPlugin::icon() const {
    QPixmap pixmap(48, 32);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(15, 23, 42, 48));
    painter.drawRoundedRect(QRectF(4, 5, 17, 10), 3, 3);
    painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 1.2));
    painter.setBrush(QColor(255, 255, 255, 210));
    painter.drawRoundedRect(QRectF(3, 3, 17, 10), 3, 3);
    return QIcon(pixmap);
}

QString CardBoxPlugin::domXml() const {
    return QStringLiteral(
        "<widget class=\"aw::CardBox\" name=\"cardBox\">"
        "<property name=\"geometry\"><rect><x>0</x><y>0</y><width>260</width><height>160</height></rect></property>"
        "</widget>");
}

QString CardBoxPlugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString CardBoxPlugin::includeFile() const {
    return QStringLiteral("animatedwidgets/containers/cardbox.h");
}

QString CardBoxPlugin::name() const {
    return QStringLiteral("aw::CardBox");
}

QString CardBoxPlugin::toolTip() const {
    return QString();
}

QString CardBoxPlugin::whatsThis() const {
    return QString();
}

QWidget* CardBoxPlugin::createWidget(QWidget* parent) {
    return new aw::CardBox(parent);
}

void CardBoxPlugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

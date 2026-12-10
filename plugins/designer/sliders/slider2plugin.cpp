#include "slider2plugin.h"

#include "../designerwidgets.h"

#include <QPainter>

Slider2Plugin::Slider2Plugin(QObject* parent)
    : QObject(parent)
{
}

bool Slider2Plugin::isContainer() const {
    return false;
}

bool Slider2Plugin::isInitialized() const {
    return m_initialized;
}

QIcon Slider2Plugin::icon() const {
    QPixmap pixmap(48, 32);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#cbd5e1")), 2));
    painter.drawLine(QPointF(2, 8), QPointF(22, 8));
    painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 2));
    painter.drawLine(QPointF(2, 8), QPointF(15, 8));
    painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 1.5));
    painter.setBrush(Qt::white);
    painter.drawEllipse(QRectF(11.5, 4.5, 7, 7));
    return QIcon(pixmap);
}

QString Slider2Plugin::domXml() const {
    return QStringLiteral("<widget class=\"aw::Slider2\" name=\"slider2\">"
                          "<property name=\"orientation\"><enum>Qt::Horizontal</enum></property>"
                          "<property name=\"value\"><number>35</number></property>"
                          "</widget>");
}

QString Slider2Plugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString Slider2Plugin::includeFile() const {
    return QStringLiteral("animatedwidgets/sliders/slider2.h");
}

QString Slider2Plugin::name() const {
    return QStringLiteral("aw::Slider2");
}

QString Slider2Plugin::toolTip() const {
    return QString();
}

QString Slider2Plugin::whatsThis() const {
    return QString();
}

QWidget* Slider2Plugin::createWidget(QWidget* parent) {
    return new aw::Slider2(parent);
}

void Slider2Plugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

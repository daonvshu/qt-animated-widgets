#include "rangesliderplugin.h"

#include "../designerwidgets.h"

#include <QPainter>

RangeSliderPlugin::RangeSliderPlugin(QObject* parent)
    : QObject(parent)
{
}

bool RangeSliderPlugin::isContainer() const {
    return false;
}

bool RangeSliderPlugin::isInitialized() const {
    return m_initialized;
}

QIcon RangeSliderPlugin::icon() const {
    QPixmap pixmap(48, 32);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#cbd5e1")), 2));
    painter.drawLine(QPointF(2, 8), QPointF(22, 8));
    painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 2));
    painter.drawLine(QPointF(7, 8), QPointF(17, 8));
    painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 1.5));
    painter.setBrush(Qt::white);
    painter.drawEllipse(QRectF(4, 4, 7, 7));
    painter.drawEllipse(QRectF(13, 4, 7, 7));
    return QIcon(pixmap);
}

QString RangeSliderPlugin::domXml() const {
    return QStringLiteral("<widget class=\"aw::RangeSlider\" name=\"rangeSlider\">"
                          "<property name=\"orientation\"><enum>Qt::Horizontal</enum></property>"
                          "<property name=\"minimum\"><number>0</number></property>"
                          "<property name=\"maximum\"><number>100</number></property>"
                          "</widget>");
}

QString RangeSliderPlugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString RangeSliderPlugin::includeFile() const {
    return QStringLiteral("animatedwidgets/sliders/rangeslider.h");
}

QString RangeSliderPlugin::name() const {
    return QStringLiteral("aw::RangeSlider");
}

QString RangeSliderPlugin::toolTip() const {
    return QString();
}

QString RangeSliderPlugin::whatsThis() const {
    return QString();
}

QWidget* RangeSliderPlugin::createWidget(QWidget* parent) {
    return new aw::RangeSlider(parent);
}

void RangeSliderPlugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

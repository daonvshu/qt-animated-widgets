#include "progressbar2plugin.h"

#include "../designerwidgets.h"

#include <QLinearGradient>
#include <QPainter>

ProgressBar2Plugin::ProgressBar2Plugin(QObject* parent)
    : QObject(parent)
{
}

bool ProgressBar2Plugin::isContainer() const {
    return false;
}

bool ProgressBar2Plugin::isInitialized() const {
    return m_initialized;
}

QIcon ProgressBar2Plugin::icon() const {
    QPixmap pixmap(48, 32);
    pixmap.setDevicePixelRatio(2);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#e5e7eb")));
    painter.drawRoundedRect(QRectF(1, 5, 22, 6), 3, 3);
    QLinearGradient grad(1, 8, 17, 8);
    grad.setColorAt(0.0, QColor(QStringLiteral("#3478f6")));
    grad.setColorAt(1.0, QColor(QStringLiteral("#60a5fa")));
    painter.setBrush(grad);
    painter.drawRoundedRect(QRectF(1, 5, 16, 6), 3, 3);
    return QIcon(pixmap);
}

QString ProgressBar2Plugin::domXml() const {
    return QStringLiteral("<widget class=\"aw::ProgressBar2\" name=\"progressBar2\">"
                          "<property name=\"value\"><number>65</number></property>"
                          "</widget>");
}

QString ProgressBar2Plugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString ProgressBar2Plugin::includeFile() const {
    return QStringLiteral("animatedwidgets/progressbars/progressbar2.h");
}

QString ProgressBar2Plugin::name() const {
    return QStringLiteral("aw::ProgressBar2");
}

QString ProgressBar2Plugin::toolTip() const {
    return QString();
}

QString ProgressBar2Plugin::whatsThis() const {
    return QString();
}

QWidget* ProgressBar2Plugin::createWidget(QWidget* parent) {
    return new aw::ProgressBar2(parent);
}

void ProgressBar2Plugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

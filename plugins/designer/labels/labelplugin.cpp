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
    if (m_kind == Kind::Tag) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(QStringLiteral("#e3f3ff")));
        painter.drawRoundedRect(QRectF(1, 3, 22, 10), 2, 2);
        painter.setPen(QPen(QColor(QStringLiteral("#3478f6")), 1.2));
        painter.drawLine(QPointF(4, 8), QPointF(12, 8));
        painter.drawLine(QPointF(16, 6), QPointF(20, 10));
        painter.drawLine(QPointF(20, 6), QPointF(16, 10));
        painter.end();
        return QIcon(pixmap);
    }

    const bool clickable = m_kind == Kind::ClickableIcon;
    const QColor color(clickable ? QStringLiteral("#3478f6") : QStringLiteral("#64748b"));
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    if (m_kind == Kind::Icon || clickable)
        painter.drawRoundedRect(QRectF(2, 4, 8, 8), 2, 2);

    painter.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
    if (m_kind == Kind::Marquee) {
        painter.drawLine(QPointF(3, 8), QPointF(21, 8));
        painter.drawLine(QPointF(3, 8), QPointF(7, 4));
        painter.drawLine(QPointF(3, 8), QPointF(7, 12));
    } else {
        const qreal left = m_kind == Kind::Multiline ? 3 : 13;
        painter.drawLine(QPointF(left, 6), QPointF(22, 6));
        painter.drawLine(QPointF(left, 10), QPointF(clickable ? 22 : 19, 10));
    }
    painter.end();
    return QIcon(pixmap);
}

QString LabelPlugin::domXml() const {
    if (m_kind == Kind::Tag) {
        return QStringLiteral("<widget class=\"aw::TagWidget\" name=\"tagWidget\">"
                              "<property name=\"text\"><string>Tag</string></property></widget>");
    }

    QString objectName = QStringLiteral("iconLabel");
    QString text = QStringLiteral("Icon label");
    if (m_kind == Kind::ClickableIcon) {
        objectName = QStringLiteral("clickableIconLabel");
        text = QStringLiteral("Clickable label");
    } else if (m_kind == Kind::Multiline) {
        objectName = QStringLiteral("multilineLabel");
        text = QStringLiteral("Multiline label");
    } else if (m_kind == Kind::Marquee) {
        objectName = QStringLiteral("marqueeLabel");
        text = QStringLiteral("Scrolling label");
    }
    return QStringLiteral("<ui language=\"c++\"><widget class=\"%1\" name=\"%2\">"
                          "<property name=\"text\"><string>%3</string></property></widget>"
                          "<customwidgets><customwidget><class>%1</class><extends>QAbstractButton</extends>"
                          "</customwidget></customwidgets></ui>")
            .arg(name(), objectName, text);
}

QString LabelPlugin::group() const {
    return QStringLiteral("animated-widgets");
}

QString LabelPlugin::includeFile() const {
    if (m_kind == Kind::Tag)
        return QStringLiteral("animatedwidgets/labels/tagwidget.h");
    if (m_kind == Kind::Marquee)
        return QStringLiteral("animatedwidgets/labels/marqueelabel.h");
    if (m_kind == Kind::Multiline)
        return QStringLiteral("animatedwidgets/labels/multilinelabel.h");
    return m_kind == Kind::ClickableIcon ? QStringLiteral("animatedwidgets/labels/clickableiconlabel.h") : QStringLiteral("animatedwidgets/labels/iconlabel.h");
}

QString LabelPlugin::name() const {
    if (m_kind == Kind::Tag)
        return QStringLiteral("aw::TagWidget");
    if (m_kind == Kind::Marquee)
        return QStringLiteral("aw::MarqueeLabel");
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
    if (m_kind == Kind::Tag)
        return new aw::TagWidget(parent);
    if (m_kind == Kind::Marquee)
        return new aw::MarqueeLabel(parent);
    if (m_kind == Kind::Multiline)
        return new aw::MultilineLabel(parent);
    if (m_kind == Kind::ClickableIcon)
        return new aw::ClickableIconLabel(parent);
    return new aw::IconLabel(parent);
}

void LabelPlugin::initialize(QDesignerFormEditorInterface*) {
    m_initialized = true;
}

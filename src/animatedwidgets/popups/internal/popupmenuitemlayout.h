#pragma once

#include <QFont>
#include <QRectF>
#include <QSize>
#include <QString>
#include <Qt>

namespace animatedwidgets {

struct PopupMenuItemSpec {
    QRectF rowRect;
    QFont font;
    QString text;
    QString shortcut;
    Qt::TextElideMode textElideMode = Qt::ElideRight;
    int contentPadding = 8;
    int itemSpacing = 2;
    bool hasNextItem = false;

    bool hasChildren = false;
    QSize submenuIconSize;
    int submenuIconSpacing = 4;

    bool showCheckIndicator = false;
    Qt::Alignment checkedIconAlignment = Qt::AlignLeft;
    QSize checkedIconSize;
    int checkedIconSpacing = 4;

    bool showItemIcon = false;
    QSize itemIconSize;
    int itemIconSpacing = 4;
};

struct PopupMenuItemGeometry {
    QRectF itemRect;
    QRectF submenuIconRect;
    QRectF checkIndicatorRect;
    QRectF itemIconRect;
    QRectF shortcutRect;
    QRectF textRect;
    QString displayText;
};

class PopupMenuItemLayout final {
public:
    static QRectF contentItemRect(const QRectF& rowRect, int itemSpacing, bool hasNextItem);
    static PopupMenuItemGeometry calculate(const PopupMenuItemSpec& spec);
    static QSize calculateSizeHint(const PopupMenuItemSpec& spec, const QSize& baseTextSize, int minimumHeight);
};

} // namespace animatedwidgets

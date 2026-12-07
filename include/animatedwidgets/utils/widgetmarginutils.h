#pragma once

#include <QFrame>
#include <QMargins>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QStyle>
#include <QStyleOptionFrame>
#include <QWidget>

namespace animatedwidgets {

class WidgetMarginUtils final {
public:
    static QMargins styleMargins(const QWidget& widget) {
        widget.ensurePolished();
        QStyleOptionFrame option;
        option.initFrom(&widget);
        option.rect = QRect(0, 0, 10000, 10000);
        option.frameShape = QFrame::NoFrame;

        // Qt's frame contents include the stylesheet's margin, border and padding.
        const QRect content = widget.style()->subElementRect(QStyle::SE_ShapedFrameContents, &option, &widget);
        return QMargins(qMax(0, content.left() - option.rect.left()),
                        qMax(0, content.top() - option.rect.top()),
                        qMax(0, option.rect.right() - content.right()),
                        qMax(0, option.rect.bottom() - content.bottom()));
    }

    static QMargins contentMargins(const QWidget& widget) {
        return widget.contentsMargins() + styleMargins(widget);
    }

    static QRect contentRect(const QWidget& widget) {
        return widget.rect().marginsRemoved(contentMargins(widget));
    }

    static QRectF contentRectF(const QWidget& widget) {
        return QRectF(contentRect(widget));
    }

    static QSize expandByMargins(const QSize& size, const QMargins& margins) {
        return size + QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    }
};

} // namespace animatedwidgets

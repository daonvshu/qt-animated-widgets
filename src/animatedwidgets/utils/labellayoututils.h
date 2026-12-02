#pragma once

#include <QFrame>
#include <QStyleOption>

namespace animatedwidgets {

class LabelLayoutUtils {
public:
    static QMargins textMargins(const QWidget& widget, int horizontalPadding, int verticalPadding) {
        widget.ensurePolished();
        QStyleOptionFrame option;
        option.initFrom(&widget);
        option.frameShape = QFrame::NoFrame;

        // Qt's frame contents include the stylesheet's margin, border and padding.
        const QRect content = widget.style()->subElementRect(QStyle::SE_ShapedFrameContents, &option, &widget);
        const QMargins styledMargins(content.left() - option.rect.left(), content.top() - option.rect.top(),
                                     option.rect.right() - content.right(), option.rect.bottom() - content.bottom());
        return widget.contentsMargins() + styledMargins + QMargins(horizontalPadding, verticalPadding, horizontalPadding, verticalPadding);
    }
};

} // namespace animatedwidgets

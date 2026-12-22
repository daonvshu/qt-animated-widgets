#include "switchespage.h"
#include "ui_switchespage.h"

#include "animatedwidgets/switches/switchrenderer.h"

#include <QIcon>

namespace {

class PillIndicatorSwitchRenderer final : public aw::SwitchRenderer {
public:
    void drawTrackBorder(const aw::SwitchPaintContext& ctx) const override {
        const QColor stroke = ctx.option.checked ? QColor(QStringLiteral("#1d4ed8")) : QColor(QStringLiteral("#94a3b8"));
        QPen pen(stroke, 1.5, Qt::DashLine);
        ctx.painter.strokePath(ctx.geometry.trackPath, pen);
    }

    void drawOverlay(const aw::SwitchPaintContext& ctx) const override {
        const QRectF track = ctx.geometry.trackRect;
        if (track.width() < 24 || track.height() < 12)
            return;

        const bool rtl = ctx.option.direction == Qt::RightToLeft;
        const qreal indicatorX = (ctx.option.checked != rtl)
            ? track.left() + track.height() * 0.42
            : track.right() - track.height() * 0.42;
        ctx.painter.setPen(Qt::NoPen);
        ctx.painter.setBrush(ctx.option.checked ? Qt::white : QColor(QStringLiteral("#64748b")));
        ctx.painter.drawEllipse(QPointF(indicatorX, track.center().y()), 2.5, 2.5);
    }
};

} // namespace

SwitchesPage::SwitchesPage(QWidget* parent)
    : QWidget(parent)
{
    Ui::SwitchesPage ui;
    ui.setupUi(this);
    ui.switchChecked->setHandleRadius(7);
    ui.switchChecked->setCheckedThumbColor(QColor(QStringLiteral("#e8f5e9")));
    ui.switchCustom->setHandleIcon(QIcon(QStringLiteral(":/animatedwidgets/gallery/switchhandle.svg")));
    ui.switchCustomRenderer->setSwitchRenderer(QSharedPointer<PillIndicatorSwitchRenderer>::create());
}

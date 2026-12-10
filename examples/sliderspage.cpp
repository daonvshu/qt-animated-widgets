#include "sliderspage.h"
#include "ui_sliderspage.h"

#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/sliders/slider2.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QFont>
#include <QIcon>
#include <QStringList>
#include <QVector>

namespace {

QVector<animatedwidgets::SliderMark> temperatureMarks() {
    animatedwidgets::SliderMark m0;
    m0.value = 0;
    m0.label = QStringLiteral("0°C");

    animatedwidgets::SliderMark m26;
    m26.value = 26;
    m26.label = QStringLiteral("26°C");

    animatedwidgets::SliderMark m37;
    m37.value = 37;
    m37.label = QStringLiteral("37°C");

    animatedwidgets::SliderMark m100;
    m100.value = 100;
    m100.label = QStringLiteral("100°C");
    m100.color = QColor(QStringLiteral("#ef4444"));
    m100.activeColor = QColor(QStringLiteral("#dc2626"));
    m100.labelColor = QColor(QStringLiteral("#ef4444"));
    m100.activeLabelColor = QColor(QStringLiteral("#dc2626"));
    m100.font.setBold(true);
    m100.hasCustomFont = true;

    return {m0, m26, m37, m100};
}

QString formatValues(const QVector<int>& values) {
    QStringList parts;
    parts.reserve(values.size());
    for (int value : values)
        parts.append(QString::number(value));
    return QStringLiteral("[%1] (%2 handles)").arg(parts.join(QStringLiteral(", "))).arg(values.size());
}

} // namespace

SlidersPage::SlidersPage(QWidget* parent)
    : QWidget(parent)
{
    Ui::SlidersPage ui;
    ui.setupUi(this);

    animatedwidgets::ScrollBar::installOn(*ui.slidersScrollArea);
    animatedwidgets::SmoothScrolling::install(ui.slidersScrollArea);

    const QVector<QSlider*> syncedSliders = {
        ui.sliderNative, ui.sliderHorizontal, ui.sliderReverse, ui.sliderVertical, ui.sliderDisabled
    };
    const QVector<animatedwidgets::Slider2*> allSliders2 = {
        ui.sliderHorizontal, ui.sliderReverse, ui.sliderDots, ui.sliderMarks, ui.sliderMarksOnly,
        ui.sliderStartPoint, ui.sliderTooltip, ui.sliderIcons, ui.sliderCustomStyle, ui.sliderDisabled, ui.sliderVertical
    };
    const QVector<animatedwidgets::RangeSlider*> allRanges = {
        ui.rangeDual, ui.rangeMulti, ui.rangeDraggable, ui.rangeDisabledHandle, ui.rangeEditable, ui.rangeVertical
    };

    // 2. Reverse axis
    ui.sliderReverse->setReverse(true);

    // 4. Step dots
    ui.sliderDots->setShowDots(true);

    // 5. Marks with custom labels and colors
    const auto marks = temperatureMarks();
    ui.sliderMarks->setMarks(marks);
    ui.sliderVertical->setMarks(marks);

    // 6. Snap to marks only
    ui.sliderMarksOnly->setMarks(marks);
    ui.sliderMarksOnly->setSnapToMarksOnly(true);

    // 7. Custom start point
    ui.sliderStartPoint->setHasStartPoint(true);
    ui.sliderStartPoint->setStartPoint(0);
    ui.sliderStartPoint->setMarks({{-50, QStringLiteral("-50")}, {0, QStringLiteral("0")}, {50, QStringLiteral("+50")}});

    // 8. Custom tooltip formatter
    ui.sliderTooltip->setTooltipFormatter([](int value, int) {
        return QStringLiteral("%1%").arg(value);
    });

    // 9. Start and end icons with labels
    {
        auto style = ui.sliderIcons->sliderStyle();
        style.decoration.startIcon = QIcon(QStringLiteral(":/animatedwidgets/gallery/folder.svg"));
        style.decoration.endIcon = QIcon(QStringLiteral(":/animatedwidgets/gallery/bookmark.svg"));
        style.decoration.iconHint = true;
        style.decoration.minimumText = QStringLiteral("0");
        style.decoration.maximumText = QStringLiteral("100");
        ui.sliderIcons->setSliderStyle(style);
    }

    // 10. Dual-handle range slider
    ui.rangeDual->setValues({20, 75});

    // 11. Multi-handle range slider with swap crossing
    ui.rangeMulti->setValues({10, 35, 65, 90});
    ui.rangeMulti->setMinimumDistance(5);
    ui.rangeMulti->setCrossingBehavior(animatedwidgets::RangeSlider::CrossingBehavior::Swap);

    // 12. Draggable track range
    ui.rangeDraggable->setValues({25, 65});
    ui.rangeDraggable->setDraggableTrack(true);

    // 13. Disabled middle handle as fixed barrier
    ui.rangeDisabledHandle->setValues({15, 50, 85});
    ui.rangeDisabledHandle->setHandleEnabled(1, false);
    ui.rangeDisabledHandle->setMinimumDistance(5);
    ui.rangeDisabledHandle->setMarks({{50, QStringLiteral("Locked (50)")}});

    // 14. Editable dynamic handles
    ui.rangeEditable->setValues({20, 80});
    ui.rangeEditable->setEditable(true);
    ui.rangeEditable->setMinimumHandleCount(2);
    ui.rangeEditable->setMaximumHandleCount(6);
    ui.rangeEditable->setMinimumDistance(5);
    ui.rangeEditableStatus->setText(formatValues(ui.rangeEditable->values()));
    connect(ui.rangeEditable, &animatedwidgets::RangeSlider::valuesChanged, ui.rangeEditableStatus,
            [label = ui.rangeEditableStatus](const QVector<int>& values) {
                label->setText(formatValues(values));
            });

    // 15. Custom styled and animated slider
    {
        auto style = ui.sliderCustomStyle->sliderStyle();
        style.rail.normal = QColor(QStringLiteral("#e2e8f0"));
        style.rail.thickness = 8;
        style.rail.cornerRadius = 4;
        style.track.normal = QColor(QStringLiteral("#10b981"));
        style.track.hover = QColor(QStringLiteral("#059669"));
        style.track.pressed = QColor(QStringLiteral("#047857"));
        style.track.thickness = 8;
        style.track.cornerRadius = 4;
        style.handle.shape = animatedwidgets::SliderHandleShape::RoundedRect;
        style.handle.cornerRadius = 5;
        style.handle.normalSize = 18;
        style.handle.hoverSize = 20;
        style.handle.pressedSize = 20;
        style.handle.borderNormal = QColor(QStringLiteral("#10b981"));
        style.handle.borderHover = QColor(QStringLiteral("#059669"));
        style.handle.borderPressed = QColor(QStringLiteral("#047857"));
        style.handle.focusRingColor = QColor(16, 185, 129, 72);
        style.tooltip.background = QColor(QStringLiteral("#064e3b"));
        style.tooltip.cornerRadius = 8;
        ui.sliderCustomStyle->setSliderStyle(style);
        ui.sliderCustomStyle->setTooltipFormatter([](int value, int) {
            return QStringLiteral("Level %1").arg(value);
        });
    }

    // Vertical range slider
    ui.rangeVertical->setValues({25, 70});
    ui.rangeVertical->setDraggableTrack(true);
    ui.rangeVertical->setMarks(marks);

    // Interactive animation controls
    connect(ui.sliderTargetSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [syncedSliders](int value) {
        for (auto* slider : syncedSliders)
            slider->setValue(value);
    });
    connect(ui.sliderHorizontal, &QSlider::valueChanged, ui.sliderTargetSpin, &QSpinBox::setValue);
    connect(ui.sliderNative, &QSlider::valueChanged, ui.sliderTargetSpin, &QSpinBox::setValue);
    connect(ui.sliderAnimationCheck, &QCheckBox::toggled, this, [native = ui.sliderNative, allSliders2, allRanges](bool enabled) {
        native->setAnimationEnabled(enabled);
        for (auto* slider : allSliders2)
            slider->setAnimationEnabled(enabled);
        for (auto* range : allRanges)
            range->setAnimationEnabled(enabled);
    });
    connect(ui.sliderDurationSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [native = ui.sliderNative, allSliders2, allRanges](int duration) {
        native->setAnimationDuration(duration);
        for (auto* slider : allSliders2)
            slider->setAnimationDuration(duration);
        for (auto* range : allRanges)
            range->setAnimationDuration(duration);
    });
    connect(ui.sliderCurveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [native = ui.sliderNative, allSliders2, allRanges](int index) {
        const QEasingCurve::Type curves[] = {QEasingCurve::OutCubic, QEasingCurve::Linear, QEasingCurve::InOutCubic, QEasingCurve::OutQuart};
        if (index < 0 || index >= 4)
            return;
        native->setAnimationEasingCurve(curves[index]);
        for (auto* slider : allSliders2)
            slider->setAnimationEasingCurve(curves[index]);
        for (auto* range : allRanges)
            range->setAnimationEasingCurve(curves[index]);
    });
}

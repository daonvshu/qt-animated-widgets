#include "progresspage.h"
#include "ui_progresspage.h"

#include <QSignalBlocker>
#include <QVector>

ProgressPage::ProgressPage(QWidget* parent)
    : QWidget(parent)
{
    Ui::ProgressPage ui;
    ui.setupUi(this);

    ui.progress2Basic->setMotionEffect(animatedwidgets::ProgressBar2::MotionEffect::Shimmer);

    ui.progress2Gradient->setTextPlacement(animatedwidgets::ProgressBar2::TextPlacement::Inside);
    ui.progress2Gradient->setTrackThickness(22);
    ui.progress2Gradient->setFillNormal(QColor(QStringLiteral("#3478f6")));
    ui.progress2Gradient->setFillGradientEnd(QColor(QStringLiteral("#22d3ee")));

    ui.progress2Stripes->setTextPlacement(animatedwidgets::ProgressBar2::TextPlacement::InsideFollow);
    ui.progress2Stripes->setTrackThickness(20);
    ui.progress2Stripes->setMotionEffect(animatedwidgets::ProgressBar2::MotionEffect::Stripes);
    ui.progress2Stripes->setFillNormal(QColor(QStringLiteral("#6366f1")));

    ui.progress2Buffer->setSecondaryValueVisible(true);
    ui.progress2Buffer->setSecondaryValue(65.0);
    ui.progress2Buffer->setTrackThickness(12);

    ui.progress2Steps->setStepCount(8);
    ui.progress2Steps->setStepSpacing(5);
    ui.progress2Steps->setTrackThickness(10);
    ui.progress2Steps->setTrackCornerRadius(3);

    ui.progress2Success->setStatus(animatedwidgets::ProgressBar2::Status::Success);
    ui.progress2Success->setStatusIconVisible(true);

    ui.progress2Warning->setStatus(animatedwidgets::ProgressBar2::Status::Warning);
    ui.progress2Warning->setStatusIconVisible(true);

    ui.progress2Error->setStatus(animatedwidgets::ProgressBar2::Status::Error);
    ui.progress2Error->setStatusIconVisible(true);

    ui.progress2Busy->setFillNormal(QColor(QStringLiteral("#3478f6")));
    ui.progress2Busy->setFillGradientEnd(QColor(QStringLiteral("#818cf8")));

    const QVector<animatedwidgets::ProgressBar*> classicBars = {ui.progressStandard, ui.progressCount, ui.progressDisabled};
    const QVector<animatedwidgets::ProgressBar2*> customBars = {
        ui.progress2Basic, ui.progress2Gradient, ui.progress2Stripes, ui.progress2Buffer,
        ui.progress2Steps, ui.progress2Success, ui.progress2Warning, ui.progress2Error, ui.progress2Busy
    };

    connect(ui.progressValueSlider, &QSlider::valueChanged, this, [ui](int value) { ui.progressValueSpin->setValue(value); });
    connect(ui.progressValueSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [ui](double value) {
        const QSignalBlocker blocker(ui.progressValueSlider);
        ui.progressValueSlider->setValue(qRound(value));
        ui.progressStandard->setRealValue(value);
        ui.progressCount->setRealValue(value * 2.0);
        ui.progress2Basic->setRealValue(value);
        ui.progress2Gradient->setRealValue(value);
        ui.progress2Stripes->setRealValue(value);
        ui.progress2Buffer->setRealValue(value);
        ui.progress2Buffer->setSecondaryValue(qMin(100.0, value + 25.0));
        ui.progress2Steps->setRealValue(value);
    });
    connect(ui.progressAnimationCheck, &QCheckBox::toggled, this, [classicBars, customBars](bool enabled) {
        for (auto* bar : classicBars)
            bar->setAnimationEnabled(enabled);
        for (auto* bar : customBars)
            bar->setAnimationEnabled(enabled);
    });
    connect(ui.progressDurationSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [classicBars, customBars](int duration) {
        for (auto* bar : classicBars)
            bar->setAnimationDuration(duration);
        for (auto* bar : customBars)
            bar->setAnimationDuration(duration);
    });
    connect(ui.progressCurveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [classicBars, customBars](int index) {
        const QEasingCurve::Type curves[] = {QEasingCurve::OutCubic, QEasingCurve::Linear, QEasingCurve::InOutCubic, QEasingCurve::OutQuart};
        if (index < 0 || index >= 4)
            return;
        for (auto* bar : classicBars)
            bar->setAnimationEasingCurve(curves[index]);
        for (auto* bar : customBars)
            bar->setAnimationEasingCurve(curves[index]);
    });
}

#include "labelspage.h"
#include "ui_labelspage.h"

LabelsPage::LabelsPage(QWidget* parent)
    : QWidget(parent)
{
    Ui::LabelsPage ui;
    ui.setupUi(this);

    const auto showActivation = [status = ui.activationStatus](const QString& text) {
        status->setText(text);
    };
    connect(ui.statusLabel, &animatedwidgets::IconLabel::clicked, ui.activationStatus,
            [showActivation] { showActivation(tr("Project files activated.")); });
    connect(ui.clickableLabel, &animatedwidgets::ClickableIconLabel::clicked, ui.activationStatus,
            [showActivation] { showActivation(tr("Documentation activated.")); });
    connect(ui.multilineEndLabel, &animatedwidgets::MultilineLabel::clicked, ui.activationStatus,
            [showActivation] { showActivation(tr("Coastal trail activated.")); });
    connect(ui.marqueeLabel, &animatedwidgets::MarqueeLabel::clicked, ui.activationStatus,
            [showActivation] { showActivation(tr("Shuttle schedule activated.")); });
}

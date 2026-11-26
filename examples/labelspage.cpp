#include "labelspage.h"
#include "ui_labelspage.h"

LabelsPage::LabelsPage(QWidget* parent)
    : QWidget(parent)
{
    Ui::LabelsPage ui;
    ui.setupUi(this);

    connect(ui.clickableLabel, &animatedwidgets::ClickableIconLabel::clicked, ui.activationStatus, [status = ui.activationStatus] {
        status->setText(QObject::tr("Documentation activated."));
    });
}

#include "buttonspage.h"
#include "calendarspage.h"
#include "comboboxespage.h"
#include "glasspage.h"
#include "inputspage.h"
#include "labelspage.h"
#include "popupmenuspage.h"
#include "progresspage.h"
#include "selectionpage.h"
#include "sliderspage.h"
#include "switchespage.h"
#include "ui_gallery.h"

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QTabBar>

#ifdef Q_OS_WIN
#include <Windows.h>
#endif

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

#ifdef Q_OS_WIN
    NONCLIENTMETRICSW metrics{};
    metrics.cbSize = sizeof(metrics);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, metrics.cbSize, &metrics, 0)) {
        auto font = QApplication::font();
        font.setFamily(QString::fromWCharArray(metrics.lfMenuFont.lfFaceName));
        QApplication::setFont(font);
    }
#endif

    QWidget gallery;
    Ui::Gallery ui;
    ui.setupUi(&gallery);

    const auto addPage = [&ui](QWidget* page, const QString& title) {
        ui.stack->addWidget(page);
        ui.tabs->addTab(title);
    };
    addPage(new ButtonsPage(&gallery), QObject::tr("Buttons"));
    addPage(new LabelsPage(&gallery), QObject::tr("Labels"));
    addPage(new SelectionPage(&gallery), QObject::tr("Selection"));
    addPage(new SwitchesPage(&gallery), QObject::tr("Switches"));
    addPage(new ProgressPage(&gallery), QObject::tr("Progress"));
    addPage(new SlidersPage(&gallery), QObject::tr("Sliders"));
    addPage(new InputsPage(&gallery), QObject::tr("Inputs"));
    addPage(new ComboBoxesPage(&gallery), QObject::tr("Combo Boxes"));
    addPage(new CalendarsPage(&gallery), QObject::tr("Calendars"));
    addPage(new PopupMenusPage(&gallery), QObject::tr("Popup Menus"));
    addPage(new GlassPage(&gallery), QObject::tr("Glass & Cards"));

    const aw::ThemePtr lightTheme = aw::Theme::light();
    const aw::ThemePtr darkTheme = aw::Theme::dark();
    aw::ThemeBuilder brandBuilder = lightTheme->clone(QStringLiteral("brand-violet"));
    brandBuilder.tokens().accent = QColor(QStringLiteral("#7c3aed"));
    brandBuilder.tokens().accentHover = QColor(QStringLiteral("#6d28d9"));
    brandBuilder.tokens().accentPressed = QColor(QStringLiteral("#5b21b6"));
    brandBuilder.tokens().cornerRadius = 12;
    const aw::ThemePtr brandTheme = brandBuilder.build();

    ui.themeCombo->addItem(QObject::tr("Default"));
    ui.themeCombo->addItem(QObject::tr("Light"));
    ui.themeCombo->addItem(QObject::tr("Dark"));
    ui.themeCombo->addItem(QObject::tr("Violet Brand"));

    QObject::connect(ui.themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &gallery,
                     [lightTheme, darkTheme, brandTheme](int index) {
                         auto& manager = aw::ThemeManager::instance();
                         aw::ThemeCommitReport report;
                         switch (index) {
                             case 1:
                                 report = manager.setTheme(lightTheme);
                                 break;
                             case 2:
                                 report = manager.setTheme(darkTheme);
                                 break;
                             case 3:
                                 report = manager.setTheme(brandTheme);
                                 break;
                             default:
                                 report = manager.setTheme({});
                                 break;
                         }
                         if (report.partialFailure) {
                             for (const aw::ThemeCommitDiagnostic& diag : report.diagnostics) {
                                 qWarning("Gallery theme commit issue [%s %s]: %s",
                                          qPrintable(diag.selector), qPrintable(diag.field),
                                          qPrintable(diag.reason));
                             }
                         }
                     });

    QObject::connect(ui.tabs, &QTabBar::currentChanged, ui.stack, &QStackedWidget::setCurrentIndex);
    ui.stack->setCurrentIndex(ui.tabs->currentIndex());
    gallery.show();
    return app.exec();
}

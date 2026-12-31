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
#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepresets.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>
#include <QSignalBlocker>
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

    auto& themeManager = aw::ThemeManager::instance();
    themeManager.addTheme(aw::ThemePresets::light());
    themeManager.addTheme(aw::ThemePresets::dark());

    auto brand = aw::Theme::create(QStringLiteral("Violet Brand"), aw::ThemePresets::light());
    brand.setAccentColor(QColor(0x7c3aed)).setCornerRadius(12).setHoverIntensity(0.12);
    aw::FilledButtonStyle primary(QStringLiteral("primary"));
    primary.setBackgroundColor(QColor(0x5b21b6)).add(aw::SheenStyle().setDuration(900));
    primary.hover().setBackgroundColor(QColor(0x6d28d9));
    themeManager.addTheme(brand.add(primary));

    ui.themeCombo->addItem(QObject::tr("Default"), QString());
    for (const auto& name : themeManager.themeNames())
        ui.themeCombo->addItem(name, name);
    QObject::connect(ui.themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &gallery,
                     [combo = ui.themeCombo, &themeManager](int index) {
        const auto name = combo->itemData(index).toString();
        const auto report = name.isEmpty() ? themeManager.resetTheme() : themeManager.setTheme(name);
        if (!report.ok) {
            const QSignalBlocker blocker(combo);
            combo->setCurrentIndex(combo->findData(themeManager.currentThemeName()));
        }
        for (const auto& issue : report.diagnostics)
            qWarning().noquote() << issue.selector << issue.field << issue.reason;
    });
    QObject::connect(ui.importThemeButton, &QPushButton::clicked, &gallery, [&gallery, combo = ui.themeCombo, &themeManager] {
        const auto path = QFileDialog::getOpenFileName(&gallery, QObject::tr("Import theme"), {}, QObject::tr("Theme files (*.json)"));
        if (path.isEmpty())
            return;
        aw::ThemeLoadError error;
        const auto report = themeManager.loadTheme(path, &error);
        if (!report.ok) {
            QMessageBox::warning(&gallery, QObject::tr("Theme import failed"), error.message());
            return;
        }
        if (combo->findData(report.themeName) < 0)
            combo->addItem(report.themeName, report.themeName);
        combo->setCurrentIndex(combo->findData(report.themeName));
    });

    QObject::connect(ui.tabs, &QTabBar::currentChanged, ui.stack, &QStackedWidget::setCurrentIndex);
    ui.stack->setCurrentIndex(ui.tabs->currentIndex());
    gallery.show();
    return app.exec();
}

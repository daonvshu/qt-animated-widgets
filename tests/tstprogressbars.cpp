#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/progressbars/progressbar2.h"

#include <QApplication>
#include <QSignalSpy>
#include <QtTest>

using namespace animatedwidgets;

class ProgressBarsTest : public QObject {
    Q_OBJECT

private slots:
    void classicProgressBarQssDeferredUpdate();
    void progressBar2ValuesAndSignals();
    void progressBar2StatusAndFormatting();
    void progressBar2SizingAndLayoutModes();
    void progressBar2StyleSheetProperties();
};

void ProgressBarsTest::classicProgressBarQssDeferredUpdate() {
    QWidget container;
    auto* bar = new ProgressBar(&container);
    container.setStyleSheet(QStringLiteral(
        "animatedwidgets--ProgressBar {\n"
        "    qproperty-trackColor: #202636;\n"
        "    qproperty-progressColor: #5b67f1;\n"
        "    qproperty-border: #3b455e;\n"
        "    qproperty-textColor: #e7ecf5;\n"
        "    qproperty-borderWidth: 2;\n"
        "    qproperty-cornerRadius: 6;\n"
        "}\n"));

    bar->ensurePolished();
    QCoreApplication::processEvents();

    QCOMPARE(bar->trackColor(), QColor(QStringLiteral("#202636")));
    QCOMPARE(bar->progressColor(), QColor(QStringLiteral("#5b67f1")));
    QCOMPARE(bar->border(), QColor(QStringLiteral("#3b455e")));
    QCOMPARE(bar->textColor(), QColor(QStringLiteral("#e7ecf5")));
    QCOMPARE(bar->borderWidth(), 2);
    QCOMPARE(bar->cornerRadius(), 6);
    QVERIFY(bar->styleSheet().contains(QStringLiteral("animatedwidgets--ProgressBar")));
    QVERIFY(bar->styleSheet().contains(QStringLiteral("animatedwidgets--ProgressBar::chunk")));
    QVERIFY(bar->styleSheet().contains(QStringLiteral("#202636")));
    QVERIFY(bar->styleSheet().contains(QStringLiteral("#5b67f1")));
}

void ProgressBarsTest::progressBar2ValuesAndSignals() {
    ProgressBar2 bar;
    bar.setAnimationEnabled(false);
    bar.setRange(0, 200);

    QSignalSpy realSpy(&bar, &ProgressBar2::realValueChanged);
    QSignalSpy secSpy(&bar, &ProgressBar2::secondaryValueChanged);
    QSignalSpy statusSpy(&bar, &ProgressBar2::statusChanged);

    bar.setRealValue(125.4);
    QCOMPARE(bar.value(), 125);
    QCOMPARE(bar.realValue(), 125.4);
    QCOMPARE(realSpy.count(), 1);

    // Out-of-range values clamp cleanly.
    bar.setRealValue(999.0);
    QCOMPARE(bar.realValue(), 200.0);
    bar.setRealValue(-50.0);
    QCOMPARE(bar.realValue(), 0.0);

    // Secondary/buffer value clamps and emits signal.
    bar.setSecondaryValueVisible(true);
    bar.setSecondaryValue(150.5);
    QCOMPARE(bar.secondaryValue(), 150.5);
    QCOMPARE(secSpy.count(), 1);

    bar.setStatus(ProgressBar2::Status::Success);
    QCOMPARE(bar.status(), ProgressBar2::Status::Success);
    QCOMPARE(statusSpy.count(), 1);
}

void ProgressBarsTest::progressBar2StatusAndFormatting() {
    class ProbeProgressBar2 : public ProgressBar2 {
    public:
        using ProgressBar2::ProgressBar2;
        using ProgressBar2::formatDisplayText;
    };

    ProbeProgressBar2 bar;
    bar.setRange(0, 200);
    bar.setValueDecimals(1);
    bar.setFormat(QStringLiteral("%v/%m (%p%)"));
    QCOMPARE(bar.formatDisplayText(50.0), QStringLiteral("50.0/200 (25.0%)"));

    bar.setTextFormatter([](double value, double percent) {
        return QStringLiteral("%1 MB (%2%)").arg(qRound(value)).arg(qRound(percent));
    });
    QCOMPARE(bar.formatDisplayText(100.0), QStringLiteral("100 MB (50%)"));

    // Indeterminate range (min == max == 0) should not divide by zero.
    bar.setRange(0, 0);
    QCOMPARE(bar.formatDisplayText(0.0), QStringLiteral("0 MB (0%)"));
}

void ProgressBarsTest::progressBar2SizingAndLayoutModes() {
    ProgressBar2 bar;
    bar.setTrackThickness(8);
    bar.setTextPlacement(ProgressBar2::TextPlacement::Outside);
    const int outsideMinW = bar.minimumSizeHint().width();
    const int outsideH = bar.sizeHint().height();

    bar.setTextPlacement(ProgressBar2::TextPlacement::Inside);
    QVERIFY(bar.minimumSizeHint().width() < outsideMinW);
    QVERIFY(bar.sizeHint().height() >= outsideH);

    bar.setTextPlacement(ProgressBar2::TextPlacement::Outside);
    bar.setStatus(ProgressBar2::Status::Success);
    bar.setStatusIconVisible(true);
    QVERIFY(bar.minimumSizeHint().width() > outsideMinW);

    bar.setOrientation(Qt::Vertical);
    QVERIFY(bar.sizeHint().height() > bar.sizeHint().width());

    class InsetProgressBarRenderer final : public ProgressBarRenderer {
    public:
        QMarginsF contentInsets(const ProgressBarLayoutOption&) const override {
            return QMarginsF(6.0, 4.0, 6.0, 4.0);
        }
    };

    const auto defaultRenderer = bar.progressBarRenderer();
    const QSize beforeInsets = bar.sizeHint();
    const QSize beforeMinInsets = bar.minimumSizeHint();
    auto customRenderer = QSharedPointer<InsetProgressBarRenderer>::create();
    bar.setProgressBarRenderer(customRenderer);
    QCOMPARE(bar.progressBarRenderer(), customRenderer);
    QCOMPARE(bar.sizeHint(), beforeInsets + QSize(12, 8));
    QCOMPARE(bar.minimumSizeHint(), beforeMinInsets + QSize(12, 8));

    bar.resetProgressBarRenderer();
    QCOMPARE(bar.progressBarRenderer(), defaultRenderer);
    QCOMPARE(bar.sizeHint(), beforeInsets);
}

void ProgressBarsTest::progressBar2StyleSheetProperties() {
    QWidget container;
    auto* bar = new ProgressBar2(&container);

    container.setStyleSheet(QStringLiteral(
        "animatedwidgets--ProgressBar2 {\n"
        "    qproperty-stateAnimationDuration: 220;\n"
        "    qproperty-status: \"Warning\";\n"
        "    qproperty-statusIconVisible: true;\n"
        "    qproperty-textPlacement: \"InsideFollow\";\n"
        "    qproperty-motionEffect: \"Stripes\";\n"
        "    qproperty-stepCount: 6;\n"
        "    qproperty-stepSpacing: 5;\n"
        "    qproperty-trackNormal: #1e293b;\n"
        "    qproperty-trackThickness: 16;\n"
        "    qproperty-trackCornerRadius: 4;\n"
        "    qproperty-fillNormal: \"linear-gradient(90deg, #3b82f6 0%, #38bdf8 100%)\";\n"
        "    qproperty-fillWarning: #f97316;\n"
        "    qproperty-textInside: #f8fafc;\n"
        "    qproperty-textSpacing: 12;\n"
        "    qproperty-iconSize: 18px 18px;\n"
        "    qproperty-iconHint: true;\n"
        "    qproperty-motionStripeWidth: 18;\n"
        "    qproperty-motionIndeterminateSpan: 0.45;\n"
        "}\n"));

    bar->ensurePolished();

    const ProgressBarAppearance& style = bar->progressBarStyle();
    QCOMPARE(style.stateAnimationDuration, 220);
    QCOMPARE(bar->status(), ProgressBar2::Status::Warning);
    QCOMPARE(bar->isStatusIconVisible(), true);
    QCOMPARE(bar->textPlacement(), ProgressBar2::TextPlacement::InsideFollow);
    QCOMPARE(bar->motionEffect(), ProgressBar2::MotionEffect::Stripes);
    QCOMPARE(bar->stepCount(), 6);
    QCOMPARE(bar->stepSpacing(), 5);
    QCOMPARE(style.track.normal, QColor(QStringLiteral("#1e293b")));
    QCOMPARE(style.track.thickness, 16);
    QCOMPARE(style.track.cornerRadius, 4);
    QCOMPARE(style.fill.resolvedNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(style.fill.resolvedNormalFill().stops().size(), 2);
    QCOMPARE(style.fill.warning, QColor(QStringLiteral("#f97316")));
    QCOMPARE(style.text.inside, QColor(QStringLiteral("#f8fafc")));
    QCOMPARE(style.text.spacing, 12);
    QCOMPARE(style.icon.size, QSize(18, 18));
    QCOMPARE(style.icon.iconHint, true);
    QCOMPARE(style.motion.stripeWidth, 18);
    QVERIFY(qFuzzyCompare(style.motion.indeterminateSpan, 0.45));
}

QTEST_MAIN(ProgressBarsTest)

#include "tstprogressbars.moc"

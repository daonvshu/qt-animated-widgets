#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/comboboxes/compositecombobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/glass/internal/backdrop.h"
#include "animatedwidgets/glass/internal/blurprocessor.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/labels/tagwidget.h"

#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QScreen>
#include <QStyle>
#include <QtMath>
#include <QtTest>

using namespace animatedwidgets;
using namespace animatedwidgets::glassdetail;

namespace {

class SolidColorWidget final : public QWidget {
public:
    explicit SolidColorWidget(QColor color, QWidget* parent = nullptr)
        : QWidget(parent)
        , m_color(color)
    {
        setAttribute(Qt::WA_OpaquePaintEvent);
    }

    void setColor(const QColor& color) {
        m_color = color;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), m_color);
    }

private:
    QColor m_color;
};

QImage makeBlurInput(const QSize& size, qreal dpr) {
    QImage input(size, QImage::Format_ARGB32_Premultiplied);
    input.setDevicePixelRatio(dpr);
    for (int y = 0; y < input.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(input.scanLine(y));
        for (int x = 0; x < input.width(); ++x) {
            line[x] = qPremultiply(qRgba((x * 23 + y) % 256, (y * 33 + x) % 256,
                                         (73 * (x + y)) % 256, (x * 31 + y * 17) % 256));
        }
    }
    return input;
}

QColor sampleFrame(const BackdropFrame& frame, const QPoint& globalPoint) {
    const QPoint offset = globalPoint - frame.globalRect.topLeft();
    const qreal dpr = frame.image.devicePixelRatio();
    const QPoint pixel(qFloor((offset.x() + 0.5) * dpr), qFloor((offset.y() + 0.5) * dpr));
    if (!frame.image.rect().contains(pixel))
        return {};
    return frame.image.pixelColor(pixel);
}

} // namespace

class GlassTest : public QObject {
    Q_OBJECT

private slots:
    void blurAlgorithmsAndColorAdjustment();
    void disabledByDefaultOnAllWidgets();
    void cardBoxShadowAndGlassProperties();
    void qssGlassPropertiesApplyCleanly();
    void cardBoxWindowCaptureAndInvalidation();
    void windowBackdropRefreshUpdatesNonRealtimeGlass();
    void captureBoundsFollowBlurRadius();
    void refreshBackdropNowCapturesOnce();
    void autoFilledChildrenAppearInBackdrop();
    void hostToPopupGlassInheritance();
    void popupPlacementKeepsInsideHostWindow();
    void popupOverflowDesktopCompositeAndFallback();
};

void GlassTest::blurAlgorithmsAndColorAdjustment() {
    CpuGaussianBlur blur;
    QImage flat(24, 24, QImage::Format_ARGB32_Premultiplied);
    flat.setDevicePixelRatio(1.5);
    flat.fill(qRgba(70, 40, 20, 130));

    QCOMPARE(blur.process(flat, {0.0, 0.5}), flat);
    QCOMPARE(blur.process(flat, {12.0, 1.0, GlassStyle::BlurAlgorithm::OptimizedGaussian}), flat);

    const QImage input = makeBlurInput(QSize(41, 25), 1.5);
    const QImage reference = blur.process(input, {12.0, 0.5, GlassStyle::BlurAlgorithm::OriginalGaussian});
    const QImage optimized = blur.process(input, {12.0, 0.5, GlassStyle::BlurAlgorithm::OptimizedGaussian});
    QCOMPARE(optimized, reference);
    QCOMPARE(optimized.devicePixelRatio(), 1.5);

    BlurTimings autoTimings;
    const QImage autoImg = blur.processProfiled(input, {12.0, 0.5, GlassStyle::BlurAlgorithm::Auto}, autoTimings);
    QCOMPARE(autoImg, optimized);
    QCOMPARE(autoImg.devicePixelRatio(), optimized.devicePixelRatio());
    QCOMPARE(autoTimings.usedAvx2, BlurProcessor::hasSimdGaussianSupport());

    BlurTimings simdTimings;
    const QImage simd = blur.processProfiled(input, {12.0, 0.5, GlassStyle::BlurAlgorithm::SimdGaussian}, simdTimings);
    QCOMPARE(simd, optimized);
    QCOMPARE(simd.devicePixelRatio(), optimized.devicePixelRatio());
    QCOMPARE(simdTimings.usedAvx2, BlurProcessor::hasSimdGaussianSupport());

    const QImage boxed = blur.process(input, {12.0, 0.5, GlassStyle::BlurAlgorithm::BoxGaussian});
    QCOMPARE(boxed.size(), input.size());
    QCOMPARE(boxed.devicePixelRatio(), 1.5);
    for (int y = 0; y < boxed.height(); ++y) {
        for (int x = 0; x < boxed.width(); ++x) {
            const QRgb pixel = boxed.pixel(x, y);
            QVERIFY(qRed(pixel) <= qAlpha(pixel));
            QVERIFY(qGreen(pixel) <= qAlpha(pixel));
            QVERIFY(qBlue(pixel) <= qAlpha(pixel));
        }
    }

    const QRgb gray = GlassColorProcessor::adjustColor(flat, 0.0, 1.0, 0.0).pixel(3, 3);
    QCOMPARE(qRed(gray), qGreen(gray));
    QCOMPARE(qRed(gray), qBlue(gray));
    QCOMPARE(qAlpha(gray), 130);
}

void GlassTest::disabledByDefaultOnAllWidgets() {
    CardBox card;
    FilledButton button;
    LineEdit lineEdit;
    PlainTextEdit plainText;
    SpinBox spinBox;
    ComboBox comboBox;
    MultiSelectComboBox multiCombo;
    TagWidget tag;
    PopupMenu popup;

    QVERIFY(!card.effects()->isGlassEnabled());
    QCOMPARE(card.effects()->glassStyle().blurRadius, 6.0);
    QVERIFY(!card.effects()->glassStyle().edgeHighlight);
    QVERIFY(!button.effects()->isGlassEnabled());
    QVERIFY(!button.effects()->glassStyle().edgeHighlight);
    QVERIFY(!lineEdit.effects()->isGlassEnabled());
    QVERIFY(!plainText.effects()->isGlassEnabled());
    QVERIFY(!spinBox.effects()->isGlassEnabled());
    QVERIFY(!comboBox.effects()->isGlassEnabled());
    QVERIFY(!multiCombo.effects()->isGlassEnabled());
    QVERIFY(!tag.effects()->isGlassEnabled());
    QVERIFY(!popup.effects()->isGlassEnabled());

    QVERIFY(!GlassSurface::isActiveGlassWidget(&card));
    QVERIFY(!GlassSurface::isActiveGlassWidget(&button));
    QVERIFY(!GlassSurface::isActiveGlassWidget(&comboBox));
}

void GlassTest::cardBoxShadowAndGlassProperties() {
    CardBox card;
    QVERIFY(card.isShadowVisible());
    QCOMPARE(card.shadowRadius(), 14);
    QCOMPARE(card.shadowOffset(), QPoint(0, 0));
    const QMargins defaultMargins = card.contentsMargins();
    QCOMPARE(defaultMargins.left(), defaultMargins.right());
    QCOMPARE(defaultMargins.top(), defaultMargins.bottom());
    QCOMPARE(defaultMargins.left(), defaultMargins.top());
    QCOMPARE(card.cornerRadius(), 12);
    QCOMPARE(card.contentPadding(), 16);

    card.setShadowRadius(10);
    card.setShadowOffsetX(3);
    card.setShadowOffsetY(5);
    QCOMPARE(card.shadowOffset(), QPoint(3, 5));

    const QMargins withShadow = card.contentsMargins();
    QVERIFY(withShadow.left() > card.contentPadding());
    QVERIFY(withShadow.bottom() > withShadow.top());

    card.setShadowVisible(false);
    const QMargins withoutShadow = card.contentsMargins();
    const int expectedInset = card.contentPadding() + card.borderWidth();
    QCOMPARE(withoutShadow, QMargins(expectedInset, expectedInset, expectedInset, expectedInset));

    card.setBackgroundColor(QColor(255, 255, 255, 110));
    QCOMPARE(card.backgroundColorValue(), QColor(255, 255, 255, 110));

    card.effects()->setGlass([](GlassStyle& g) {
        g.enabled = true;
        g.blurRadius = 18.0;
        g.saturation = 1.35;
        g.brightness = 0.95;
        g.hueDegrees = 15.0;
        g.tint = QColor(255, 255, 255, 40);
    });
    QVERIFY(card.effects()->isGlassEnabled());
    QVERIFY(GlassSurface::isActiveGlassWidget(&card));
    const GlassStyle cardGlass = card.effects()->glassStyle();
    QCOMPARE(cardGlass.blurRadius, 18.0);
    QCOMPARE(cardGlass.saturation, 1.35);
    QCOMPARE(cardGlass.brightness, 0.95);
    QCOMPARE(cardGlass.hueDegrees, 15.0);
    QCOMPARE(cardGlass.tint, QColor(255, 255, 255, 40));

    card.effects()->setGlassEnabled(false);
    QVERIFY(!GlassSurface::isActiveGlassWidget(&card));
}

void GlassTest::qssGlassPropertiesApplyCleanly() {
    FilledButton button;
    button.effects()->setGlass([](GlassStyle& g) {
        g.enabled = true;
        g.blurRadius = 16.0;
        g.saturation = 1.4;
        g.edgeHighlight = true;
    });

    QVERIFY(button.effects()->isGlassEnabled());
    QCOMPARE(button.effects()->glassStyle().blurRadius, 16.0);
    QCOMPARE(button.effects()->glassStyle().saturation, 1.4);
    QCOMPARE(button.effects()->glassStyle().edgeHighlight, true);

    CardBox card;
    card.effects()->setGlass([](GlassStyle& g) {
        g.enabled = true;
        g.blurRadius = 20.0;
    });
    card.setShadowVisible(false);
    card.setStyleSheet(QStringLiteral(
        "animatedwidgets--CardBox {"
        "    qproperty-cornerRadius: 16;"
        "}"));
    card.ensurePolished();

    QVERIFY(card.effects()->isGlassEnabled());
    QCOMPARE(card.effects()->glassStyle().blurRadius, 20.0);
    QVERIFY(!card.isShadowVisible());
    QCOMPARE(card.cornerRadius(), 16);
}

void GlassTest::cardBoxWindowCaptureAndInvalidation() {
    SolidColorWidget window(Qt::red);
    window.resize(320, 240);

    SolidColorWidget lower(Qt::green, &window);
    lower.setGeometry(40, 40, 200, 140);

    CardBox card(&window);
    card.setGeometry(60, 50, 160, 110);
    card.setShadowVisible(false);
    card.setBackgroundColor(QColor(255, 255, 255, 64));
    card.effects()->setGlass([](GlassStyle& g) {
        g.blurRadius = 0.0;
        g.saturation = 1.0;
        g.enabled = true;
    });

    SolidColorWidget cardChild(Qt::magenta, &card);
    cardChild.setGeometry(20, 20, 40, 30);

    SolidColorWidget upper(Qt::yellow, &window);
    upper.setGeometry(100, 80, 60, 60);

    window.show();
    QVERIFY(QTest::qWaitFor([&] { return card.effects()->glassSurface()->stats().captures >= 1; }, 1500));

    const BackdropFrame captured{card.effects()->glassSurface()->rawBackdrop(),
                                 card.effects()->glassSurface()->backdropGlobalRect(), {}};
    QVERIFY(!captured.image.isNull());
    const QPoint sampleGlobal = window.mapToGlobal(QPoint(120, 100));
    // Must capture the lower green sibling, excluding card's own magenta child and upper yellow sibling.
    QCOMPARE(sampleFrame(captured, sampleGlobal), QColor(Qt::green));

    const int beforeCaptures = card.effects()->glassSurface()->stats().captures;
    lower.setColor(Qt::blue);
    QVERIFY(QTest::qWaitFor([&] {
        if (card.effects()->glassSurface()->stats().captures <= beforeCaptures)
            return false;
        const BackdropFrame updated{card.effects()->glassSurface()->rawBackdrop(),
                                    card.effects()->glassSurface()->backdropGlobalRect(), {}};
        return sampleFrame(updated, sampleGlobal) == QColor(Qt::blue);
    }, 1500));
}

void GlassTest::windowBackdropRefreshUpdatesNonRealtimeGlass() {
    SolidColorWidget window(Qt::red);
    window.resize(260, 180);

    CardBox card(&window);
    card.setGeometry(40, 30, 140, 90);
    card.setShadowVisible(false);
    card.effects()->setGlass([](GlassStyle& g) {
        g.blurRadius = 0.0;
        g.saturation = 1.0;
        g.realtime = false;
        g.enabled = true;
    });

    window.show();
    QVERIFY(QTest::qWaitFor([&] { return card.effects()->glassSurface()->stats().captures >= 1; }, 1500));

    const QPoint sampleGlobal = window.mapToGlobal(QPoint(100, 70));
    const BackdropFrame initial{card.effects()->glassSurface()->rawBackdrop(),
                                card.effects()->glassSurface()->backdropGlobalRect(), {}};
    QCOMPARE(sampleFrame(initial, sampleGlobal), QColor(Qt::red));

    const int beforeCaptures = card.effects()->glassSurface()->stats().captures;
    window.setColor(Qt::cyan);
    GlassSurface::refreshWindowBackdrops(&window);
    QVERIFY(QTest::qWaitFor([&] {
        if (card.effects()->glassSurface()->stats().captures <= beforeCaptures)
            return false;
        const BackdropFrame updated{card.effects()->glassSurface()->rawBackdrop(),
                                    card.effects()->glassSurface()->backdropGlobalRect(), {}};
        return sampleFrame(updated, sampleGlobal) == QColor(Qt::cyan);
    }, 1500));
}

void GlassTest::captureBoundsFollowBlurRadius() {
    SolidColorWidget window(Qt::red);
    window.resize(400, 300);

    CardBox card(&window);
    card.setGeometry(140, 130, 120, 40);
    card.setShadowVisible(false);
    card.effects()->setGlass([](GlassStyle& g) {
        g.downsampleRatio = 0.5;
        g.blurRadius = 4.0;
        g.enabled = true;
    });

    window.show();
    QVERIFY(QTest::qWaitFor([&] { return card.effects()->glassSurface()->stats().captures >= 1; }, 1500));

    const QRect cardGlobal(card.mapToGlobal(QPoint()), card.size());
    const QRect small = card.effects()->glassSurface()->backdropGlobalRect();
    QVERIFY(small.contains(cardGlobal));
    QVERIFY(small.width() < cardGlobal.width() + 2 * GlassStyle::maxBlurRadius);
    QVERIFY(small.width() >= cardGlobal.width() + 2 * 4);

    card.effects()->setGlass([](GlassStyle& g) { g.blurRadius = 20.0; });
    QVERIFY(QTest::qWaitFor([&] {
        return card.effects()->glassSurface()->backdropGlobalRect().width() >= cardGlobal.width() + 2 * 20;
    }, 1500));
    QVERIFY(card.effects()->glassSurface()->backdropGlobalRect().contains(small));

    card.effects()->setGlass([](GlassStyle& g) { g.blurRadius = 0.0; });
    QVERIFY(QTest::qWaitFor([&] { return card.effects()->glassSurface()->backdropGlobalRect() == cardGlobal; }, 1500));
}

void GlassTest::refreshBackdropNowCapturesOnce() {
    SolidColorWidget window(Qt::red);
    window.resize(260, 180);

    CardBox card(&window);
    card.setGeometry(40, 30, 140, 90);
    card.setShadowVisible(false);
    card.effects()->setGlass([](GlassStyle& g) {
        g.realtime = false;
        g.enabled = true;
    });

    window.show();
    QVERIFY(QTest::qWaitFor([&] { return card.effects()->glassSurface()->stats().captures >= 1; }, 1500));
    QTest::qWait(100);

    const int before = card.effects()->glassSurface()->stats().captures;
    card.effects()->glassSurface()->refreshBackdrop();
    card.effects()->glassSurface()->refreshBackdropNow();
    QCOMPARE(card.effects()->glassSurface()->stats().captures, before + 1);
    QTest::qWait(100);
    QCOMPARE(card.effects()->glassSurface()->stats().captures, before + 1);
}

void GlassTest::autoFilledChildrenAppearInBackdrop() {
    SolidColorWidget window(Qt::red);
    window.resize(320, 240);

    const auto paletteWidget = [](QWidget* parent, const QColor& color, const QRect& geometry) {
        auto* widget = new QWidget(parent);
        QPalette palette = widget->palette();
        palette.setColor(QPalette::Window, color);
        widget->setPalette(palette);
        widget->setAutoFillBackground(true);
        widget->setGeometry(geometry);
        return widget;
    };
    QWidget* outer = paletteWidget(&window, Qt::green, QRect(20, 20, 280, 200));
    paletteWidget(outer, Qt::blue, QRect(100, 60, 80, 80));
    auto* transparentChild = new QWidget(outer);
    transparentChild->setGeometry(10, 10, 80, 80);

    CardBox card(&window);
    card.setGeometry(40, 40, 240, 160);
    card.setShadowVisible(false);
    card.effects()->setGlass([](GlassStyle& g) {
        g.blurRadius = 0.0;
        g.saturation = 1.0;
        g.enabled = true;
    });

    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    const QPoint transparentSample = window.mapToGlobal(QPoint(55, 55));
    const QPoint outerSample = window.mapToGlobal(QPoint(60, 150));
    const QPoint innerSample = window.mapToGlobal(QPoint(160, 120));
    const auto frame = [&card] {
        return BackdropFrame{card.effects()->glassSurface()->rawBackdrop(),
                             card.effects()->glassSurface()->backdropGlobalRect(), {}};
    };

    QVERIFY(QTest::qWaitFor([&] { return sampleFrame(frame(), innerSample).isValid(); }, 1500));
    QCOMPARE(sampleFrame(frame(), transparentSample), QColor(Qt::green));
    QCOMPARE(sampleFrame(frame(), outerSample), QColor(Qt::green));
    QCOMPARE(sampleFrame(frame(), innerSample), QColor(Qt::blue));

    const int before = card.effects()->glassSurface()->stats().captures;
    card.effects()->glassSurface()->setSourceWidget(&window);
    card.effects()->glassSurface()->setBackdropMode(GlassStyle::BackdropMode::Widget);
    QVERIFY(QTest::qWaitFor([&] {
        return card.effects()->glassSurface()->stats().captures > before && sampleFrame(frame(), innerSample).isValid();
    }, 1500));
    QCOMPARE(sampleFrame(frame(), transparentSample), QColor(Qt::green));
    QCOMPARE(sampleFrame(frame(), outerSample), QColor(Qt::green));
    QCOMPARE(sampleFrame(frame(), innerSample), QColor(Qt::blue));
}

void GlassTest::hostToPopupGlassInheritance() {
    SolidColorWidget hostWindow(QColor(QStringLiteral("#3366cc")));
    hostWindow.resize(420, 360);

    GlassStyle hostStyle;
    hostStyle.enabled = true;
    hostStyle.blurRadius = 18.0;
    hostStyle.saturation = 1.3;
    hostStyle.brightness = 0.92;
    hostStyle.hueDegrees = 12.0;
    hostStyle.tint = QColor(255, 255, 255, 48);

    ComboBox combo(&hostWindow);
    combo.setGeometry(30, 30, 180, 34);
    combo.addItems({QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma")});
    combo.effects()->setGlass(hostStyle);

    CompositeComboBox compositeCombo(&hostWindow);
    compositeCombo.setGeometry(220, 30, 180, 34);
    compositeCombo.editor()->addItems({QStringLiteral("One"), QStringLiteral("Two")});
    compositeCombo.effects()->setGlass(hostStyle);

    MultiSelectComboBox multiCombo(&hostWindow);
    multiCombo.setGeometry(30, 80, 180, 34);
    multiCombo.setStrings({QStringLiteral("Tag A"), QStringLiteral("Tag B")});
    multiCombo.effects()->setGlass(hostStyle);

    SearchLineEdit searchEdit(&hostWindow);
    searchEdit.setGeometry(220, 80, 180, 34);
    searchEdit.effects()->setGlass(hostStyle);

    hostWindow.show();
    QVERIFY(QTest::qWaitForWindowExposed(&hostWindow));

    QPointer<PopupMenu> comboPopup;
    connect(&combo, &ComboBox::popupAboutToShow, this, [&](PopupMenu* popup) { comboPopup = popup; });
    combo.showPopup();
    QVERIFY(comboPopup != nullptr);
    QCOMPARE(comboPopup->effects()->glassStyle(), hostStyle);
    QCOMPARE(comboPopup->effects()->glassBackdropOwner(), static_cast<QWidget*>(&combo));
    QVERIFY(!comboPopup->effects()->glassSurface()->rawBackdrop().isNull());

    combo.effects()->setGlass([](GlassStyle& g) { g.blurRadius = 10.0; });
    QCOMPARE(comboPopup->effects()->glassStyle().blurRadius, 10.0);
    combo.hidePopup();

    QPointer<PopupMenu> compositePopup;
    connect(&compositeCombo, &CompositeComboBox::popupAboutToShow, this, [&](PopupMenu* popup) { compositePopup = popup; });
    QVERIFY(!compositeCombo.editor()->effects()->isGlassEnabled());
    compositeCombo.editor()->showPopup();
    QVERIFY(compositePopup != nullptr);
    QCOMPARE(compositePopup->effects()->glassStyle(), hostStyle);
    QCOMPARE(compositePopup->effects()->glassBackdropOwner(), static_cast<QWidget*>(&compositeCombo));
    compositeCombo.editor()->hidePopup();

    QPointer<PopupMenu> multiPopup;
    connect(&multiCombo, &MultiSelectComboBox::popupAboutToShow, this, [&](PopupMenu* popup) { multiPopup = popup; });
    multiCombo.showPopup();
    QVERIFY(multiPopup != nullptr);
    QCOMPARE(multiPopup->effects()->glassStyle(), hostStyle);
    QCOMPARE(multiPopup->effects()->glassBackdropOwner(), static_cast<QWidget*>(&multiCombo));
    multiCombo.hidePopup();

    QPointer<PopupMenu> searchPopup;
    connect(&searchEdit, &SearchLineEdit::popupAboutToShow, this, [&](PopupMenu* popup) { searchPopup = popup; });
    searchEdit.setFocus();
    QCoreApplication::processEvents();
    searchEdit.setSuggestions({QStringLiteral("Apple"), QStringLiteral("Apricot")});
    if (searchPopup) {
        QCOMPARE(searchPopup->effects()->glassStyle(), hostStyle);
        QCOMPARE(searchPopup->effects()->glassBackdropOwner(), static_cast<QWidget*>(&searchEdit));
    }
}

void GlassTest::popupPlacementKeepsInsideHostWindow() {
    SolidColorWidget hostWindow(QColor(QStringLiteral("#224466")));
    const QRect avail = QGuiApplication::primaryScreen()
        ? QGuiApplication::primaryScreen()->availableGeometry()
        : QRect(0, 0, 1280, 720);
    hostWindow.setGeometry(avail.left() + 80, avail.top() + 80, 420, 320);

    SolidColorWidget anchor(Qt::white, &hostWindow);
    anchor.setGeometry(320, 260, 80, 30);

    hostWindow.show();
    QVERIFY(QTest::qWaitForWindowExposed(&hostWindow));

    const QRect hostBounds(hostWindow.mapToGlobal(QPoint()), hostWindow.size());
    const QRect anchorBounds(anchor.mapToGlobal(QPoint()), anchor.size());

    BasePopupDlg popup(&hostWindow);
    popup.setAttribute(Qt::WA_DeleteOnClose, false);
    popup.setPopupAnimation(nullptr);
    popup.setShadowVisible(false);
    popup.resizeContent(160, 120);
    QVERIFY(popup.keepInsideHostWindow());

    // Request downward & left-aligned near bottom-right: Plan C should flip upward and right-align inside host.
    popup.moveToTargetBottom(&anchor, Qt::AlignLeft, 2);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));
    const QRect fittedGeometry = popup.geometry();
    QVERIFY(hostBounds.contains(fittedGeometry));
    QVERIFY(fittedGeometry.bottom() <= anchorBounds.top());
    QVERIFY(fittedGeometry.right() <= anchorBounds.right() + 1);
    popup.hide();

    // Disabling keepInsideHostWindow allows overflowing below the host window while staying on screen.
    popup.setKeepInsideHostWindow(false);
    popup.moveToTargetBottom(&anchor, Qt::AlignLeft, 2);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));
    const QRect overflowGeometry = popup.geometry();
    QVERIFY(overflowGeometry.top() >= anchorBounds.bottom());
    QVERIFY(overflowGeometry.bottom() > hostBounds.bottom());
    popup.hide();
}

void GlassTest::popupOverflowDesktopCompositeAndFallback() {
    SolidColorWidget hostWindow(Qt::red);
    const QRect avail = QGuiApplication::primaryScreen()
        ? QGuiApplication::primaryScreen()->availableGeometry()
        : QRect(0, 0, 1280, 720);
    hostWindow.setGeometry(avail.left() + 100, avail.top() + 100, 240, 120);

    hostWindow.show();
    QVERIFY(QTest::qWaitForWindowExposed(&hostWindow));

    const QRect hostBounds(hostWindow.mapToGlobal(QPoint()), hostWindow.size());

    BasePopupDlg popup(&hostWindow);
    popup.setAttribute(Qt::WA_DeleteOnClose, false);
    popup.setPopupAnimation(nullptr);
    popup.setShadowVisible(false);
    popup.setKeepInsideHostWindow(false);
    popup.resizeContent(160, 160);
    popup.effects()->setGlassBackdropOwner(&hostWindow);
    popup.effects()->setGlass([](GlassStyle& g) {
        g.blurRadius = 0.0;
        g.saturation = 1.0;
        g.realtime = false;
        g.enabled = true;
    });

    // 1. Inside host window: preparePopupBackdrop should detect full containment and skip desktop capture.
    const QRect insideRect(hostBounds.left() + 20, hostBounds.top() + 10, 100, 60);
    QVERIFY(!popup.effects()->glassSurface()->preparePopupBackdrop(insideRect));

    // 2. Partial overflow below host window: top half inside red host, bottom half outside.
    popup.moveTo(QPoint(hostBounds.left() + 40, hostBounds.top() + 40), Qt::TopEdge, Qt::AlignLeft);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    const QRect popupGlobal(popup.mapToGlobal(QPoint()), popup.size());
    const QPoint insideSample(popupGlobal.center().x(), hostBounds.bottom() - 20);
    const QPoint outsideSample(popupGlobal.center().x(), hostBounds.bottom() + 40);
    const auto frame = [&popup] {
        return BackdropFrame{popup.effects()->glassSurface()->rawBackdrop(),
                             popup.effects()->glassSurface()->backdropGlobalRect(), {}};
    };

    // Plan A compositing: desktop snapshot (green) outside host + live host (red) inside host.
    const qreal dpr = popup.devicePixelRatioF();
    QImage desktopSnap(QSize(qCeil(popupGlobal.width() * dpr), qCeil(popupGlobal.height() * dpr)),
                       QImage::Format_ARGB32_Premultiplied);
    desktopSnap.setDevicePixelRatio(dpr);
    desktopSnap.fill(Qt::green);
    popup.effects()->glassSurface()->setPopupDesktopBackdrop(desktopSnap, popupGlobal);
    popup.effects()->glassSurface()->refreshBackdropNow();
    QCOMPARE(sampleFrame(frame(), insideSample), QColor(Qt::red));
    QCOMPARE(sampleFrame(frame(), outsideSample), QColor(Qt::green));

    // Plan D partial fallback (desktop capture disabled): host edge extends cleanly into overflow area.
    popup.effects()->glassSurface()->setDesktopCaptureEnabled(false);
    popup.effects()->glassSurface()->refreshBackdropNow();
    QCOMPARE(sampleFrame(frame(), insideSample), QColor(Qt::red));
    QCOMPARE(sampleFrame(frame(), outsideSample), QColor(Qt::red));

    // Plan D full overflow fallback (completely outside host, desktop capture disabled): opaque palette fill.
    popup.move(hostBounds.left() + 40, hostBounds.bottom() + 20);
    popup.effects()->glassSurface()->refreshBackdropNow();
    const QPoint fullOutsideSample = popup.mapToGlobal(popup.rect().center());
    QVERIFY(!popup.effects()->glassSurface()->rawBackdrop().isNull());
    QVERIFY(popup.effects()->glassSurface()->status() != GlassSurface::Status::Failed);
    QCOMPARE(sampleFrame(frame(), fullOutsideSample).alpha(), 255);

    popup.hide();
}

QTEST_MAIN(GlassTest)

#include "tstglass.moc"

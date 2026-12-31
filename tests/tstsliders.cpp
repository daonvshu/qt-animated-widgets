#include "animatedwidgets/sliders/internal/slidermath.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/sliders/slider2.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSignalSpy>
#include <QtTest>

using namespace animatedwidgets;

class SlidersTest : public QObject {
    Q_OBJECT

private slots:
    void mathRangeAndStepEdgeCases();
    void mathMarksSortingAndSnapping();
    void mathCoordinateMappingAndReverse();
    void mathMultiHandleConstraintsAndSwap();
    void mathTrackDragPreservesSpan();
    void sliderPreservesQSliderApiAndFeatures();
    void sliderMouseAndKeyboardInteraction();
    void sliderFreeDragAnimatedSnapOnRelease();
    void rangeSliderMultiHandlesAndSignals();
    void rangeSliderDisabledHandleBarrier();
    void rangeSliderDraggableTrackMouse();
    void rangeSliderEditableAddRemove();
    void rangeSliderKeyboardAndReverse();
    void rangeSliderCrossingSwapMouse();
    void rangeSliderFreeDragAnimatedSnapOnRelease();
    void sliderAndRangeSliderStyleSheetProperties();
};

namespace {

void sendMousePress(QWidget* target, const QPointF& pos, Qt::MouseButton button = Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMouseEvent event(QEvent::MouseButtonPress, pos, target->mapToGlobal(pos.toPoint()), button, button, Qt::NoModifier);
#else
    QMouseEvent event(QEvent::MouseButtonPress, pos, button, button, Qt::NoModifier);
#endif
    QApplication::sendEvent(target, &event);
}

void sendMouseMove(QWidget* target, const QPointF& pos, Qt::MouseButtons buttons = Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMouseEvent event(QEvent::MouseMove, pos, target->mapToGlobal(pos.toPoint()), Qt::NoButton, buttons, Qt::NoModifier);
#else
    QMouseEvent event(QEvent::MouseMove, pos, Qt::NoButton, buttons, Qt::NoModifier);
#endif
    QApplication::sendEvent(target, &event);
}

void sendMouseRelease(QWidget* target, const QPointF& pos, Qt::MouseButton button = Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMouseEvent event(QEvent::MouseButtonRelease, pos, target->mapToGlobal(pos.toPoint()), button, Qt::NoButton, Qt::NoModifier);
#else
    QMouseEvent event(QEvent::MouseButtonRelease, pos, button, Qt::NoButton, Qt::NoModifier);
#endif
    QApplication::sendEvent(target, &event);
}

void sendMouseDoubleClick(QWidget* target, const QPointF& pos, Qt::MouseButton button = Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMouseEvent event(QEvent::MouseButtonDblClick, pos, target->mapToGlobal(pos.toPoint()), button, button, Qt::NoModifier);
#else
    QMouseEvent event(QEvent::MouseButtonDblClick, pos, button, button, Qt::NoModifier);
#endif
    QApplication::sendEvent(target, &event);
}

void sendKeyPress(QWidget* target, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
    QKeyEvent event(QEvent::KeyPress, key, modifiers);
    QApplication::sendEvent(target, &event);
}

} // namespace

void SlidersTest::mathRangeAndStepEdgeCases() {
    int minVal = 50;
    int maxVal = 10;
    SliderMath::normalizeRange(minVal, maxVal);
    QCOMPARE(minVal, 10);
    QCOMPARE(maxVal, 50);

    QCOMPARE(SliderMath::normalizeStep(0), 1);
    QCOMPARE(SliderMath::normalizeStep(-5), 1);
    QCOMPARE(SliderMath::normalizeStep(4), 4);

    // Equal min and max must never divide by zero.
    const SliderRange equalRange{25, 25, 0};
    SliderMath::Constraints equalConstraints;
    equalConstraints.range = equalRange;
    const SliderAxis equalAxis{Qt::Horizontal, false, 10.0, 100.0};
    QCOMPARE(SliderMath::valueToRatio(25.0, 25, 25), qreal(0.0));
    QCOMPARE(SliderMath::ratioToValue(0.5, 25, 25), 25.0);
    QCOMPARE(SliderMath::snapValue(30, equalConstraints), 25);
    QCOMPARE(SliderMath::coordinateToValue(50.0, equalRange, equalAxis), 25.0);

    // Non-divisible step: 0..10 step 3 -> stops 0, 3, 6, 9, 10 (max always reachable).
    SliderMath::Constraints step3Constraints;
    step3Constraints.range = {0, 10, 3};
    QCOMPARE(SliderMath::snapValue(10, step3Constraints), 10);
    QCOMPARE(SliderMath::snapValue(9, step3Constraints), 9);
    QCOMPARE(SliderMath::snapValue(7, step3Constraints), 6);
    QCOMPARE(SliderMath::stepValue(9, 1, step3Constraints), 10);
    QCOMPARE(SliderMath::stepValue(10, -1, step3Constraints), 6);

    // Huge range dot generation is safely bounded (no runaway allocations).
    QVERIFY(SliderMath::dotValues({0, 1000000, 1}, 200).isEmpty());
    QCOMPARE(SliderMath::dotValues({0, 10, 3}, 200), QVector<int>({0, 3, 6, 9, 10}));
}

void SlidersTest::mathMarksSortingAndSnapping() {
    QVector<SliderMark> raw;
    raw.append(SliderMark{50, QStringLiteral("Mid")});
    raw.append(SliderMark{-10, QStringLiteral("OutLow")});
    raw.append(SliderMark{20, QStringLiteral("Low")});
    raw.append(SliderMark{20, QStringLiteral("LowOverride")});
    raw.append(SliderMark{150, QStringLiteral("OutHigh")});

    const QVector<SliderMark> normalized = SliderMath::normalizeMarks(raw, 0, 100);
    QCOMPARE(normalized.size(), 2);
    QCOMPARE(normalized.at(0).value, 20);
    QCOMPARE(normalized.at(0).label, QStringLiteral("LowOverride"));
    QCOMPARE(normalized.at(1).value, 50);

    // Marks-only snapping includes marks plus range endpoints [0, 20, 50, 100].
    SliderMath::Constraints marksOnly;
    marksOnly.range = {0, 100, 1};
    marksOnly.sortedMarks = &normalized;
    marksOnly.snapToMarksOnly = true;
    QCOMPARE(SliderMath::snapValue(12, marksOnly), 20);
    QCOMPARE(SliderMath::snapValue(8, marksOnly), 0);
    QCOMPARE(SliderMath::snapValue(80, marksOnly), 100);
    QCOMPARE(SliderMath::stepValue(20, 1, marksOnly), 50);
    QCOMPARE(SliderMath::stepValue(50, 1, marksOnly), 100);
    QCOMPARE(SliderMath::stepValue(20, -1, marksOnly), 0);

    // Off-grid mark snapping with step > 1.
    const QVector<SliderMark> offGrid = SliderMath::normalizeMarks({SliderMark{37, QStringLiteral("37")}}, 0, 100);
    SliderMath::Constraints offGridConstraints;
    offGridConstraints.range = {0, 100, 10};
    offGridConstraints.sortedMarks = &offGrid;
    QCOMPARE(SliderMath::snapValue(37, offGridConstraints), 37);
}

void SlidersTest::mathCoordinateMappingAndReverse() {
    const SliderRange range{0, 100, 1};

    // Horizontal normal: 0 -> 10, 100 -> 210
    const SliderAxis hNormal{Qt::Horizontal, false, 10.0, 210.0};
    QCOMPARE(SliderMath::valueToCoordinate(0, range, hNormal), qreal(10.0));
    QCOMPARE(SliderMath::valueToCoordinate(100, range, hNormal), qreal(210.0));
    QCOMPARE(SliderMath::coordinateToValue(110.0, range, hNormal), 50.0);

    // Horizontal reverse: 0 -> 210, 100 -> 10
    const SliderAxis hReverse{Qt::Horizontal, true, 10.0, 210.0};
    QCOMPARE(SliderMath::valueToCoordinate(0, range, hReverse), qreal(210.0));
    QCOMPARE(SliderMath::valueToCoordinate(100, range, hReverse), qreal(10.0));
    QCOMPARE(SliderMath::coordinateToValue(60.0, range, hReverse), 75.0);

    // Vertical normal: 0 -> bottom (210), 100 -> top (10)
    const SliderAxis vNormal{Qt::Vertical, false, 10.0, 210.0};
    QCOMPARE(SliderMath::valueToCoordinate(0, range, vNormal), qreal(210.0));
    QCOMPARE(SliderMath::valueToCoordinate(100, range, vNormal), qreal(10.0));

    // Vertical reverse: 0 -> top (10), 100 -> bottom (210)
    const SliderAxis vReverse{Qt::Vertical, true, 10.0, 210.0};
    QCOMPARE(SliderMath::valueToCoordinate(0, range, vReverse), qreal(10.0));
    QCOMPARE(SliderMath::valueToCoordinate(100, range, vReverse), qreal(210.0));
}

void SlidersTest::mathMultiHandleConstraintsAndSwap() {
    // Unsorted values with minimum distance are normalized and sorted.
    SliderMath::Constraints clampConstraints;
    clampConstraints.range = {0, 100, 1};
    clampConstraints.minimumDistance = 10;
    clampConstraints.crossingPolicy = SliderMath::CrossingPolicy::Clamp;
    const QVector<int> normalized = SliderMath::normalizeValues({80, 20, 22}, clampConstraints);
    QCOMPARE(normalized, QVector<int>({20, 30, 80}));

    // Clamp mode prevents crossing neighbor and respects minimumDistance.
    const auto clamped = SliderMath::moveHandle({20, 60}, {true, true}, 0, 75, clampConstraints);
    QCOMPARE(clamped.values, QVector<int>({50, 60}));
    QCOMPARE(clamped.activeIndex, 0);

    // Swap mode allows crossing enabled neighbor and updates active index.
    SliderMath::Constraints swapConstraints;
    swapConstraints.range = {0, 100, 1};
    swapConstraints.minimumDistance = 5;
    swapConstraints.crossingPolicy = SliderMath::CrossingPolicy::Swap;
    const auto swapped = SliderMath::moveHandle({20, 60}, {true, true}, 0, 80, swapConstraints);
    QCOMPARE(swapped.values, QVector<int>({60, 80}));
    QCOMPARE(swapped.activeIndex, 1);

    // Disabled barrier blocks crossing even in Swap mode.
    const auto blocked = SliderMath::moveHandle({10, 50, 80}, {true, false, true}, 0, 90, swapConstraints);
    QCOMPARE(blocked.values, QVector<int>({45, 50, 80}));
    QCOMPARE(blocked.activeIndex, 0);

    // Disabled handle itself cannot move.
    const auto immovable = SliderMath::moveHandle({10, 50, 80}, {true, false, true}, 1, 70, swapConstraints);
    QCOMPARE(immovable.values, QVector<int>({10, 50, 80}));
}

void SlidersTest::mathTrackDragPreservesSpan() {
    SliderMath::Constraints constraints;
    constraints.range = {0, 100, 1};

    const QVector<int> moved = SliderMath::dragTrackSegment({20, 50}, {true, true}, 0, 25, constraints);
    QCOMPARE(moved, QVector<int>({45, 75}));
    QCOMPARE(moved.at(1) - moved.at(0), 30);

    // Pushing past maximum clamps while preserving exact span (30).
    const QVector<int> clamped = SliderMath::dragTrackSegment({20, 50}, {true, true}, 0, 200, constraints);
    QCOMPARE(clamped, QVector<int>({70, 100}));
    QCOMPARE(clamped.at(1) - clamped.at(0), 30);

    // Segment touching a disabled handle cannot be dragged.
    const QVector<int> locked = SliderMath::dragTrackSegment({20, 50, 80}, {true, false, true}, 0, 10, constraints);
    QCOMPARE(locked, QVector<int>({20, 50, 80}));
}

void SlidersTest::sliderPreservesQSliderApiAndFeatures() {
    Slider classicSlider(Qt::Horizontal);
    QVERIFY(qobject_cast<QSlider*>(&classicSlider) != nullptr);
    classicSlider.setAnimationEnabled(false);
    classicSlider.setValue(42);
    QCOMPARE(classicSlider.value(), 42);

    Slider2 slider(Qt::Horizontal);
    QVERIFY(qobject_cast<QSlider*>(&slider) != nullptr);

    slider.setRange(-50, 50);
    slider.setStartPoint(0);
    QVERIFY(!slider.hasStartPoint());
    QCOMPARE(slider.startPoint(), 0);
    slider.setHasStartPoint(true);
    QVERIFY(slider.hasStartPoint());
    slider.clearStartPoint();
    QVERIFY(!slider.hasStartPoint());

    slider.setIncluded(false);
    QVERIFY(!slider.isIncluded());
    slider.setShowDots(true);
    QVERIFY(slider.showDots());

    slider.setMarks({{-50, QStringLiteral("-50")}, {0, QStringLiteral("0")}, {50, QStringLiteral("50")}});
    slider.setSnapToMarksOnly(true);
    slider.setValue(22);
    QCOMPARE(slider.value(), 0);
    slider.setValue(30);
    QCOMPARE(slider.value(), 50);

    // Dynamic range update clamps marks and value cleanly.
    slider.setRange(0, 40);
    QCOMPARE(slider.marks().size(), 1);
    QCOMPARE(slider.marks().first().value, 0);
    QVERIFY(slider.value() >= 0 && slider.value() <= 40);

    // Animation disable updates immediately.
    slider.setSnapToMarksOnly(false);
    slider.setAnimationEnabled(false);
    slider.setValue(30);
    QCOMPARE(slider.value(), 30);

    // Custom style roundtrip (including hidden handle shape for icon-only thumbs).
    auto style = slider.sliderStyle();
    style.rail.thickness = 8;
    style.handle.shape = SliderHandleShape::None;
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    QCOMPARE(slider.sliderStyle().rail.thickness, 8);
    QCOMPARE(slider.sliderStyle().handle.shape, SliderHandleShape::None);
}

void SlidersTest::sliderMouseAndKeyboardInteraction() {
    Slider2 slider(Qt::Horizontal);
    slider.setRange(0, 100);
    slider.setSingleStep(5);
    slider.setPageStep(20);
    slider.setAnimationEnabled(false);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.resize(240, 40);

    // Keyboard normal horizontal.
    slider.setValue(50);
    sendKeyPress(&slider, Qt::Key_Right);
    QCOMPARE(slider.value(), 55);
    sendKeyPress(&slider, Qt::Key_Left);
    QCOMPARE(slider.value(), 50);
    sendKeyPress(&slider, Qt::Key_PageUp);
    QCOMPARE(slider.value(), 70);
    sendKeyPress(&slider, Qt::Key_End);
    QCOMPARE(slider.value(), 100);
    sendKeyPress(&slider, Qt::Key_Home);
    QCOMPARE(slider.value(), 0);

    // Reverse horizontal keyboard matches visual direction.
    slider.setReverse(true);
    slider.setValue(50);
    sendKeyPress(&slider, Qt::Key_Left);
    QCOMPARE(slider.value(), 55);
    sendKeyPress(&slider, Qt::Key_Right);
    QCOMPARE(slider.value(), 50);

    // Mouse press & drag on horizontal normal slider.
    slider.setReverse(false);
    slider.setSingleStep(1);
    QSignalSpy pressedSpy(&slider, &QSlider::sliderPressed);
    QSignalSpy releasedSpy(&slider, &QSlider::sliderReleased);
    sendMousePress(&slider, QPointF(slider.width() / 2.0, slider.height() / 2.0));
    QCOMPARE(pressedSpy.count(), 1);
    QVERIFY(qAbs(slider.value() - 50) <= 2);
    sendMouseMove(&slider, QPointF(slider.width() - 5.0, slider.height() / 2.0));
    QCOMPARE(slider.value(), 100);
    sendMouseRelease(&slider, QPointF(slider.width() - 5.0, slider.height() / 2.0));
    QCOMPARE(releasedSpy.count(), 1);
}

void SlidersTest::sliderFreeDragAnimatedSnapOnRelease() {
    class ProbeSlider : public Slider2 {
    public:
        using Slider2::Slider2;
        using Slider2::animatedPosition;
    };

    ProbeSlider slider(Qt::Horizontal);
    slider.setRange(0, 100);
    slider.setSingleStep(20);
    slider.setValue(20);
    slider.setAnimationEnabled(true);
    slider.setAnimationDuration(180);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.resize(240, 40);

    // Drag to an intermediate off-step point (~53): visual position follows freely while value stays at 20.
    const qreal centerY = slider.height() / 2.0;
    const qreal targetX = slider.width() * 0.53;
    sendMousePress(&slider, QPointF(targetX, centerY));
    sendMouseMove(&slider, QPointF(targetX, centerY));

    const double dragPos = slider.animatedPosition();
    QVERIFY2(dragPos > 45.0 && dragPos < 58.0, qPrintable(QString::number(dragPos)));
    QCOMPARE(slider.value(), 20);

    // Releasing commits nearest step (60) and animates smoothly from dragPos rather than flashing immediately to 60.
    sendMouseRelease(&slider, QPointF(targetX, centerY));
    QCOMPARE(slider.value(), 60);
    QVERIFY(qAbs(slider.animatedPosition() - 60.0) > 1.0);
}

void SlidersTest::rangeSliderMultiHandlesAndSignals() {
    RangeSlider slider;
    QCOMPARE(slider.handleCount(), 2);
    QCOMPARE(slider.values(), QVector<int>({20, 80}));

    QSignalSpy valuesSpy(&slider, &RangeSlider::valuesChanged);
    QSignalSpy valueSpy(&slider, &RangeSlider::valueChanged);

    slider.setValues({10, 40, 70, 90});
    QCOMPARE(slider.handleCount(), 4);
    QCOMPARE(slider.values(), QVector<int>({10, 40, 70, 90}));
    QCOMPARE(valuesSpy.count(), 1);

    slider.setHandleValue(1, 50);
    QCOMPARE(slider.handleValue(1), 50);
    QCOMPARE(valueSpy.count(), 1);
    QCOMPARE(valueSpy.at(0).at(0).toInt(), 1);
    QCOMPARE(valueSpy.at(0).at(1).toInt(), 50);

    // Dynamic range shrink clamps all handles into legal range.
    slider.setRange(20, 60);
    for (int v : slider.values())
        QVERIFY(v >= 20 && v <= 60);
}

void SlidersTest::rangeSliderDisabledHandleBarrier() {
    RangeSlider slider;
    slider.setAnimationEnabled(false);
    slider.setValues({10, 50, 90});
    slider.setMinimumDistance(5);
    slider.setCrossingBehavior(RangeSlider::CrossingBehavior::Swap);
    slider.setHandleEnabled(1, false);
    QVERIFY(!slider.isHandleEnabled(1));

    // Attempt to move disabled handle directly -> ignored.
    slider.setHandleValue(1, 60);
    QCOMPARE(slider.handleValue(1), 50);

    // Attempt to move handle 0 past disabled barrier 1 -> clamped at 45.
    slider.setHandleValue(0, 80);
    QCOMPARE(slider.values(), QVector<int>({45, 50, 90}));

    // Attempt to move handle 2 past disabled barrier 1 -> clamped at 55.
    slider.setHandleValue(2, 20);
    QCOMPARE(slider.values(), QVector<int>({45, 50, 55}));

    // Keyboard cannot move disabled active handle.
    slider.setActiveHandle(1);
    sendKeyPress(&slider, Qt::Key_Right);
    QCOMPARE(slider.handleValue(1), 50);
}

void SlidersTest::rangeSliderDraggableTrackMouse() {
    RangeSlider slider(Qt::Horizontal);
    slider.setAnimationEnabled(false);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.setValues({20, 50});
    slider.setDraggableTrack(true);
    slider.resize(240, 40);

    const qreal centerY = slider.height() / 2.0;
    // Click middle of track segment (approx value 35).
    const qreal startX = 240.0 * 0.35;
    sendMousePress(&slider, QPointF(startX, centerY));
    sendMouseMove(&slider, QPointF(startX + 40.0, centerY));
    sendMouseRelease(&slider, QPointF(startX + 40.0, centerY));

    const QVector<int> moved = slider.values();
    QVERIFY(moved.at(0) > 20);
    QCOMPARE(moved.at(1) - moved.at(0), 30);
}

void SlidersTest::rangeSliderEditableAddRemove() {
    RangeSlider slider(Qt::Horizontal);
    slider.setAnimationEnabled(false);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.setValues({20, 80});
    slider.setEditable(true);
    slider.setMinimumHandleCount(2);
    slider.setMaximumHandleCount(4);
    slider.setMinimumDistance(5);
    slider.resize(240, 40);

    QSignalSpy addedSpy(&slider, &RangeSlider::handleAdded);
    QSignalSpy removedSpy(&slider, &RangeSlider::handleRemoved);

    // Double-click center of rail adds a 3rd handle near 50.
    sendMousePress(&slider, QPointF(120.0, 20.0));
    sendMouseRelease(&slider, QPointF(120.0, 20.0));
    sendMouseDoubleClick(&slider, QPointF(120.0, 20.0));
    sendMouseRelease(&slider, QPointF(120.0, 20.0));

    QCOMPARE(slider.handleCount(), 3);
    QCOMPARE(addedSpy.count(), 1);
    QCOMPARE(slider.values().at(0), 20);
    QCOMPARE(slider.values().at(2), 80);

    // Adding a 4th handle works, 5th is blocked by maximumHandleCount.
    QVERIFY(slider.addHandle(65) >= 0);
    QCOMPARE(slider.handleCount(), 4);
    QCOMPARE(slider.addHandle(35), -1);
    QCOMPARE(slider.handleCount(), 4);

    // Pressing Delete removes the active handle cleanly down to minimumHandleCount.
    slider.setActiveHandle(1);
    sendKeyPress(&slider, Qt::Key_Delete);
    QCOMPARE(slider.handleCount(), 3);
    QCOMPARE(removedSpy.count(), 1);

    sendKeyPress(&slider, Qt::Key_Backspace);
    QCOMPARE(slider.handleCount(), 2);

    // Cannot remove below minimumHandleCount.
    sendKeyPress(&slider, Qt::Key_Delete);
    QCOMPARE(slider.handleCount(), 2);
}

void SlidersTest::rangeSliderKeyboardAndReverse() {
    RangeSlider slider(Qt::Horizontal);
    slider.setAnimationEnabled(false);
    slider.setValues({30, 70});
    slider.setSingleStep(5);
    slider.setPageStep(15);
    slider.setActiveHandle(0);

    sendKeyPress(&slider, Qt::Key_Right);
    QCOMPARE(slider.values(), QVector<int>({35, 70}));

    // Reverse horizontal: Left increases value, Right decreases value.
    slider.setReverse(true);
    sendKeyPress(&slider, Qt::Key_Left);
    QCOMPARE(slider.values(), QVector<int>({40, 70}));
    sendKeyPress(&slider, Qt::Key_Right);
    QCOMPARE(slider.values(), QVector<int>({35, 70}));

    // Home / End move active handle within its legal range.
    sendKeyPress(&slider, Qt::Key_Home);
    QCOMPARE(slider.values(), QVector<int>({0, 70}));
    slider.setActiveHandle(1);
    sendKeyPress(&slider, Qt::Key_End);
    QCOMPARE(slider.values(), QVector<int>({0, 100}));
}

void SlidersTest::rangeSliderCrossingSwapMouse() {
    RangeSlider slider(Qt::Horizontal);
    slider.setAnimationEnabled(false);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.setValues({20, 60});
    slider.setCrossingBehavior(RangeSlider::CrossingBehavior::Swap);
    slider.resize(240, 40);

    const qreal centerY = slider.height() / 2.0;
    // Press near handle 0 (value 20) and drag past handle 1 all the way to right edge (100).
    sendMousePress(&slider, QPointF(54.0, centerY));
    sendMouseMove(&slider, QPointF(235.0, centerY));
    sendMouseRelease(&slider, QPointF(235.0, centerY));

    QCOMPARE(slider.values(), QVector<int>({60, 100}));
    QCOMPARE(slider.activeHandle(), 1);
}

void SlidersTest::rangeSliderFreeDragAnimatedSnapOnRelease() {
    class ProbeRangeSlider : public RangeSlider {
    public:
        using RangeSlider::RangeSlider;
        using RangeSlider::animatedHandlePosition;
    };

    ProbeRangeSlider slider(Qt::Horizontal);
    slider.setRange(0, 100);
    slider.setSingleStep(20);
    slider.setValues({20, 80});
    slider.setAnimationEnabled(true);
    slider.setAnimationDuration(180);
    auto style = slider.sliderStyle();
    style.tooltip.trigger = SliderTooltipTrigger::Never;
    slider.setSliderStyle(style);
    slider.resize(240, 40);

    const qreal centerY = slider.height() / 2.0;
    const qreal targetX = slider.width() * 0.36;
    sendMousePress(&slider, QPointF(targetX, centerY));
    sendMouseMove(&slider, QPointF(targetX, centerY));

    const double dragPos = slider.animatedHandlePosition(0);
    QVERIFY2(dragPos > 25.0 && dragPos < 39.0, qPrintable(QString::number(dragPos)));
    QCOMPARE(slider.handleValue(0), 20);

    sendMouseRelease(&slider, QPointF(targetX, centerY));
    QCOMPARE(slider.handleValue(0), 40);
    QVERIFY(qAbs(slider.animatedHandlePosition(0) - 40.0) > 1.0);
}

void SlidersTest::sliderAndRangeSliderStyleSheetProperties() {
    QWidget container;
    auto* slider = new Slider2(Qt::Horizontal, &container);
    auto* range = new RangeSlider(Qt::Horizontal, &container);

    container.setStyleSheet(QStringLiteral(
        "animatedwidgets--Slider2, animatedwidgets--RangeSlider {\n"
        "    qproperty-stateAnimationDuration: 180;\n"
        "    qproperty-railNormal: #202636;\n"
        "    qproperty-railThickness: 6;\n"
        "    qproperty-trackNormal: #5b67f1;\n"
        "    qproperty-handleShape: \"RoundedRect\";\n"
        "    qproperty-handleIconSize: 12px 14px;\n"
        "    qproperty-handleIconHint: true;\n"
        "    qproperty-handleIconNormal: #e7ecf5;\n"
        "    qproperty-markLabelSpacing: 10;\n"
        "    qproperty-tooltipTrigger: \"Always\";\n"
        "    qproperty-tooltipPlacement: \"Bottom\";\n"
        "    qproperty-tooltipPaddingLeft: 12;\n"
        "    qproperty-decorationSpacing: 14;\n"
        "    qproperty-tickNormal: #ff5500;\n"
        "    qproperty-tickWidth: 2;\n"
        "    qproperty-tickHeight: 7;\n"
        "    qproperty-tickSpacing: 3;\n"
        "}\n"
        "animatedwidgets--RangeSlider {\n"
        "    qproperty-tickPosition: \"TicksAbove\";\n"
        "    qproperty-tickInterval: 20;\n"
        "}\n"));

    slider->ensurePolished();
    range->ensurePolished();

    const SliderAppearance& sliderStyle = slider->sliderStyle();
    QCOMPARE(sliderStyle.stateAnimationDuration, 180);
    QCOMPARE(sliderStyle.rail.normal, QColor(QStringLiteral("#202636")));
    QCOMPARE(sliderStyle.rail.thickness, 6);
    QCOMPARE(sliderStyle.track.normal, QColor(QStringLiteral("#5b67f1")));
    QCOMPARE(sliderStyle.handle.shape, SliderHandleShape::RoundedRect);
    QCOMPARE(sliderStyle.handle.iconSize, QSize(12, 14));
    QCOMPARE(sliderStyle.handle.iconHint, true);
    QCOMPARE(sliderStyle.handle.iconNormal, QColor(QStringLiteral("#e7ecf5")));
    QCOMPARE(sliderStyle.mark.labelSpacing, 10);
    QCOMPARE(sliderStyle.tooltip.trigger, SliderTooltipTrigger::Always);
    QCOMPARE(sliderStyle.tooltip.placement, SliderTooltipPlacement::Bottom);
    QCOMPARE(sliderStyle.tooltip.padding.left(), 12);
    QCOMPARE(sliderStyle.decoration.spacing, 14);
    QCOMPARE(sliderStyle.tick.normal, QColor(QStringLiteral("#ff5500")));
    QCOMPARE(sliderStyle.tick.width, 2);
    QCOMPARE(sliderStyle.tick.height, 7);
    QCOMPARE(sliderStyle.tick.spacing, 3);

    const SliderAppearance& rangeStyle = range->sliderStyle();
    QCOMPARE(rangeStyle.stateAnimationDuration, 180);
    QCOMPARE(rangeStyle.rail.normal, QColor(QStringLiteral("#202636")));
    QCOMPARE(rangeStyle.track.normal, QColor(QStringLiteral("#5b67f1")));
    QCOMPARE(rangeStyle.handle.shape, SliderHandleShape::RoundedRect);
    QCOMPARE(rangeStyle.handle.iconSize, QSize(12, 14));
    QCOMPARE(rangeStyle.tooltip.trigger, SliderTooltipTrigger::Always);
    QCOMPARE(rangeStyle.tooltip.placement, SliderTooltipPlacement::Bottom);
    QCOMPARE(rangeStyle.tooltip.padding.left(), 12);
    QCOMPARE(rangeStyle.tick.normal, QColor(QStringLiteral("#ff5500")));
    QCOMPARE(rangeStyle.tick.width, 2);
    QCOMPARE(rangeStyle.tick.height, 7);
    QCOMPARE(rangeStyle.tick.spacing, 3);
    QCOMPARE(range->tickPosition(), QSlider::TicksAbove);
    QCOMPARE(range->tickInterval(), 20);

    RangeSlider plainRange(Qt::Horizontal);
    const int baseMinH = plainRange.minimumSizeHint().height();
    plainRange.setTickPosition(QSlider::TicksAbove);
    QVERIFY(plainRange.minimumSizeHint().height() > baseMinH);

    class InsetSliderRenderer final : public SliderRenderer {
    public:
        QMarginsF contentInsets(const SliderLayoutOption&) const override {
            return QMarginsF(5.0, 4.0, 5.0, 4.0);
        }
    };

    auto sharedRenderer = QSharedPointer<InsetSliderRenderer>::create();

    Slider2 singleBar(Qt::Horizontal);
    const auto defaultSingleRenderer = singleBar.sliderRenderer();
    const QSize singleHintBefore = singleBar.sizeHint();
    const QSize singleMinBefore = singleBar.minimumSizeHint();
    singleBar.setSliderRenderer(sharedRenderer);
    QCOMPARE(singleBar.sliderRenderer(), sharedRenderer);
    QCOMPARE(singleBar.sizeHint(), singleHintBefore + QSize(10, 8));
    QCOMPARE(singleBar.minimumSizeHint(), singleMinBefore + QSize(10, 8));
    singleBar.resetSliderRenderer();
    QCOMPARE(singleBar.sliderRenderer(), defaultSingleRenderer);
    QCOMPARE(singleBar.sizeHint(), singleHintBefore);

    const auto defaultRangeRenderer = plainRange.sliderRenderer();
    const QSize rangeHintBefore = plainRange.sizeHint();
    const QSize rangeMinBefore = plainRange.minimumSizeHint();
    plainRange.setSliderRenderer(sharedRenderer);
    QCOMPARE(plainRange.sliderRenderer(), sharedRenderer);
    QCOMPARE(plainRange.sizeHint(), rangeHintBefore + QSize(10, 8));
    QCOMPARE(plainRange.minimumSizeHint(), rangeMinBefore + QSize(10, 8));
    plainRange.resetSliderRenderer();
    QCOMPARE(plainRange.sliderRenderer(), defaultRangeRenderer);
    QCOMPARE(plainRange.sizeHint(), rangeHintBefore);
}

QTEST_MAIN(SlidersTest)

#include "tstsliders.moc"

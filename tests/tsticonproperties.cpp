#include "animatedwidgets/buttons/internal/checkableiconanimator.h"
#include "animatedwidgets/buttons/variantbuttons.h"
#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/calendars/calendardaterangeselectpopup.h"
#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/calendardateselectpopup.h"
#include "animatedwidgets/calendars/calendardatetimeselectpopup.h"
#include "animatedwidgets/calendars/calendarmonthselector.h"
#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendartimeselector.h"
#include "animatedwidgets/calendars/calendaryearselector.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"
#include "animatedwidgets/comboboxes/cascadercombobox.h"
#include "animatedwidgets/comboboxes/compositecombobox.h"
#include "animatedwidgets/comboboxes/creatablecombobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/comboboxes/treecombobox.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/inputs/compositedoublespinbox.h"
#include "animatedwidgets/inputs/compositelineedit.h"
#include "animatedwidgets/inputs/compositeplaintextedit.h"
#include "animatedwidgets/inputs/compositespinbox.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/passwordlineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/inputs/textedit.h"
#include "animatedwidgets/labels/clickableiconlabel.h"
#include "animatedwidgets/labels/iconlabel.h"
#include "animatedwidgets/popups/cascaderpopupmenu.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/searchpopupmenu.h"
#include "animatedwidgets/popups/treepopupmenu.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/icontextoptions.h"

#include <QImage>
#include <QMetaProperty>
#include <QPainter>
#include <QPair>
#include <QVector>
#include <QtTest>

#include <initializer_list>
#include <limits>

class IconPropertiesTest : public QObject {
    Q_OBJECT

private slots:
    void discoverableProperties();
    void independentTintProperties();
    void originalColorsByDefault();
    void visibilityAndRotationProperties();
    void rotationPreservesFractionalCenter();
    void rotationSpeedRejectsInvalidValues();
    void inputFloatBorderWidthGeometryPreservation();
    void compositeDividerGeometryAndEditorPaddingNotify();
    void selectionThemePropertiesAndIsolation();
    void stage7ContainersPopupsComboBoxesAndCalendarsMetaProperties();
};

void IconPropertiesTest::discoverableProperties() {
    using namespace animatedwidgets;
    const QMetaObject* controls[] = {
        &FilledButton::staticMetaObject, &OutlineButton::staticMetaObject,
        &BorderedButton::staticMetaObject, &HoverButton::staticMetaObject,
        &FilledIconButton::staticMetaObject, &OutlineIconButton::staticMetaObject,
        &BorderedIconButton::staticMetaObject, &HoverIconButton::staticMetaObject,
        &CheckBox::staticMetaObject, &RadioButton::staticMetaObject, &Switch::staticMetaObject,
        &SpinBox::staticMetaObject, &DoubleSpinBox::staticMetaObject,
        &CompositeSpinBox::staticMetaObject, &CompositeDoubleSpinBox::staticMetaObject,
        &TagWidget::staticMetaObject, &PopupMenu::staticMetaObject,
        &SearchPopupMenu::staticMetaObject, &TreePopupMenu::staticMetaObject,
        &CascaderPopupMenu::staticMetaObject
    };

    for (const QMetaObject* meta : controls) {
        const int index = meta->indexOfProperty("iconHint");
        QVERIFY2(index >= 0, meta->className());
        const QMetaProperty property = meta->property(index);
        QCOMPARE(property.userType(), int(QMetaType::Bool));
        QVERIFY2(property.isReadable() && property.isWritable(), meta->className());
        QVERIFY2(property.isDesignable() && property.isStored(), meta->className());
    }
}

void IconPropertiesTest::independentTintProperties() {
    using namespace animatedwidgets;
    const auto verify = [](const QMetaObject& meta, std::initializer_list<const char*> names) {
        const int legacyIndex = meta.indexOfProperty("iconHint");
        QVERIFY2(legacyIndex >= 0, meta.className());
        const auto legacy = meta.property(legacyIndex);
        QVERIFY(legacy.isWritable() && !legacy.isDesignable() && !legacy.isStored());

        for (const char* name : names) {
            const int index = meta.indexOfProperty(name);
            QVERIFY2(index >= 0, name);
            const auto property = meta.property(index);
            QCOMPARE(property.userType(), int(QMetaType::Bool));
            QVERIFY2(property.isReadable() && property.isWritable(), name);
            QVERIFY2(property.isDesignable() && property.isStored(), name);
        }
    };

    for (const QMetaObject* meta : {&IconLineEdit::staticMetaObject, &PasswordLineEdit::staticMetaObject, &SearchLineEdit::staticMetaObject,
                                   &CompositeLineEdit::staticMetaObject})
        verify(*meta, {"leadingIconHint", "trailingIconHint"});
    for (const QMetaObject* meta : {&ComboBox::staticMetaObject, &SearchComboBox::staticMetaObject, &CreatableComboBox::staticMetaObject,
                                   &TreeComboBox::staticMetaObject, &CascaderComboBox::staticMetaObject, &CompositeComboBox::staticMetaObject})
        verify(*meta, {"itemIconHint", "arrowIconHint"});
    verify(MultiSelectComboBox::staticMetaObject, {"tagIconHint", "clearIconHint", "arrowIconHint", "popupIconHint"});
}

void IconPropertiesTest::originalColorsByDefault() {
    const animatedwidgets::IconTextOptions content;
    const animatedwidgets::TagAppearance tag;
    const animatedwidgets::DefaultPopupMenuListStyle list;
    const animatedwidgets::CalendarAppearance calendar;
    QVERIFY(!content.iconHint);
    QVERIFY(!tag.iconHint);
    QVERIFY(!list.iconHint);
    QVERIFY(!calendar.iconHint);
}

void IconPropertiesTest::visibilityAndRotationProperties() {
    using namespace animatedwidgets;
    const auto verify = [](const QMetaObject& meta, const char* visible, const char* rotation) {
        const QMetaProperty visibility = meta.property(meta.indexOfProperty(visible));
        const QMetaProperty angle = meta.property(meta.indexOfProperty(rotation));
        const QByteArray speedName = QByteArray(rotation) + "Speed";
        const QMetaProperty speed = meta.property(meta.indexOfProperty(speedName.constData()));
        QByteArray rotatingName(rotation);
        rotatingName.chop(8);
        rotatingName += "Rotating";
        const QMetaProperty rotating = meta.property(meta.indexOfProperty(rotatingName.constData()));
        QVERIFY2(visibility.isReadable() && visibility.isWritable() && visibility.isDesignable(), visible);
        QVERIFY2(angle.isReadable() && angle.isWritable() && angle.isDesignable(), rotation);
        QVERIFY2(rotating.isReadable() && rotating.isWritable() && rotating.isDesignable(), rotatingName.constData());
        QVERIFY2(speed.isReadable() && speed.isWritable() && speed.isDesignable(), speedName.constData());
        QCOMPARE(visibility.userType(), int(QMetaType::Bool));
        QCOMPARE(angle.userType(), int(QMetaType::Double));
        QCOMPARE(rotating.userType(), int(QMetaType::Bool));
        QCOMPARE(speed.userType(), int(QMetaType::Double));
    };

    for (const QMetaObject* meta : {&FilledButton::staticMetaObject, &OutlineButton::staticMetaObject, &BorderedButton::staticMetaObject,
                                   &HoverButton::staticMetaObject, &IconLabel::staticMetaObject, &ClickableIconLabel::staticMetaObject,
                                   &TagWidget::staticMetaObject, &CheckBox::staticMetaObject, &RadioButton::staticMetaObject})
        verify(*meta, "iconVisible", "iconRotation");

    for (const QMetaObject* meta : {&IconLineEdit::staticMetaObject, &SearchLineEdit::staticMetaObject,
                                   &PasswordLineEdit::staticMetaObject, &CompositeLineEdit::staticMetaObject}) {
        verify(*meta, "leadingIconVisible", "leadingIconRotation");
        verify(*meta, "trailingIconVisible", "trailingIconRotation");
    }

    const auto verifyModelIcon = [](const QMetaObject& meta, const QByteArray& iconName) {
        QCOMPARE(meta.indexOfProperty((iconName + "Visible").constData()), -1);
        QCOMPARE(meta.indexOfProperty((iconName + "Rotation").constData()), -1);
        QCOMPARE(meta.indexOfProperty((iconName + "Rotating").constData()), -1);
        QCOMPARE(meta.indexOfProperty((iconName + "RotationSpeed").constData()), -1);
    };
    for (const QMetaObject* meta : {&ComboBox::staticMetaObject, &CompositeComboBox::staticMetaObject, &PopupMenu::staticMetaObject})
        verifyModelIcon(*meta, "itemIcon");
    verifyModelIcon(MultiSelectComboBox::staticMetaObject, "tagIcon");
    verifyModelIcon(MultiSelectComboBox::staticMetaObject, "popupIcon");
    verify(Switch::staticMetaObject, "handleIconVisible", "handleIconRotation");

    for (const QMetaObject* meta : {&FilledIconButton::staticMetaObject, &OutlineIconButton::staticMetaObject,
                                   &BorderedIconButton::staticMetaObject, &HoverIconButton::staticMetaObject}) {
        QCOMPARE(meta->indexOfProperty("iconVisible"), -1);
        QCOMPARE(meta->indexOfProperty("iconRotation"), -1);
        QCOMPARE(meta->indexOfProperty("iconRotating"), -1);
    }

    const IconTextOptions content;
    QVERIFY(content.iconVisible);
    QCOMPARE(content.iconRotation, 0.0);
}

void IconPropertiesTest::rotationPreservesFractionalCenter() {
    QImage image(16, 16, QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&image);
    const QRectF iconRect(1.25, 2.0, 7.0, 5.0);
    const QPointF center = iconRect.center();
    animatedwidgets::IconPainter::rotateAroundCenter(painter, iconRect, 90.0);

    const QTransform transform = painter.worldTransform();
    QCOMPARE(transform.map(center), center);
    QCOMPARE(transform.map(center + QPointF(2.0, 0.0)), center + QPointF(0.0, 2.0));
}

void IconPropertiesTest::rotationSpeedRejectsInvalidValues() {
    animatedwidgets::IconSpin spin;
    QCOMPARE(spin.speed(), 1.0);
    spin.setSpeed(2.5);
    QCOMPARE(spin.speed(), 2.5);
    spin.setSpeed(0.0);
    spin.setSpeed(-1.0);
    spin.setSpeed(std::numeric_limits<double>::infinity());
    spin.setSpeed(std::numeric_limits<double>::quiet_NaN());
    QCOMPARE(spin.speed(), 2.5);
    QCOMPARE(spin.angle(12.5), 12.5);
}

void IconPropertiesTest::inputFloatBorderWidthGeometryPreservation() {
    using namespace animatedwidgets;

    // Verify Q_PROPERTY(qreal borderWidth) on migrated inputs and fractional preservation in InputStylePainter::layout().
    for (const QMetaObject* meta : {&LineEdit::staticMetaObject,
                                    &PlainTextEdit::staticMetaObject,
                                    &TextEdit::staticMetaObject,
                                    &TextBrowser::staticMetaObject,
                                    &SpinBox::staticMetaObject,
                                    &DoubleSpinBox::staticMetaObject,
                                    &CompositeInputBase::staticMetaObject,
                                    &CompositeLineEdit::staticMetaObject,
                                    &CompositePlainTextEdit::staticMetaObject,
                                    &CompositeSpinBox::staticMetaObject,
                                    &CompositeDoubleSpinBox::staticMetaObject}) {
        const int bwIdx = meta->indexOfProperty("borderWidth");
        QVERIFY2(bwIdx >= 0, meta->className());
        const QMetaProperty bwProp = meta->property(bwIdx);
        QCOMPARE(bwProp.userType(), int(QMetaType::Double));
    }

    // Verify SpinBox, DoubleSpinBox, and CompositeInputBase expose styleRole, easingCurve, and dividerColor properties.
    for (const QMetaObject* meta : {&SpinBox::staticMetaObject,
                                    &DoubleSpinBox::staticMetaObject,
                                    &CompositeInputBase::staticMetaObject}) {
        const int roleIdx = meta->indexOfProperty("styleRole");
        QVERIFY2(roleIdx >= 0, meta->className());
        QCOMPARE(meta->property(roleIdx).userType(), int(QMetaType::QString));
        const int curveIdx = meta->indexOfProperty("easingCurve");
        QVERIFY2(curveIdx >= 0, meta->className());
        QVERIFY2(meta->property(curveIdx).isReadable() && meta->property(curveIdx).isWritable(), meta->className());
    }
    {
        const int divIdx = CompositeInputBase::staticMetaObject.indexOfProperty("dividerColor");
        QVERIFY(divIdx >= 0);
        QCOMPARE(CompositeInputBase::staticMetaObject.property(divIdx).userType(), int(QMetaType::QColor));
    }

    for (const InputKind kind : {InputKind::SingleLine, InputKind::Multiline, InputKind::SpinBox, InputKind::Composite}) {
        for (const qreal dpr : {1.0, 2.0}) {
            QImage surface(qRound(64 * dpr), qRound(32 * dpr), QImage::Format_ARGB32_Premultiplied);
            surface.setDevicePixelRatio(dpr);
            QPainter painter(&surface);

            auto layoutFor = [&](qreal width, const QColor& divider = {}) {
                InputPaintOption option;
                option.kind = kind;
                option.rect = QRectF(0.0, 0.0, 64.0, 32.0);
                option.cornerRadius = 6;
                option.borderVisible = true;
                option.borderWidth = width;
                option.surface.border = QColor(QStringLiteral("#3478f6"));
                option.surface.divider = divider;
                option.surface.drawBorder = width > 0.0;
                return InputStylePainter::layout(painter, option);
            };

            const InputGeometry gZero = layoutFor(0.0);
            QCOMPARE(gZero.surface.borderWidth, qreal(0.0));
            QCOMPARE(gZero.borderPen.style(), Qt::NoPen);
            QCOMPARE(gZero.dividerPen.style(), Qt::NoPen);

            const InputGeometry gThin = layoutFor(0.4);
            QCOMPARE(gThin.surface.borderWidth, qreal(0.4));
            QVERIFY(gThin.borderPen.style() != Qt::NoPen);
            QCOMPARE(gThin.dividerPen.color(), QColor(QStringLiteral("#3478f6")));
            QCOMPARE(gThin.dividerPen.widthF(), qreal(0.4));

            const InputGeometry gMid = layoutFor(1.5, QColor(QStringLiteral("#64748b")));
            QCOMPARE(gMid.surface.borderWidth, qreal(1.5));
            QVERIFY(gMid.borderPen.style() != Qt::NoPen);
            QCOMPARE(gMid.dividerPen.color(), QColor(QStringLiteral("#64748b")));
            QCOMPARE(gMid.dividerPen.widthF(), qreal(1.5));
            if (qFuzzyCompare(dpr, 2.0))
                QCOMPARE(gMid.borderPen.widthF(), qreal(1.5));

            const InputGeometry gTransparentDivider = layoutFor(1.5, QColor(Qt::transparent));
            QCOMPARE(gTransparentDivider.dividerPen.style(), Qt::NoPen);

            const InputGeometry gThick = layoutFor(2.5);
            QCOMPARE(gThick.surface.borderWidth, qreal(2.5));
            QVERIFY(gThick.borderPen.style() != Qt::NoPen);
            QCOMPARE(gThick.dividerPen.widthF(), qreal(2.5));
            if (qFuzzyCompare(dpr, 2.0))
                QCOMPARE(gThick.borderPen.widthF(), qreal(2.5));
        }
    }
}

void IconPropertiesTest::compositeDividerGeometryAndEditorPaddingNotify() {
    using namespace animatedwidgets;

    // D-078: Visible layout spacer centers the divider line on the spacer widget.
    {
        CompositeDividerRects rects;
        rects.spacerRect = QRectF(24.0, 10.0, 1.0, 32.0);
        rects.spacerVisible = true;
        rects.slotHostRect = QRectF(0.0, 10.0, 24.0, 32.0);
        rects.editorHostRect = QRectF(25.0, 10.0, 100.0, 32.0);
        rects.middleHostRect = QRectF(0.0, 10.0, 125.0, 32.0);
        rects.leftToRight = true;

        const auto line = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Leading, rects);
        QVERIFY(line.has_value());
        QCOMPARE(*line, QLineF(24.5, 10.0, 24.5, 42.0));
    }

    // D-078: Base borderWidth == 0 hides the spacer, while Focus borderWidth == 2 draws dividers
    // at slot/editor boundaries without causing layout jump (LTR, RTL, spacing > 0, all 4 slots).
    {
        CompositeDividerRects ltr;
        ltr.spacerVisible = false;
        ltr.slotHostRect = QRectF(0.0, 24.0, 20.0, 32.0);
        ltr.editorHostRect = QRectF(24.0, 24.0, 80.0, 32.0);
        ltr.middleHostRect = QRectF(0.0, 24.0, 124.0, 32.0);
        ltr.leftToRight = true;

        const auto leadingLtr = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Leading, ltr);
        QVERIFY(leadingLtr.has_value());
        QCOMPARE(*leadingLtr, QLineF(22.0, 24.0, 22.0, 56.0));

        ltr.slotHostRect = QRectF(108.0, 24.0, 16.0, 32.0);
        const auto trailingLtr = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Trailing, ltr);
        QVERIFY(trailingLtr.has_value());
        QCOMPARE(*trailingLtr, QLineF(106.0, 24.0, 106.0, 56.0));

        CompositeDividerRects rtl;
        rtl.spacerVisible = false;
        rtl.editorHostRect = QRectF(20.0, 24.0, 80.0, 32.0);
        rtl.middleHostRect = QRectF(0.0, 24.0, 124.0, 32.0);
        rtl.leftToRight = false;

        rtl.slotHostRect = QRectF(104.0, 24.0, 20.0, 32.0);
        const auto leadingRtl = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Leading, rtl);
        QVERIFY(leadingRtl.has_value());
        QCOMPARE(*leadingRtl, QLineF(102.0, 24.0, 102.0, 56.0));

        rtl.slotHostRect = QRectF(0.0, 24.0, 16.0, 32.0);
        const auto trailingRtl = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Trailing, rtl);
        QVERIFY(trailingRtl.has_value());
        QCOMPARE(*trailingRtl, QLineF(18.0, 24.0, 18.0, 56.0));

        CompositeDividerRects topRects;
        topRects.spacerVisible = false;
        topRects.slotHostRect = QRectF(0.0, 0.0, 124.0, 20.0);
        topRects.middleHostRect = QRectF(0.0, 24.0, 124.0, 32.0);
        const auto topLine = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Top, topRects);
        QVERIFY(topLine.has_value());
        QCOMPARE(*topLine, QLineF(0.0, 22.0, 124.0, 22.0));

        CompositeDividerRects bottomRects;
        bottomRects.spacerVisible = false;
        bottomRects.middleHostRect = QRectF(0.0, 24.0, 124.0, 32.0);
        bottomRects.slotHostRect = QRectF(0.0, 60.0, 124.0, 18.0);
        const auto bottomLine = InputStylePainter::compositeDividerLine(CompositeDividerSlot::Bottom, bottomRects);
        QVERIFY(bottomLine.has_value());
        QCOMPARE(*bottomLine, QLineF(0.0, 58.0, 124.0, 58.0));

        // Empty rects yield no divider line.
        CompositeDividerRects emptyRects;
        emptyRects.spacerVisible = false;
        QVERIFY(!InputStylePainter::compositeDividerLine(CompositeDividerSlot::Leading, emptyRects).has_value());
        QVERIFY(!InputStylePainter::compositeDividerLine(CompositeDividerSlot::Top, emptyRects).has_value());
    }

    // D-079: All built-in editors expose a contentPadding NOTIFY signal so composite wrappers
    // stay synchronized on direct editor overrides, resets, and hidden theme applies.
    for (const QMetaObject* meta : {&LineEdit::staticMetaObject,
                                    &PlainTextEdit::staticMetaObject,
                                    &TextEdit::staticMetaObject,
                                    &TextBrowser::staticMetaObject,
                                    &SpinBox::staticMetaObject,
                                    &DoubleSpinBox::staticMetaObject}) {
        const int idx = meta->indexOfProperty("contentPadding");
        QVERIFY2(idx >= 0, meta->className());
        const QMetaProperty prop = meta->property(idx);
        QVERIFY2(prop.hasNotifySignal(), meta->className());
        QCOMPARE(prop.notifySignal().name(), QByteArray("contentPaddingChanged"));
    }
}

void IconPropertiesTest::selectionThemePropertiesAndIsolation() {
    using namespace animatedwidgets;

    for (const QMetaObject* meta : {&CheckBox::staticMetaObject, &RadioButton::staticMetaObject}) {
        const int roleIdx = meta->indexOfProperty("styleRole");
        QVERIFY2(roleIdx >= 0, meta->className());
        QCOMPARE(meta->property(roleIdx).userType(), int(QMetaType::QString));
        QVERIFY2(meta->property(roleIdx).isReadable() && meta->property(roleIdx).isWritable(), meta->className());

        for (const char* colorProp : {"checkedIconColor", "uncheckedIconColor", "textColor"}) {
            const int idx = meta->indexOfProperty(colorProp);
            QVERIFY2(idx >= 0, colorProp);
            const QMetaProperty prop = meta->property(idx);
            QCOMPARE(prop.userType(), int(QMetaType::QColor));
            QVERIFY2(prop.isReadable() && prop.isWritable(), colorProp);
        }

        const int durationIdx = meta->indexOfProperty("animationDuration");
        QVERIFY2(durationIdx >= 0, meta->className());
        QCOMPARE(meta->property(durationIdx).userType(), int(QMetaType::Int));
    }

    // partiallyCheckedIconColor belongs exclusively to CheckBox and must not pollute RadioButton.
    const int partialIdx = CheckBox::staticMetaObject.indexOfProperty("partiallyCheckedIconColor");
    QVERIFY(partialIdx >= 0);
    QCOMPARE(CheckBox::staticMetaObject.property(partialIdx).userType(), int(QMetaType::QColor));
    QCOMPARE(RadioButton::staticMetaObject.indexOfProperty("partiallyCheckedIconColor"), -1);

    // D-082: Per-slot blend weights and fixed-order layer traversal preserve exact visual
    // continuity across fast reversals and 3-state cross-fades under SourceOver compositing.
    {
        auto collectLayers = [](const CheckableIconAnimator::BlendWeights& blend,
                                qreal mix, bool running) {
            QVector<QPair<int, qreal>> layers;
            blend.forEachActiveLayer(mix, running, [&](int slot, qreal weight) {
                layers.append(qMakePair(slot, weight));
            });
            return layers;
        };

        auto verifyLayersEqual = [](const QVector<QPair<int, qreal>>& actual,
                                    const QVector<QPair<int, qreal>>& expected) {
            QCOMPARE(actual.size(), expected.size());
            for (int i = 0; i < actual.size(); ++i) {
                QCOMPARE(actual[i].first, expected[i].first);
                QVERIFY(qFuzzyCompare(actual[i].second + 1.0, expected[i].second + 1.0));
            }
        };

        CheckableIconAnimator::BlendWeights blend;
        QCOMPARE(blend.target, int(CheckableIconAnimator::Unchecked));

        blend.beginTransition(CheckableIconAnimator::Checked, 1.0, false);
        const auto forwardAt50 = collectLayers(blend, 0.5, true);
        verifyLayersEqual(forwardAt50, {
            qMakePair(int(CheckableIconAnimator::Unchecked), qreal(0.5)),
            qMakePair(int(CheckableIconAnimator::Checked), qreal(0.5)),
        });

        // Reverse at 50%: draw order and weights must match identically at mix == 0 (no SourceOver color jump).
        blend.beginTransition(CheckableIconAnimator::Unchecked, 0.5, true);
        QCOMPARE(blend.target, int(CheckableIconAnimator::Unchecked));
        const auto reverseAt0From50 = collectLayers(blend, 0.0, true);
        verifyLayersEqual(reverseAt0From50, forwardAt50);

        // Reset to Unchecked -> Checked at 20%, then reverse and check mid-flight progression.
        blend.snapTo(CheckableIconAnimator::Unchecked);
        blend.beginTransition(CheckableIconAnimator::Checked, 1.0, false);
        const auto forwardAt20 = collectLayers(blend, 0.2, true);
        verifyLayersEqual(forwardAt20, {
            qMakePair(int(CheckableIconAnimator::Unchecked), qreal(0.8)),
            qMakePair(int(CheckableIconAnimator::Checked), qreal(0.2)),
        });

        blend.beginTransition(CheckableIconAnimator::Unchecked, 0.2, true);
        verifyLayersEqual(collectLayers(blend, 0.0, true), forwardAt20);

        const auto revMidLayers = collectLayers(blend, 0.5, true);
        verifyLayersEqual(revMidLayers, {
            qMakePair(int(CheckableIconAnimator::Unchecked), qreal(0.9)),
            qMakePair(int(CheckableIconAnimator::Checked), qreal(0.1)),
        });

        // Same-target transition request is a no-op (prevents duplicate restart).
        blend.beginTransition(CheckableIconAnimator::Unchecked, 0.5, true);
        verifyLayersEqual(collectLayers(blend, 0.0, true), forwardAt20);

        // Three-state cross-fade from active blend into PartiallyChecked keeps fixed slot order and continuity.
        blend.beginTransition(CheckableIconAnimator::PartiallyChecked, 0.5, true);
        QCOMPARE(blend.target, int(CheckableIconAnimator::PartiallyChecked));
        verifyLayersEqual(collectLayers(blend, 0.0, true), revMidLayers);

        const auto triMidLayers = collectLayers(blend, 0.5, true);
        verifyLayersEqual(triMidLayers, {
            qMakePair(int(CheckableIconAnimator::Unchecked), qreal(0.45)),
            qMakePair(int(CheckableIconAnimator::PartiallyChecked), qreal(0.5)),
            qMakePair(int(CheckableIconAnimator::Checked), qreal(0.05)),
        });
        QVERIFY(qFuzzyCompare(triMidLayers[0].second + triMidLayers[1].second + triMidLayers[2].second, 1.0));

        // Reversing out of a 3-layer blend preserves all 3 active layers in identical Unchecked -> Partial -> Checked order.
        blend.beginTransition(CheckableIconAnimator::Unchecked, 0.5, true);
        verifyLayersEqual(collectLayers(blend, 0.0, true), triMidLayers);

        // Settled / snapped state draws only the target slot with weight 1.0.
        blend.snapTo(CheckableIconAnimator::PartiallyChecked);
        verifyLayersEqual(collectLayers(blend, 0.0, false), {
            qMakePair(int(CheckableIconAnimator::PartiallyChecked), qreal(1.0)),
        });
    }

    // D-082: Unrelated slot color updates (weight == 0) and iconHint == false color changes
    // must not report spurious visual invalidation, while opacity or active tinted slot changes do.
    {
        QVERIFY(!CheckableIconAnimator::appearanceChangeAffectsRendering(true, false, false, 1.0));
        QVERIFY(CheckableIconAnimator::appearanceChangeAffectsRendering(false, true, false, 0.2));
        QVERIFY(!CheckableIconAnimator::appearanceChangeAffectsRendering(true, false, true, 0.0));
        QVERIFY(!CheckableIconAnimator::appearanceChangeAffectsRendering(true, true, true, 0.0));
        QVERIFY(CheckableIconAnimator::appearanceChangeAffectsRendering(true, false, true, 0.2));
        QVERIFY(CheckableIconAnimator::appearanceChangeAffectsRendering(false, true, true, 0.8));
    }
}

void IconPropertiesTest::stage7ContainersPopupsComboBoxesAndCalendarsMetaProperties() {
    using namespace animatedwidgets;

    // All 26 controls migrated in S07.5-S07.8 expose styleRole on their meta-objects.
    const QMetaObject* controls[] = {
        &ShadowWidget::staticMetaObject,
        &CardBox::staticMetaObject,
        &BasePopupDlg::staticMetaObject,
        &PopupMenu::staticMetaObject,
        &SearchPopupMenu::staticMetaObject,
        &TreePopupMenu::staticMetaObject,
        &CascaderPopupMenu::staticMetaObject,
        &ComboBox::staticMetaObject,
        &SearchComboBox::staticMetaObject,
        &CreatableComboBox::staticMetaObject,
        &TreeComboBox::staticMetaObject,
        &CascaderComboBox::staticMetaObject,
        &MultiSelectComboBox::staticMetaObject,
        &CompositeComboBox::staticMetaObject,
        &CalendarDateSelector::staticMetaObject,
        &CalendarMonthSelector::staticMetaObject,
        &CalendarYearSelector::staticMetaObject,
        &CalendarTimeSelector::staticMetaObject,
        &CalendarDateSelectPopup::staticMetaObject,
        &CalendarDateTimeSelectPopup::staticMetaObject,
        &CalendarDateRangeSelectPopup::staticMetaObject,
        &CalendarMonthSelectPopup::staticMetaObject,
        &CalendarYearSelectPopup::staticMetaObject,
    };

    for (const QMetaObject* meta : controls) {
        const int idx = meta->indexOfProperty("styleRole");
        QVERIFY2(idx >= 0, meta->className());
        const QMetaProperty prop = meta->property(idx);
        QCOMPARE(prop.userType(), int(QMetaType::QString));
        QVERIFY2(prop.isReadable() && prop.isWritable(), meta->className());
    }

    // ComboBox exposes V2 easingCurve, int borderWidth, and contentPaddingChanged(int) signal.
    {
        const QMetaObject& meta = ComboBox::staticMetaObject;
        const int bwIdx = meta.indexOfProperty("borderWidth");
        QVERIFY(bwIdx >= 0);
        QCOMPARE(meta.property(bwIdx).userType(), int(QMetaType::Int));
        const int curveIdx = meta.indexOfProperty("easingCurve");
        QVERIFY(curveIdx >= 0);
        QVERIFY(meta.property(curveIdx).isReadable() && meta.property(curveIdx).isWritable());
        QVERIFY(meta.indexOfSignal("contentPaddingChanged(int)") >= 0);
    }

    // CardBox exposes contentPadding, borderWidth, and cornerRadius properties.
    {
        const QMetaObject& meta = CardBox::staticMetaObject;
        for (const char* name : {"contentPadding", "borderWidth", "cornerRadius"}) {
            const int idx = meta.indexOfProperty(name);
            QVERIFY2(idx >= 0, name);
            QCOMPARE(meta.property(idx).userType(), int(QMetaType::Int));
        }
    }
}

QTEST_APPLESS_MAIN(IconPropertiesTest)

#include "tsticonproperties.moc"

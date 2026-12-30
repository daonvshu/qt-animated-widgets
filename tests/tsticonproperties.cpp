#include "animatedwidgets/buttons/variantbuttons.h"
#include "animatedwidgets/calendars/calendarstyle.h"
#include "animatedwidgets/comboboxes/cascadercombobox.h"
#include "animatedwidgets/comboboxes/compositecombobox.h"
#include "animatedwidgets/comboboxes/creatablecombobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/comboboxes/treecombobox.h"
#include "animatedwidgets/inputs/compositedoublespinbox.h"
#include "animatedwidgets/inputs/compositelineedit.h"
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
    const animatedwidgets::TagStyle tag;
    const animatedwidgets::DefaultPopupMenuListStyle list;
    const animatedwidgets::CalendarStyle calendar;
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
                                    &DoubleSpinBox::staticMetaObject}) {
        const int bwIdx = meta->indexOfProperty("borderWidth");
        QVERIFY2(bwIdx >= 0, meta->className());
        const QMetaProperty bwProp = meta->property(bwIdx);
        QCOMPARE(bwProp.userType(), int(QMetaType::Double));
    }

    // Verify SpinBox and DoubleSpinBox expose styleRole and easingCurve properties.
    for (const QMetaObject* meta : {&SpinBox::staticMetaObject, &DoubleSpinBox::staticMetaObject}) {
        const int roleIdx = meta->indexOfProperty("styleRole");
        QVERIFY2(roleIdx >= 0, meta->className());
        QCOMPARE(meta->property(roleIdx).userType(), int(QMetaType::QString));
        const int curveIdx = meta->indexOfProperty("easingCurve");
        QVERIFY2(curveIdx >= 0, meta->className());
        QVERIFY2(meta->property(curveIdx).isReadable() && meta->property(curveIdx).isWritable(), meta->className());
    }

    for (const InputKind kind : {InputKind::SingleLine, InputKind::Multiline, InputKind::SpinBox}) {
        for (const qreal dpr : {1.0, 2.0}) {
            QImage surface(qRound(64 * dpr), qRound(32 * dpr), QImage::Format_ARGB32_Premultiplied);
            surface.setDevicePixelRatio(dpr);
            QPainter painter(&surface);

            auto layoutFor = [&](qreal width) {
                InputPaintOption option;
                option.kind = kind;
                option.rect = QRectF(0.0, 0.0, 64.0, 32.0);
                option.cornerRadius = 6;
                option.borderVisible = true;
                option.borderWidth = width;
                option.surface.border = QColor(QStringLiteral("#3478f6"));
                option.surface.drawBorder = width > 0.0;
                return InputStylePainter::layout(painter, option);
            };

            const InputGeometry gZero = layoutFor(0.0);
            QCOMPARE(gZero.surface.borderWidth, qreal(0.0));
            QCOMPARE(gZero.borderPen.style(), Qt::NoPen);

            const InputGeometry gThin = layoutFor(0.4);
            QCOMPARE(gThin.surface.borderWidth, qreal(0.4));
            QVERIFY(gThin.borderPen.style() != Qt::NoPen);

            const InputGeometry gMid = layoutFor(1.5);
            QCOMPARE(gMid.surface.borderWidth, qreal(1.5));
            QVERIFY(gMid.borderPen.style() != Qt::NoPen);
            if (qFuzzyCompare(dpr, 2.0))
                QCOMPARE(gMid.borderPen.widthF(), qreal(1.5));

            const InputGeometry gThick = layoutFor(2.5);
            QCOMPARE(gThick.surface.borderWidth, qreal(2.5));
            QVERIFY(gThick.borderPen.style() != Qt::NoPen);
            if (qFuzzyCompare(dpr, 2.0))
                QCOMPARE(gThick.borderPen.widthF(), qreal(2.5));
        }
    }
}

QTEST_APPLESS_MAIN(IconPropertiesTest)

#include "tsticonproperties.moc"

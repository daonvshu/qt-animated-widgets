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
#include "animatedwidgets/inputs/passwordlineedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/popups/cascaderpopupmenu.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/searchpopupmenu.h"
#include "animatedwidgets/popups/treepopupmenu.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/tags/tagwidget.h"

#include <QMetaProperty>
#include <QtTest>

#include <initializer_list>

class IconPropertiesTest : public QObject {
    Q_OBJECT

private slots:
    void discoverableProperties();
    void independentTintProperties();
    void originalColorsByDefault();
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
    const animatedwidgets::ButtonContentOptions content;
    const animatedwidgets::TagStyle tag;
    const animatedwidgets::DefaultPopupMenuListStyle list;
    const animatedwidgets::CalendarStyle calendar;
    QVERIFY(!content.iconHint);
    QVERIFY(!tag.iconHint);
    QVERIFY(!list.iconHint);
    QVERIFY(!calendar.iconHint);
}

QTEST_APPLESS_MAIN(IconPropertiesTest)

#include "tsticonproperties.moc"

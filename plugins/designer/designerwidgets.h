#pragma once

#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/calendaryearselector.h"
#include "animatedwidgets/calendars/calendarmonthselector.h"
#include "animatedwidgets/calendars/calendartimeselector.h"

#include "animatedwidgets/buttons/variantbuttons.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/compositecombobox.h"
#include "animatedwidgets/comboboxes/searchcombobox.h"
#include "animatedwidgets/comboboxes/treecombobox.h"
#include "animatedwidgets/comboboxes/creatablecombobox.h"
#include "animatedwidgets/comboboxes/cascadercombobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/inputs/compositedoublespinbox.h"
#include "animatedwidgets/inputs/compositelineedit.h"
#include "animatedwidgets/inputs/compositeplaintextedit.h"
#include "animatedwidgets/inputs/compositespinbox.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/passwordlineedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/textedit.h"
#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/labels/clickableiconlabel.h"
#include "animatedwidgets/labels/iconlabel.h"
#include "animatedwidgets/labels/marqueelabel.h"
#include "animatedwidgets/labels/multilinelabel.h"
#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/sliders/slider2.h"
#include "animatedwidgets/switches/switch.h"

namespace aw {

// Designer requires the plugin name and the created widget's meta-object name to match.
class CalendarDateSelector : public animatedwidgets::CalendarDateSelector {
    Q_OBJECT
public:
    using animatedwidgets::CalendarDateSelector::CalendarDateSelector;
};

class CalendarYearSelector : public animatedwidgets::CalendarYearSelector {
    Q_OBJECT
public:
    using animatedwidgets::CalendarYearSelector::CalendarYearSelector;
};

class CalendarMonthSelector : public animatedwidgets::CalendarMonthSelector {
    Q_OBJECT
public:
    using animatedwidgets::CalendarMonthSelector::CalendarMonthSelector;
};

class CalendarTimeSelector : public animatedwidgets::CalendarTimeSelector {
    Q_OBJECT
public:
    using animatedwidgets::CalendarTimeSelector::CalendarTimeSelector;
};

class FilledButton : public animatedwidgets::FilledButton {
    Q_OBJECT
public:
    using animatedwidgets::FilledButton::FilledButton;
};
class OutlineButton : public animatedwidgets::OutlineButton {
    Q_OBJECT
public:
    using animatedwidgets::OutlineButton::OutlineButton;
};
class BorderedButton : public animatedwidgets::BorderedButton {
    Q_OBJECT
public:
    using animatedwidgets::BorderedButton::BorderedButton;
};
class HoverButton : public animatedwidgets::HoverButton {
    Q_OBJECT
public:
    using animatedwidgets::HoverButton::HoverButton;
};
class FilledIconButton : public animatedwidgets::FilledIconButton {
    Q_OBJECT
public:
    using animatedwidgets::FilledIconButton::FilledIconButton;
};
class OutlineIconButton : public animatedwidgets::OutlineIconButton {
    Q_OBJECT
public:
    using animatedwidgets::OutlineIconButton::OutlineIconButton;
};
class BorderedIconButton : public animatedwidgets::BorderedIconButton {
    Q_OBJECT
public:
    using animatedwidgets::BorderedIconButton::BorderedIconButton;
};
class HoverIconButton : public animatedwidgets::HoverIconButton {
    Q_OBJECT
public:
    using animatedwidgets::HoverIconButton::HoverIconButton;
};
class RadioButton : public animatedwidgets::RadioButton {
    Q_OBJECT
public:
    using animatedwidgets::RadioButton::RadioButton;
};
class CheckBox : public animatedwidgets::CheckBox {
    Q_OBJECT
public:
    using animatedwidgets::CheckBox::CheckBox;
};
class Switch : public animatedwidgets::Switch {
    Q_OBJECT
public:
    using animatedwidgets::Switch::Switch;
};
class ProgressBar : public animatedwidgets::ProgressBar {
    Q_OBJECT
public:
    using animatedwidgets::ProgressBar::ProgressBar;
};
class ProgressBar2 : public animatedwidgets::ProgressBar2 {
    Q_OBJECT
public:
    using animatedwidgets::ProgressBar2::ProgressBar2;
};
class Slider : public animatedwidgets::Slider {
    Q_OBJECT
public:
    using animatedwidgets::Slider::Slider;
};
class Slider2 : public animatedwidgets::Slider2 {
    Q_OBJECT
public:
    using animatedwidgets::Slider2::Slider2;
};
class RangeSlider : public animatedwidgets::RangeSlider {
    Q_OBJECT
public:
    using animatedwidgets::RangeSlider::RangeSlider;
};
class LineEdit : public animatedwidgets::LineEdit {
    Q_OBJECT
public:
    using animatedwidgets::LineEdit::LineEdit;
};
class SearchLineEdit : public animatedwidgets::SearchLineEdit {
    Q_OBJECT
public:
    using animatedwidgets::SearchLineEdit::SearchLineEdit;
};
class IconLineEdit : public animatedwidgets::IconLineEdit {
    Q_OBJECT
public:
    using animatedwidgets::IconLineEdit::IconLineEdit;
};
class PasswordLineEdit : public animatedwidgets::PasswordLineEdit {
    Q_OBJECT
public:
    using animatedwidgets::PasswordLineEdit::PasswordLineEdit;
};
class CompositeLineEdit : public animatedwidgets::CompositeLineEdit {
    Q_OBJECT
public:
    using animatedwidgets::CompositeLineEdit::CompositeLineEdit;
};
class PlainTextEdit : public animatedwidgets::PlainTextEdit {
    Q_OBJECT
public:
    using animatedwidgets::PlainTextEdit::PlainTextEdit;
};
class TextEdit : public animatedwidgets::TextEdit {
    Q_OBJECT
public:
    using animatedwidgets::TextEdit::TextEdit;
};

class TextBrowser : public animatedwidgets::TextBrowser {
    Q_OBJECT
public:
    using animatedwidgets::TextBrowser::TextBrowser;
};

class CompositePlainTextEdit : public animatedwidgets::CompositePlainTextEdit {
    Q_OBJECT
public:
    using animatedwidgets::CompositePlainTextEdit::CompositePlainTextEdit;
};
class SpinBox : public animatedwidgets::SpinBox {
    Q_OBJECT
public:
    using animatedwidgets::SpinBox::SpinBox;
};
class DoubleSpinBox : public animatedwidgets::DoubleSpinBox {
    Q_OBJECT
public:
    using animatedwidgets::DoubleSpinBox::DoubleSpinBox;
};
class CompositeSpinBox : public animatedwidgets::CompositeSpinBox {
    Q_OBJECT
public:
    using animatedwidgets::CompositeSpinBox::CompositeSpinBox;
};
class CompositeDoubleSpinBox : public animatedwidgets::CompositeDoubleSpinBox {
    Q_OBJECT
public:
    using animatedwidgets::CompositeDoubleSpinBox::CompositeDoubleSpinBox;
};
class ComboBox : public animatedwidgets::ComboBox {
    Q_OBJECT
public:
    using animatedwidgets::ComboBox::ComboBox;
};
class CompositeComboBox : public animatedwidgets::CompositeComboBox {
    Q_OBJECT
public:
    using animatedwidgets::CompositeComboBox::CompositeComboBox;
};

class SearchComboBox : public animatedwidgets::SearchComboBox {
    Q_OBJECT
public:
    using animatedwidgets::SearchComboBox::SearchComboBox;
};

class MultiSelectComboBox : public animatedwidgets::MultiSelectComboBox {
    Q_OBJECT
public:
    using animatedwidgets::MultiSelectComboBox::MultiSelectComboBox;
};

class TreeComboBox : public animatedwidgets::TreeComboBox {
    Q_OBJECT
public:
    using animatedwidgets::TreeComboBox::TreeComboBox;
};

class CascaderComboBox : public animatedwidgets::CascaderComboBox {
    Q_OBJECT
public:
    using animatedwidgets::CascaderComboBox::CascaderComboBox;
};

class CreatableComboBox : public animatedwidgets::CreatableComboBox {
    Q_OBJECT
public:
    using animatedwidgets::CreatableComboBox::CreatableComboBox;
};

class TagWidget : public animatedwidgets::TagWidget {
    Q_OBJECT
public:
    using animatedwidgets::TagWidget::TagWidget;
};

class CardBox : public animatedwidgets::CardBox {
    Q_OBJECT
public:
    using animatedwidgets::CardBox::CardBox;
};

class IconLabel : public animatedwidgets::IconLabel {
    Q_OBJECT
public:
    using animatedwidgets::IconLabel::IconLabel;
};

class ClickableIconLabel : public animatedwidgets::ClickableIconLabel {
    Q_OBJECT
public:
    using animatedwidgets::ClickableIconLabel::ClickableIconLabel;
};

class MultilineLabel : public animatedwidgets::MultilineLabel {
    Q_OBJECT
public:
    using animatedwidgets::MultilineLabel::MultilineLabel;
};

class MarqueeLabel : public animatedwidgets::MarqueeLabel {
    Q_OBJECT
public:
    using animatedwidgets::MarqueeLabel::MarqueeLabel;
};

} // namespace aw

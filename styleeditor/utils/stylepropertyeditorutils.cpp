#include "stylepropertyeditorutils.h"

#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/styleeditor/utils/stylealignmentutils.h"
#include "animatedwidgets/styleeditor/utils/stylecodeexpressions.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <limits>

using animatedwidgets::styleeditor::StyleAlignmentUtils;
using animatedwidgets::styleeditor::StyleCodeExpressions;
using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

template <typename SpinBoxType>
class PropertySpinBox : public SpinBoxType {
public:
    explicit PropertySpinBox(QWidget* parent)
        : SpinBoxType(parent)
    {
        this->setProperty("compactPropertyEditor", true);
        this->setKeyboardTracking(false);
        this->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        this->setStepButtonSize(QSize(14, 10));
        this->setStepButtonRightMargin(2);
        this->setStepIconSize(QSize(8, 8));
        this->setIconHint(true);
    }

protected:
    void wheelEvent(QWheelEvent* event) override {
        if (!this->hasFocus()) {
            event->ignore();
            return;
        }
        SpinBoxType::wheelEvent(event);
    }
};

} // namespace

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createEditor(const StyleProperty& property, QWidget* parent, const ValueChanged& changed) {
    if (property.type == StylePropertyType::Alignment)
        return createAlignmentEditor(property, parent, changed);
    if (property.type == StylePropertyType::Size)
        return createSizeEditor(property, parent, changed);

    if (property.type == StylePropertyType::Integer) {
        auto* spin = new PropertySpinBox<SpinBox>(parent);
        spin->setRange(std::numeric_limits<int>::lowest(), std::numeric_limits<int>::max());
        const auto setValue = [spin](const QVariant& value) { spin->setValue(value.toInt()); };
        setValue(property.value);
        QObject::connect(spin, QOverload<int>::of(&SpinBox::valueChanged), spin, [changed](int value) { changed(value); });
        return {spin, setValue};
    }

    if (property.type == StylePropertyType::Real) {
        auto* spin = new PropertySpinBox<DoubleSpinBox>(parent);
        spin->setDecimals(StyleCodeExpressions::realDecimals);
        const QString field = property.name.section(QLatin1Char('.'), -1);
        if (field == QStringLiteral("idleOpacity") || field == QStringLiteral("edgeScale")) {
            spin->setRange(0.0, 1.0);
            spin->setSingleStep(0.1);
        } else {
            spin->setRange(std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max());
            spin->setSingleStep(1.0);
        }
        const auto setValue = [spin](const QVariant& value) { spin->setValue(value.toDouble()); };
        setValue(property.value);
        QObject::connect(spin, QOverload<double>::of(&DoubleSpinBox::valueChanged), spin, [changed](double value) {
            changed(StyleCodeExpressions::real(value).toDouble());
        });
        return {spin, setValue};
    }

    if (property.type == StylePropertyType::Boolean) {
        auto* check = new Switch(parent);
        check->setProperty("compactPropertyEditor", true);
        check->setTrackSize(QSize(32, 18));
        check->setFixedSize(36, 24);
        const auto setValue = [check](const QVariant& value) { check->setChecked(value.toBool()); };
        setValue(property.value);
        QObject::connect(check, &Switch::toggled, check, [changed](bool value) { changed(value); });
        return {check, setValue};
    }

    if (property.type == StylePropertyType::Enum) {
        auto* combo = new ComboBox(parent);
        combo->setProperty("compactPropertyEditor", true);
        combo->setArrowIconSize(QSize(10, 10));
        combo->addItems(property.enumNames);
        const auto setValue = [combo](const QVariant& value) {
            combo->setCurrentIndex(qMax(0, combo->findText(value.toString())));
        };
        setValue(property.value);
        QObject::connect(combo, &ComboBox::currentTextChanged, combo, [changed](const QString& value) { changed(value); });
        return {combo, setValue};
    }

    auto* edit = new LineEdit(parent);
    edit->setProperty("compactPropertyEditor", true);
    const StylePropertyType type = property.type;
    const auto setValue = [type, edit](const QVariant& value) {
        edit->setText(type == StylePropertyType::Color ? value.value<QColor>().name(QColor::HexArgb) : value.toString());
    };
    setValue(property.value);
    QObject::connect(edit, &LineEdit::editingFinished, edit, [type, edit, changed] {
        QVariant value = edit->text();
        if (type == StylePropertyType::Color)
            value = QColor(edit->text());
        changed(value);
    });
    return {edit, setValue};
}

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createSizeEditor(const StyleProperty& property, QWidget* parent, const ValueChanged& changed) {
    auto* editor = new QWidget(parent);
    auto* layout = new QHBoxLayout(editor);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* width = new PropertySpinBox<SpinBox>(editor);
    auto* height = new PropertySpinBox<SpinBox>(editor);
    for (SpinBox* spin : {width, height}) {
        spin->setRange(1, 4096);
        layout->addWidget(spin, 1);
    }
    width->setToolTip(QStringLiteral("Width"));
    height->setToolTip(QStringLiteral("Height"));
    width->setAccessibleName(QStringLiteral("Width"));
    height->setAccessibleName(QStringLiteral("Height"));
    const auto setValue = [width, height](const QVariant& value) {
        const QSize size = value.toSize();
        width->setValue(size.width());
        height->setValue(size.height());
    };
    setValue(property.value);

    const auto update = [width, height, changed] {
        changed(QSize(width->value(), height->value()));
    };
    QObject::connect(width, QOverload<int>::of(&SpinBox::valueChanged), editor, update);
    QObject::connect(height, QOverload<int>::of(&SpinBox::valueChanged), editor, update);
    return {editor, setValue};
}

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createAlignmentEditor(const StyleProperty& property, QWidget* parent, const ValueChanged& changed) {
    auto* editor = new QWidget(parent);
    auto* layout = new QVBoxLayout(editor);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* horizontal = new ComboBox(editor);
    auto* vertical = new ComboBox(editor);
    for (ComboBox* combo : {horizontal, vertical}) {
        combo->setProperty("compactPropertyEditor", true);
        combo->setArrowIconSize(QSize(10, 10));
        combo->setFixedHeight(24);
        layout->addWidget(combo, 1);
    }
    horizontal->setAccessibleName(QStringLiteral("Horizontal alignment"));
    horizontal->setToolTip(QStringLiteral("Horizontal alignment"));
    vertical->setAccessibleName(QStringLiteral("Vertical alignment"));
    vertical->setToolTip(QStringLiteral("Vertical alignment"));

    horizontal->addItem(QStringLiteral("Left"), QStringLiteral("AlignLeft"));
    horizontal->addItem(QStringLiteral("Center"), QStringLiteral("AlignHCenter"));
    horizontal->addItem(QStringLiteral("Right"), QStringLiteral("AlignRight"));
    vertical->addItem(QStringLiteral("Top"), QStringLiteral("AlignTop"));
    vertical->addItem(QStringLiteral("Center"), QStringLiteral("AlignVCenter"));
    vertical->addItem(QStringLiteral("Bottom"), QStringLiteral("AlignBottom"));
    const auto setValue = [horizontal, vertical](const QVariant& value) {
        const QString alignment = value.toString();
        horizontal->setCurrentIndex(horizontal->findData(StyleAlignmentUtils::horizontal(alignment)));
        vertical->setCurrentIndex(vertical->findData(StyleAlignmentUtils::vertical(alignment)));
    };
    setValue(property.value);

    const auto update = [horizontal, vertical, changed] {
        changed(StyleAlignmentUtils::combine(horizontal->currentData().toString(), vertical->currentData().toString()));
    };
    QObject::connect(horizontal, QOverload<int>::of(&ComboBox::currentIndexChanged), editor, update);
    QObject::connect(vertical, QOverload<int>::of(&ComboBox::currentIndexChanged), editor, update);
    return {editor, setValue};
}

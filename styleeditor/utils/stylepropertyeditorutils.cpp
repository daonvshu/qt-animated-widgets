#include "stylepropertyeditorutils.h"

#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/styleeditor/utils/stylealignmentutils.h"
#include "animatedwidgets/styleeditor/utils/stylecodeexpressions.h"

#include <QHBoxLayout>
#include <QScopedValueRollback>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <limits>
#include <memory>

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

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createEditor(StylePropertyType type, QWidget* parent, const ValueChanged& changed) {
    if (type == StylePropertyType::Alignment)
        return createAlignmentEditor(parent, changed);
    if (type == StylePropertyType::Size)
        return createSizeEditor(parent, changed);

    const auto binding = std::make_shared<bool>(false);

    if (type == StylePropertyType::Integer) {
        auto* spin = new PropertySpinBox<SpinBox>(parent);
        spin->setRange(std::numeric_limits<int>::lowest(), std::numeric_limits<int>::max());
        const auto bind = [spin, binding](const StyleProperty& property, bool) {
            const QScopedValueRollback<bool> guard(*binding, true);
            const QString field = property.name.section(QLatin1Char('.'), -1);
            if (field == QStringLiteral("sheenDuration")) {
                spin->setRange(100, 10000);
                spin->setSingleStep(50);
            } else if (field == QStringLiteral("sheenInterval")) {
                spin->setRange(0, 30000);
                spin->setSingleStep(100);
            } else if (field == QStringLiteral("spotlightFadeDuration")) {
                spin->setRange(0, 5000);
                spin->setSingleStep(25);
            } else {
                spin->setRange(std::numeric_limits<int>::lowest(), std::numeric_limits<int>::max());
                spin->setSingleStep(1);
            }
            if (spin->value() != property.value.toInt())
                spin->setValue(property.value.toInt());
        };
        QObject::connect(spin, QOverload<int>::of(&SpinBox::valueChanged), spin, [binding, changed](int value) {
            if (!*binding)
                changed(value);
        });
        return {spin, bind};
    }

    if (type == StylePropertyType::Real) {
        auto* spin = new PropertySpinBox<DoubleSpinBox>(parent);
        spin->setDecimals(StyleCodeExpressions::realDecimals);
        const auto bind = [spin, binding](const StyleProperty& property, bool) {
            const QScopedValueRollback<bool> guard(*binding, true);
            const QString field = property.name.section(QLatin1Char('.'), -1);
            if (field == QStringLiteral("idleOpacity") || field == QStringLiteral("edgeScale")) {
                spin->setRange(0.0, 1.0);
                spin->setSingleStep(0.1);
            } else if (field == QStringLiteral("glassBlurRadius")) {
                spin->setRange(0.0, 48.0);
                spin->setSingleStep(1.0);
            } else if (field == QStringLiteral("glassDownsampleRatio")) {
                spin->setRange(0.125, 1.0);
                spin->setSingleStep(0.05);
            } else if (field == QStringLiteral("glassSaturation") || field == QStringLiteral("glassBrightness")) {
                spin->setRange(0.0, 3.0);
                spin->setSingleStep(0.05);
            } else if (field == QStringLiteral("glassHue")) {
                spin->setRange(-360.0, 360.0);
                spin->setSingleStep(5.0);
            } else if (field == QStringLiteral("sheenWidth")) {
                spin->setRange(0.05, 1.0);
                spin->setSingleStep(0.05);
            } else if (field == QStringLiteral("sheenAngle")) {
                spin->setRange(-75.0, 75.0);
                spin->setSingleStep(5.0);
            } else if (field == QStringLiteral("spotlightRadius")) {
                spin->setRange(12.0, 600.0);
                spin->setSingleStep(10.0);
            } else {
                spin->setRange(std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max());
                spin->setSingleStep(1.0);
            }
            const double target = property.value.toDouble();
            if (spin->value() != target)
                spin->setValue(target);
        };
        QObject::connect(spin, QOverload<double>::of(&DoubleSpinBox::valueChanged), spin, [binding, changed](double value) {
            if (!*binding)
                changed(StyleCodeExpressions::real(value).toDouble());
        });
        return {spin, bind};
    }

    if (type == StylePropertyType::Boolean) {
        auto* check = new Switch(parent);
        check->setProperty("compactPropertyEditor", true);
        check->setTrackSize(QSize(32, 18));
        check->setFixedSize(36, 24);
        const auto bind = [check, binding](const StyleProperty& property, bool immediate) {
            const QScopedValueRollback<bool> guard(*binding, true);
            const int duration = check->animationDuration();
            if (immediate && duration > 0)
                check->setAnimationDuration(0);
            check->setChecked(property.value.toBool());
            if (immediate && duration > 0)
                check->setAnimationDuration(duration);
        };
        QObject::connect(check, &Switch::toggled, check, [binding, changed](bool value) {
            if (!*binding)
                changed(value);
        });
        return {check, bind};
    }

    if (type == StylePropertyType::Enum) {
        auto* combo = new ComboBox(parent);
        combo->setProperty("compactPropertyEditor", true);
        combo->setArrowIconSize(QSize(10, 10));
        const auto bind = [combo, binding](const StyleProperty& property, bool) {
            const QScopedValueRollback<bool> guard(*binding, true);
            QStringList currentItems;
            currentItems.reserve(combo->count());
            for (int index = 0; index < combo->count(); ++index)
                currentItems.append(combo->itemText(index));
            if (currentItems != property.enumNames) {
                combo->clear();
                combo->addItems(property.enumNames);
            }
            combo->setCurrentIndex(qMax(0, combo->findText(property.value.toString())));
        };
        QObject::connect(combo, &ComboBox::currentTextChanged, combo, [binding, changed](const QString& value) {
            if (!*binding)
                changed(value);
        });
        return {combo, bind};
    }

    auto* edit = new LineEdit(parent);
    edit->setProperty("compactPropertyEditor", true);
    const auto bind = [type, edit, binding](const StyleProperty& property, bool) {
        const QScopedValueRollback<bool> guard(*binding, true);
        const QString text = type == StylePropertyType::Color ? property.value.value<QColor>().name(QColor::HexArgb) : property.value.toString();
        if (edit->text() != text)
            edit->setText(text);
    };
    QObject::connect(edit, &LineEdit::editingFinished, edit, [type, edit, binding, changed] {
        if (*binding)
            return;
        QVariant value = edit->text();
        if (type == StylePropertyType::Color)
            value = QColor(edit->text());
        changed(value);
    });
    return {edit, bind};
}

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createSizeEditor(QWidget* parent, const ValueChanged& changed) {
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
    const auto binding = std::make_shared<bool>(false);
    const auto bind = [width, height, binding](const StyleProperty& property, bool) {
        const QScopedValueRollback<bool> guard(*binding, true);
        const QSize size = property.value.toSize();
        if (width->value() != size.width())
            width->setValue(size.width());
        if (height->value() != size.height())
            height->setValue(size.height());
    };

    const auto update = [width, height, binding, changed] {
        if (!*binding)
            changed(QSize(width->value(), height->value()));
    };
    QObject::connect(width, QOverload<int>::of(&SpinBox::valueChanged), editor, update);
    QObject::connect(height, QOverload<int>::of(&SpinBox::valueChanged), editor, update);
    return {editor, bind};
}

StylePropertyEditorUtils::Editor StylePropertyEditorUtils::createAlignmentEditor(QWidget* parent, const ValueChanged& changed) {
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
    const auto binding = std::make_shared<bool>(false);
    const auto bind = [horizontal, vertical, binding](const StyleProperty& property, bool) {
        const QScopedValueRollback<bool> guard(*binding, true);
        const QString alignment = property.value.toString();
        horizontal->setCurrentIndex(horizontal->findData(StyleAlignmentUtils::horizontal(alignment)));
        vertical->setCurrentIndex(vertical->findData(StyleAlignmentUtils::vertical(alignment)));
    };

    const auto update = [horizontal, vertical, binding, changed] {
        if (!*binding)
            changed(StyleAlignmentUtils::combine(horizontal->currentData().toString(), vertical->currentData().toString()));
    };
    QObject::connect(horizontal, QOverload<int>::of(&ComboBox::currentIndexChanged), editor, update);
    QObject::connect(vertical, QOverload<int>::of(&ComboBox::currentIndexChanged), editor, update);
    return {editor, bind};
}

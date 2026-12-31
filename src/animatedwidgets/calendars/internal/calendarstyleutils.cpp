#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVariant>

namespace animatedwidgets {

void CalendarStyleUtils::applyChildren(QWidget* widget, const CalendarAppearance& style, QWidget* hostAnchor) {
    QWidget* effectiveAnchor = hostAnchor ? hostAnchor : widget;
    // Nested selectors and secondary popups manage their own children and overrides.
    const auto belongsToHost = [widget](QWidget* child) {
        for (QWidget* parent = child->parentWidget(); parent && parent != widget; parent = parent->parentWidget()) {
            if (parent->isWindow() || parent->property("calendarSelector").toBool())
                return false;
        }
        return true;
    };

    for (auto* line : widget->findChildren<QFrame*>()) {
        if (!belongsToHost(line) || line->objectName() != QStringLiteral("calendarSeparator"))
            continue;
        const bool vertical = line->property("calendarVerticalSeparator").toBool();
        line->setVisible(style.separatorVisible);
        if (vertical)
            line->setFixedWidth(qMax(0, style.separatorWidth));
        else
            line->setFixedHeight(qMax(0, style.separatorWidth));
        line->setStyleSheet(QStringLiteral("border:none;background:%1;").arg(style.separator.name(QColor::HexArgb)));
    }

    for (auto* label : widget->findChildren<QLabel*>()) {
        if (!belongsToHost(label))
            continue;
        label->setFont(label->objectName() == QStringLiteral("calendarValueLabel") ? style.itemFont : style.titleFont);
        label->setStyleSheet(QStringLiteral("QLabel{color:%1;background:transparent;}QLabel:disabled{color:%2;}")
            .arg(style.content.name(QColor::HexArgb), style.disabledContent.name(QColor::HexArgb)));
    }

    for (auto* button : widget->findChildren<QPushButton*>()) {
        if (!belongsToHost(button))
            continue;
        if (auto* navigation = qobject_cast<HoverIconButton*>(button)) {
            navigation->setFixedSize(style.navigationButtonSize);
            navigation->setIconSize(style.navigationIconSize);
            navigation->setAnimateContentColor(true);
            if (ThemeBinding* binding = ThemeBinding::find(navigation)) {
                binding->setAnchorWidget(effectiveAnchor);
                WidgetStyleData managed;
                managed.setProperty(StylePropertyNames::iconHint(), style.iconHint);
                managed.setProperty(StylePropertyNames::textColor(), style.navigationContent);
                managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::textColor(),
                                         style.navigationHoverContent);
                managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::textColor(),
                                         style.navigationHoverContent);
                managed.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                         style.disabledContent);
                managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(style.buttonHoverBackground)));
                managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(style.buttonPressedBackground)));
                managed.setProperty(StylePropertyNames::cornerRadius(), qMax(0, style.buttonCornerRadius));
                binding->setHostManagedProperties(managed, true);
            }
        } else if (auto* action = qobject_cast<HoverButton*>(button)) {
            const bool dateTitle = action->objectName() == QStringLiteral("calendarDateTitleButton");
            action->setFont(dateTitle ? style.dateTitleFont : style.titleFont);
            if (dateTitle) {
                if (style.dateTitleButtonSize.width() > 0)
                    action->setFixedWidth(style.dateTitleButtonSize.width());
                if (style.dateTitleButtonSize.height() > 0)
                    action->setFixedHeight(style.dateTitleButtonSize.height());
            }
            if (ThemeBinding* binding = ThemeBinding::find(action)) {
                binding->setAnchorWidget(effectiveAnchor);
                WidgetStyleData managed;
                managed.setProperty(StylePropertyNames::iconHint(), style.iconHint);
                managed.setProperty(StylePropertyNames::textColor(), style.content);
                managed.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                         style.disabledContent);
                managed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(style.buttonHoverBackground)));
                managed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(style.buttonPressedBackground)));
                managed.setProperty(StylePropertyNames::cornerRadius(), qMax(0, style.buttonCornerRadius));
                binding->setHostManagedProperties(managed, true);
            }
        } else if (auto* confirm = qobject_cast<FilledButton*>(button)) {
            confirm->setFont(style.itemFont);
            if (ThemeBinding* binding = ThemeBinding::find(confirm)) {
                binding->setAnchorWidget(effectiveAnchor);
                WidgetStyleData managed;
                managed.setProperty(StylePropertyNames::iconHint(), style.iconHint);
                managed.setProperty(StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(SurfaceFill::solid(style.actionBackground)));
                managed.setProperty(StylePropertyNames::textColor(), style.actionContent);
                managed.setProperty(StylePropertyNames::cornerRadius(), qMax(0, style.buttonCornerRadius));
                binding->setHostManagedProperties(managed, true);
            }
        } else {
            button->setFont(style.itemFont);
            button->setStyleSheet(style.buttonStyleSheet());
        }
    }
}

} // namespace animatedwidgets

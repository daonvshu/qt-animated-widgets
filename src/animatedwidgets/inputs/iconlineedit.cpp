#include "animatedwidgets/inputs/iconlineedit.h"

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QEvent>
#include <QPointer>
#include <QResizeEvent>

namespace animatedwidgets {
namespace {

class IconButtonHostSyncUtils final {
public:
    struct SlotPropertyNames {
        QString iconHint;
        QString colorNormal;
        QString colorHover;
        QString colorPressed;
        QString colorDisabled;
        QString bgHover;
        QString bgPressed;
        QString bgDisabled;
        bool defaultHoverBgTransparent = false;
    };

    static SlotPropertyNames leadingNames() {
        return {
            StylePropertyNames::leadingIconHint(),
            StylePropertyNames::leadingIconColor(),
            StylePropertyNames::leadingIconHoverColor(),
            StylePropertyNames::leadingIconPressedColor(),
            StylePropertyNames::leadingIconDisabledColor(),
            StylePropertyNames::leadingIconHoverBackground(),
            StylePropertyNames::leadingIconPressedBackground(),
            StylePropertyNames::leadingIconDisabledBackground(),
            true
        };
    }

    static SlotPropertyNames trailingNames() {
        return {
            StylePropertyNames::trailingIconHint(),
            StylePropertyNames::trailingIconColor(),
            StylePropertyNames::trailingIconHoverColor(),
            StylePropertyNames::trailingIconPressedColor(),
            StylePropertyNames::trailingIconDisabledColor(),
            StylePropertyNames::trailingIconHoverBackground(),
            StylePropertyNames::trailingIconPressedBackground(),
            StylePropertyNames::trailingIconDisabledBackground(),
            false
        };
    }

    // Builds the complete host-managed property set owned by IconLineEdit for an internal icon button.
    // Every parent-owned property (including explicit false/transparent values) is written unconditionally
    // so the internal child's resolved appearance never depends on its previous value or unrelated button rules.
    static WidgetStyleData buildHostManagedProperties(const ResolvedStyleV2& target,
                                                      int duration,
                                                      QEasingCurve::Type curve,
                                                      const SlotPropertyNames& names) {
        WidgetStyleData managed;

        const bool iconHint = target.hasProperty(names.iconHint) ? target.property(names.iconHint).toBool() : false;
        managed.setProperty(StylePropertyNames::iconHint(), iconHint);
        managed.setProperty(StylePropertyNames::animationDuration(), qMax(0, duration));
        managed.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));

        QColor normalText = target.hasProperty(names.colorNormal)
            ? target.property(names.colorNormal).value<QColor>()
            : QColor(QStringLiteral("#64748b"));
        if (!normalText.isValid())
            normalText = QColor(QStringLiteral("#64748b"));
        managed.setProperty(StylePropertyNames::textColor(), normalText);

        auto writeOptionalTextState = [&](StateSet state, const QString& propName) {
            if (!target.hasProperty(propName))
                return;
            const QColor color = target.property(propName).value<QColor>();
            if (color.isValid())
                managed.setStateProperty(state, StylePropertyNames::textColor(), color);
        };
        writeOptionalTextState(StateSet(StyleState::Hover), names.colorHover);
        writeOptionalTextState(StateSet(StyleState::Pressed), names.colorPressed);
        writeOptionalTextState(StateSet(StyleState::Disabled), names.colorDisabled);

        // Normal background is always transparent so external HoverIconButtonStyle rules do not bleed in.
        managed.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));

        auto writeBackgroundState = [&](StateSet state, const QString& propName, bool writeNoneWhenAbsent) {
            if (target.hasProperty(propName)) {
                const QColor color = target.property(propName).value<QColor>();
                const SurfaceFill fill = (color.isValid() && color.alpha() > 0)
                    ? SurfaceFill::solid(color)
                    : SurfaceFill::none();
                managed.setStateProperty(state, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            } else if (writeNoneWhenAbsent) {
                managed.setStateProperty(state, StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::none()));
            }
        };
        writeBackgroundState(StateSet(StyleState::Hover), names.bgHover, names.defaultHoverBgTransparent);
        writeBackgroundState(StateSet(StyleState::Pressed), names.bgPressed, false);
        writeBackgroundState(StateSet(StyleState::Disabled), names.bgDisabled, true);

        return managed;
    }

    static bool syncChildButton(HoverIconButton* button,
                                const ResolvedStyleV2& target,
                                int duration,
                                QEasingCurve::Type curve,
                                const SlotPropertyNames& names) {
        if (!button)
            return false;
        ThemeBinding* binding = ThemeBinding::find(button);
        if (!binding)
            return false;

        const WidgetStyleData managed = buildHostManagedProperties(target, duration, curve, names);
        return binding->setHostManagedProperties(managed, true) == ThemeBinding::SyncOutcome::Applied;
    }
};

} // namespace

struct IconLineEdit::Private {
    HoverIconButton* m_leadingButton = nullptr;
    HoverIconButton* m_trailingButton = nullptr;
    QIcon m_leadingIcon;
    QIcon m_trailingIcon;
    QSize m_leadingIconSize = QSize(16, 16);
    QSize m_trailingIconSize = QSize(16, 16);
    bool m_leadingVisible = true;
    bool m_trailingVisible = true;
    int m_iconSpacing = 6;
};

IconLineEdit::IconLineEdit(QWidget* parent)
    : IconLineEdit(InitMode::Standalone, parent)
{
}

IconLineEdit::IconLineEdit(InitMode initMode, QWidget* parent)
    : LineEdit(InitMode::Subclassed, parent)
    , d(new Private)
{
    Q_INIT_RESOURCE(inputs);
    d->m_leadingButton = new HoverIconButton(this);
    d->m_trailingButton = new HoverIconButton(this);
    for (auto* button : {d->m_leadingButton, d->m_trailingButton}) {
        button->resize(26, 26);
        button->setVisible(false);
        button->setFocusPolicy(Qt::NoFocus);
        button->setIconSize(QSize(16, 16));
        button->setAnimateContentColor(true);
    }
    d->m_trailingButton->setCursor(Qt::PointingHandCursor);
    connect(d->m_leadingButton, &QPushButton::clicked, this, &IconLineEdit::leadingIconClicked);
    connect(d->m_trailingButton, &QPushButton::clicked, this, &IconLineEdit::trailingIconClicked);
    IconLineEdit::updateContentMargins();

    if (initMode == InitMode::Standalone)
        initThemeBinding();
}

IconLineEdit::~IconLineEdit() = default;

QStringList IconLineEdit::themeTypeChain() const {
    return {QStringLiteral("IconLineEdit"), QStringLiteral("LineEdit"), QStringLiteral("Input")};
}

void IconLineEdit::captureInputThemeDefaults(WidgetStyleData& defaults) const {
    LineEdit::captureInputThemeDefaults(defaults);
    defaults.setProperty(StylePropertyNames::iconSpacing(), 6);
    defaults.setProperty(StylePropertyNames::leadingIconHint(), false);
    defaults.setProperty(StylePropertyNames::trailingIconHint(), false);
    defaults.setProperty(StylePropertyNames::leadingIconColor(), QColor(QStringLiteral("#64748b")));
    defaults.setProperty(StylePropertyNames::leadingIconHoverBackground(), QColor(0, 0, 0, 0));
    defaults.setProperty(StylePropertyNames::trailingIconColor(), QColor(QStringLiteral("#64748b")));
    defaults.setProperty(StylePropertyNames::trailingIconHoverColor(), QColor(QStringLiteral("#3478f6")));
    defaults.setProperty(StylePropertyNames::trailingIconHoverBackground(), QColor(QStringLiteral("#e9effb")));
}

void IconLineEdit::applyInputThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                        bool& geometryChanged, bool& visualChanged) {
    LineEdit::applyInputThemeStyle(target, diff, geometryChanged, visualChanged);

    if (diff.categories.testFlag(StyleChangeCategory::Geometry)) {
        const int nextSpacing = qMax(0, target.iconSpacing(6));
        if (d->m_iconSpacing != nextSpacing) {
            d->m_iconSpacing = nextSpacing;
            geometryChanged = true;
            visualChanged = true;
        }
    }

    const int duration = animationDuration();
    const QEasingCurve::Type curve = easingCurve();
    QPointer<IconLineEdit> selfGuard(this);
    if (IconButtonHostSyncUtils::syncChildButton(
            d->m_leadingButton, target, duration, curve, IconButtonHostSyncUtils::leadingNames())) {
        visualChanged = true;
    }
    if (!selfGuard)
        return;
    if (IconButtonHostSyncUtils::syncChildButton(
            d->m_trailingButton, target, duration, curve, IconButtonHostSyncUtils::trailingNames())) {
        visualChanged = true;
    }
}

QIcon IconLineEdit::leadingIcon() const {
    return d->m_leadingIcon;
}

void IconLineEdit::setLeadingIcon(const QIcon& icon) {
    d->m_leadingIcon = icon;
    d->m_leadingButton->setIcon(icon);
    d->m_leadingButton->setVisible(d->m_leadingVisible && !icon.isNull());
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

QIcon IconLineEdit::trailingIcon() const {
    return d->m_trailingIcon;
}

void IconLineEdit::setTrailingIcon(const QIcon& icon) {
    d->m_trailingIcon = icon;
    d->m_trailingButton->setIcon(icon);
    d->m_trailingButton->setVisible(d->m_trailingVisible && !icon.isNull());
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

bool IconLineEdit::iconHint() const {
    return leadingIconHint() && trailingIconHint();
}

void IconLineEdit::setIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::leadingIconHint(), enabled);
                overrides.setProperty(StylePropertyNames::trailingIconHint(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle(false);
}

bool IconLineEdit::leadingIconHint() const {
    return d->m_leadingButton->iconHint();
}

void IconLineEdit::setLeadingIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::leadingIconHint(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle(false);
}

bool IconLineEdit::trailingIconHint() const {
    return d->m_trailingButton->iconHint();
}

void IconLineEdit::setTrailingIconHint(bool enabled) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::trailingIconHint(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle(false);
}

QSize IconLineEdit::leadingIconSize() const {
    return d->m_leadingIconSize;
}

void IconLineEdit::setLeadingIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_leadingIconSize == bounded)
        return;
    d->m_leadingIconSize = bounded;
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

QSize IconLineEdit::trailingIconSize() const {
    return d->m_trailingIconSize;
}

void IconLineEdit::setTrailingIconSize(const QSize& size) {
    const QSize bounded(qMax(1, size.width()), qMax(1, size.height()));
    if (d->m_trailingIconSize == bounded)
        return;
    d->m_trailingIconSize = bounded;
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

bool IconLineEdit::leadingIconVisible() const {
    return d->m_leadingVisible;
}

void IconLineEdit::setLeadingIconVisible(bool visible) {
    d->m_leadingVisible = visible;
    d->m_leadingButton->setVisible(visible && !d->m_leadingIcon.isNull());
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

bool IconLineEdit::trailingIconVisible() const {
    return d->m_trailingVisible;
}

void IconLineEdit::setTrailingIconVisible(bool visible) {
    d->m_trailingVisible = visible;
    d->m_trailingButton->setVisible(visible && !d->m_trailingIcon.isNull());
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (selfGuard)
        updateGeometry();
}

double IconLineEdit::leadingIconRotation() const {
    return d->m_leadingButton->embeddedIconRotation();
}

void IconLineEdit::setLeadingIconRotation(double degrees) {
    d->m_leadingButton->setEmbeddedIconRotation(degrees);
}

double IconLineEdit::leadingIconRotationSpeed() const {
    return d->m_leadingButton->embeddedIconRotationSpeed();
}

void IconLineEdit::setLeadingIconRotationSpeed(double revolutionsPerSecond) {
    d->m_leadingButton->setEmbeddedIconRotationSpeed(revolutionsPerSecond);
}

bool IconLineEdit::leadingIconRotating() const {
    return d->m_leadingButton->embeddedIconRotating();
}

void IconLineEdit::setLeadingIconRotating(bool rotating) {
    d->m_leadingButton->setEmbeddedIconRotating(rotating);
}

double IconLineEdit::trailingIconRotation() const {
    return d->m_trailingButton->embeddedIconRotation();
}

void IconLineEdit::setTrailingIconRotation(double degrees) {
    d->m_trailingButton->setEmbeddedIconRotation(degrees);
}

double IconLineEdit::trailingIconRotationSpeed() const {
    return d->m_trailingButton->embeddedIconRotationSpeed();
}

void IconLineEdit::setTrailingIconRotationSpeed(double revolutionsPerSecond) {
    d->m_trailingButton->setEmbeddedIconRotationSpeed(revolutionsPerSecond);
}

bool IconLineEdit::trailingIconRotating() const {
    return d->m_trailingButton->embeddedIconRotating();
}

void IconLineEdit::setTrailingIconRotating(bool rotating) {
    d->m_trailingButton->setEmbeddedIconRotating(rotating);
}

int IconLineEdit::iconSpacing() const {
    return d->m_iconSpacing;
}

void IconLineEdit::setIconSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::iconSpacing(), clamped);
            },
            false);
    }
    d->m_iconSpacing = clamped;
    QPointer<IconLineEdit> selfGuard(this);
    updateContentMargins();
    if (!selfGuard)
        return;
    updateGeometry();
    recomputeLocalResolvedStyle(false);
}

QColor IconLineEdit::leadingIconNormalColor() const {
    return d->m_leadingButton->contentNormal();
}

void IconLineEdit::setLeadingIconNormalColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::leadingIconColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::leadingIconColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconHoverColor() const {
    return d->m_leadingButton->contentHover();
}

void IconLineEdit::setLeadingIconHoverColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::leadingIconHoverColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::leadingIconHoverColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconPressedColor() const {
    return d->m_leadingButton->contentPressed();
}

void IconLineEdit::setLeadingIconPressedColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::leadingIconPressedColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::leadingIconPressedColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconDisabledColor() const {
    return d->m_leadingButton->contentDisabled();
}

void IconLineEdit::setLeadingIconDisabledColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::leadingIconDisabledColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::leadingIconDisabledColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconBackgroundHover() const {
    return d->m_leadingButton->backgroundColor(ButtonState::Hover);
}

void IconLineEdit::setLeadingIconBackgroundHover(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::leadingIconHoverBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconBackgroundPressed() const {
    return d->m_leadingButton->backgroundColor(ButtonState::Pressed);
}

void IconLineEdit::setLeadingIconBackgroundPressed(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::leadingIconPressedBackground(), color);
                else
                    overrides.clearProperty(StylePropertyNames::leadingIconPressedBackground());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::leadingIconBackgroundDisabled() const {
    const QColor color = d->m_leadingButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void IconLineEdit::setLeadingIconBackgroundDisabled(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::leadingIconDisabledBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconNormalColor() const {
    return d->m_trailingButton->contentNormal();
}

void IconLineEdit::setTrailingIconNormalColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::trailingIconColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::trailingIconColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconHoverColor() const {
    return d->m_trailingButton->contentHover();
}

void IconLineEdit::setTrailingIconHoverColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::trailingIconHoverColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::trailingIconHoverColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconPressedColor() const {
    return d->m_trailingButton->contentPressed();
}

void IconLineEdit::setTrailingIconPressedColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::trailingIconPressedColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::trailingIconPressedColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconDisabledColor() const {
    return d->m_trailingButton->contentDisabled();
}

void IconLineEdit::setTrailingIconDisabledColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::trailingIconDisabledColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::trailingIconDisabledColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconBackgroundHover() const {
    return d->m_trailingButton->backgroundColor(ButtonState::Hover);
}

void IconLineEdit::setTrailingIconBackgroundHover(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::trailingIconHoverBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconBackgroundPressed() const {
    return d->m_trailingButton->backgroundColor(ButtonState::Pressed);
}

void IconLineEdit::setTrailingIconBackgroundPressed(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::trailingIconPressedBackground(), color);
                else
                    overrides.clearProperty(StylePropertyNames::trailingIconPressedBackground());
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

QColor IconLineEdit::trailingIconBackgroundDisabled() const {
    const QColor color = d->m_trailingButton->backgroundColor(ButtonState::Disabled);
    return color.isValid() ? color : QColor(Qt::transparent);
}

void IconLineEdit::setTrailingIconBackgroundDisabled(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !isApplyingTheme()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::trailingIconDisabledBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!isVisible());
}

HoverIconButton* IconLineEdit::leadingButton() const {
    return d->m_leadingButton;
}

HoverIconButton* IconLineEdit::trailingButton() const {
    return d->m_trailingButton;
}

void IconLineEdit::setAnimationDuration(int duration) {
    LineEdit::setAnimationDuration(duration);
}

void IconLineEdit::setEasingCurve(QEasingCurve::Type curve) {
    LineEdit::setEasingCurve(curve);
}

void IconLineEdit::clearIconSpacingOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::iconSpacing()); }, true);
    }
}

void IconLineEdit::clearLeadingIconHintOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::leadingIconHint()); }, true);
    }
}

void IconLineEdit::clearTrailingIconHintOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::trailingIconHint()); }, true);
    }
}

void IconLineEdit::clearLeadingIconColorsOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) {
                overrides.clearProperty(StylePropertyNames::leadingIconColor());
                overrides.clearProperty(StylePropertyNames::leadingIconHoverColor());
                overrides.clearProperty(StylePropertyNames::leadingIconPressedColor());
                overrides.clearProperty(StylePropertyNames::leadingIconDisabledColor());
                overrides.clearProperty(StylePropertyNames::leadingIconHoverBackground());
                overrides.clearProperty(StylePropertyNames::leadingIconPressedBackground());
                overrides.clearProperty(StylePropertyNames::leadingIconDisabledBackground());
            },
            true);
    }
}

void IconLineEdit::clearTrailingIconColorsOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) {
                overrides.clearProperty(StylePropertyNames::trailingIconColor());
                overrides.clearProperty(StylePropertyNames::trailingIconHoverColor());
                overrides.clearProperty(StylePropertyNames::trailingIconPressedColor());
                overrides.clearProperty(StylePropertyNames::trailingIconDisabledColor());
                overrides.clearProperty(StylePropertyNames::trailingIconHoverBackground());
                overrides.clearProperty(StylePropertyNames::trailingIconPressedBackground());
                overrides.clearProperty(StylePropertyNames::trailingIconDisabledBackground());
            },
            true);
    }
}

QSize IconLineEdit::sizeHint() const {
    const QSize baseHint = LineEdit::sizeHint();
    if (!baseHint.isValid())
        return baseHint;
    return expandHintForIcons(baseHint);
}

QSize IconLineEdit::minimumSizeHint() const {
    const QSize baseHint = LineEdit::minimumSizeHint();
    if (!baseHint.isValid())
        return baseHint;
    return expandHintForIcons(baseHint);
}

QSize IconLineEdit::expandHintForIcons(QSize hint) const {
    const QMargins extra = rendererInsets();
    int iconHeight = 0;
    int leadingWidth = contentPadding();
    int trailingWidth = contentPadding();
    if (d->m_leadingVisible && !d->m_leadingIcon.isNull()) {
        iconHeight = qMax(iconHeight, qMax(d->m_leadingIconSize.width(), d->m_leadingIconSize.height()));
        leadingWidth += d->m_leadingIconSize.width() + d->m_iconSpacing;
    }
    if (d->m_trailingVisible && !d->m_trailingIcon.isNull()) {
        iconHeight = qMax(iconHeight, qMax(d->m_trailingIconSize.width(), d->m_trailingIconSize.height()));
        trailingWidth += d->m_trailingIconSize.width() + d->m_iconSpacing;
    }
    const QMargins currentMargins = textMargins();
    const int desiredHorizontal = leadingWidth + trailingWidth + extra.left() + extra.right();
    const int extraWidth = desiredHorizontal - (currentMargins.left() + currentMargins.right());
    if (extraWidth > 0)
        hint.setWidth(hint.width() + extraWidth);
    if (iconHeight > 0)
        hint.setHeight(qMax(hint.height(), iconHeight + iconButtonPadding + iconButtonVerticalClearance + extra.top() + extra.bottom()));
    return hint;
}

void IconLineEdit::resizeEvent(QResizeEvent* event) {
    QPointer<IconLineEdit> selfGuard(this);
    LineEdit::resizeEvent(event);
    if (selfGuard)
        updateContentMargins();
}

bool IconLineEdit::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<IconLineEdit> selfGuard(this);
    const bool handled = LineEdit::event(event);
    if (!selfGuard)
        return handled;
    if (eventType == QEvent::LayoutDirectionChange && d->m_leadingButton && d->m_trailingButton) {
        updateContentMargins();
    }
    return handled;
}

QSize IconLineEdit::effectiveIconSize(const QSize& requested) const {
    const QMargins extra = rendererInsets();
    const int available = qMax(0, height() - extra.top() - extra.bottom() - iconButtonPadding - iconButtonVerticalClearance);
    if (available == 0)
        return QSize(0, 0);
    if (requested.width() <= available && requested.height() <= available)
        return requested;
    const QSize scaled = requested.scaled(available, available, Qt::KeepAspectRatio);
    return QSize(qMax(1, scaled.width()), qMax(1, scaled.height()));
}

void IconLineEdit::updateIconGeometry() {
    const QMargins extra = rendererInsets();
    const int innerHeight = qMax(0, height() - extra.top() - extra.bottom());
    const QSize sizes[] = {effectiveIconSize(d->m_leadingIconSize), effectiveIconSize(d->m_trailingIconSize)};
    HoverIconButton* buttons[] = {d->m_leadingButton, d->m_trailingButton};
    for (int i = 0; i < 2; ++i) {
        const QSize iconSize = sizes[i];
        const int desiredSide = qMax(iconSize.width(), iconSize.height()) + iconButtonPadding;
        const int buttonWidth = qMin(desiredSide, iconSize.width() + 2 * contentPadding());
        const int buttonHeight = qMin(desiredSide, qMax(0, innerHeight - iconButtonVerticalClearance));
        const int inset = (buttonWidth - iconSize.width()) / 2;
        const bool onLeft = (i == 0) == (layoutDirection() == Qt::LeftToRight);
        const int x = onLeft
            ? contentPadding() + extra.left() - inset
            : width() - contentPadding() - extra.right() - iconSize.width() - inset;
        const int y = extra.top() + (innerHeight - buttonHeight) / 2;
        buttons[i]->setIconSize(iconSize);
        buttons[i]->setGeometry(x, y, buttonWidth, buttonHeight);
    }
}

void IconLineEdit::updateContentMargins() {
    if (d->m_leadingButton && d->m_trailingButton)
        updateIconGeometry();
    const QMargins extra = rendererInsets();
    const QSize leadingSize = effectiveIconSize(d->m_leadingIconSize);
    const QSize trailingSize = effectiveIconSize(d->m_trailingIconSize);
    const int leadingMargin = contentPadding() + (d->m_leadingButton && !d->m_leadingButton->isHidden() ? leadingSize.width() + d->m_iconSpacing : 0);
    const int trailingMargin = contentPadding() + (d->m_trailingButton && !d->m_trailingButton->isHidden() ? trailingSize.width() + d->m_iconSpacing : 0);
    if (layoutDirection() == Qt::RightToLeft) {
        setTextMargins(trailingMargin + extra.left(), extra.top(), leadingMargin + extra.right(), extra.bottom());
    } else {
        setTextMargins(leadingMargin + extra.left(), extra.top(), trailingMargin + extra.right(), extra.bottom());
    }
}

} // namespace animatedwidgets

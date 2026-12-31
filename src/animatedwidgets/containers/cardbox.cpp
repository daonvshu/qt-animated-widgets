#include "animatedwidgets/containers/cardbox.h"

#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QLayout>
#include <QtMath>

namespace animatedwidgets {

struct CardBox::Private {
    SurfaceFill m_backgroundFill = SurfaceFill::solid(Qt::white);
    SurfaceFill m_activeBackgroundFill = SurfaceFill::solid(Qt::white);
    SurfaceFillPainter::Cache m_fillCache;
    QColor m_borderColor = QColor(QStringLiteral("#e2e6ec"));
    QColor m_activeBorderColor = QColor(QStringLiteral("#e2e6ec"));
    int m_borderWidth = 1;
    int m_activeBorderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 12;
    int m_contentPadding = 16;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
};

CardBox::CardBox(QWidget* parent)
    : ShadowWidget(parent, true)
    , d(new Private)
{
    setAutoExpandShadowSize(false);
    setAutoAdjustShadowPosition(false);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    ShadowWidget::setShadowCornerRadius(d->m_cornerRadius);
    ShadowWidget::setShadowColor(QColor(15, 23, 42, 36));
    ShadowWidget::setShadowRadius(14);
    ShadowWidget::setShadowOffset(QPoint(0, 0));
    updateShadowLayoutMargins();
    initThemeBinding();
    if (ThemeBinding* binding = mutableThemeBinding()) {
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }
}

CardBox::~CardBox() = default;

QString CardBox::backgroundColor() const {
    return d->m_backgroundFill.toCssString();
}

QColor CardBox::backgroundColorValue() const {
    return d->m_backgroundFill.type() == SurfaceFill::Type::Solid ? d->m_backgroundFill.solidColor() : QColor();
}

void CardBox::setBackgroundColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setBackgroundFill(fill);
}

void CardBox::setBackgroundColor(const QColor& color) {
    setBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill CardBox::backgroundFill() const {
    return d->m_backgroundFill;
}

void CardBox::setBackgroundFill(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(), fill);
}

SurfaceFill CardBox::resolvedBackgroundFill(StateSet states) const {
    if (d->m_hasResolvedStyle)
        return d->m_resolvedStyle.backgroundFill(states);
    return d->m_backgroundFill;
}

void CardBox::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [normalized, fill](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::backgroundColor(),
                                               QVariant::fromValue(fill));
            },
            false);
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }

    if (normalized.isEmpty())
        d->m_backgroundFill = fill;

    const SurfaceFill nextActive = d->m_hasResolvedStyle
        ? d->m_resolvedStyle.backgroundFill(currentStyleStates())
        : d->m_backgroundFill;
    if (!ResolvedSurface::fillsEqual(d->m_activeBackgroundFill, nextActive)) {
        d->m_activeBackgroundFill = nextActive;
        d->m_fillCache.clear();
        update();
    }
}

QColor CardBox::borderColor() const {
    return d->m_borderColor;
}

void CardBox::setBorderColor(const QColor& color) {
    setBorderColor(StateSet(), color);
}

QColor CardBox::resolvedBorderColor(StateSet states) const {
    if (d->m_hasResolvedStyle) {
        const QColor resolved = d->m_resolvedStyle.borderColor(states);
        if (resolved.isValid())
            return resolved;
    }
    return d->m_borderColor;
}

void CardBox::setBorderColor(StateSet states, const QColor& color) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [normalized, color](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::borderColor(), color);
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::borderColor(), color);
            },
            false);
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }

    if (normalized.isEmpty())
        d->m_borderColor = color;

    const QColor nextActive = resolvedBorderColor(currentStyleStates());
    if (d->m_activeBorderColor != nextActive) {
        d->m_activeBorderColor = nextActive;
        update();
    }
}

int CardBox::borderWidth() const {
    return d->m_borderWidth;
}

void CardBox::setBorderWidth(int width) {
    setBorderWidth(StateSet(), width);
}

int CardBox::resolvedBorderWidth(StateSet states) const {
    if (d->m_hasResolvedStyle)
        return qMax(0, qRound(d->m_resolvedStyle.borderWidth(states, qreal(d->m_borderWidth))));
    return d->m_borderWidth;
}

void CardBox::setBorderWidth(StateSet states, int width) {
    const int bounded = qMax(0, width);
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [normalized, bounded](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::borderWidth(), qreal(bounded));
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::borderWidth(), qreal(bounded));
            },
            false);
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }

    if (normalized.isEmpty())
        d->m_borderWidth = bounded;

    const int nextActive = resolvedBorderWidth(currentStyleStates());
    if (d->m_activeBorderWidth != nextActive) {
        d->m_activeBorderWidth = nextActive;
        updateShadowLayoutMargins();
        updateGeometry();
        update();
    }
}

bool CardBox::isBorderVisible() const {
    return d->m_borderVisible;
}

void CardBox::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

int CardBox::cornerRadius() const {
    return d->m_cornerRadius;
}

void CardBox::setCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::cornerRadius(), bounded);
            },
            false);
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }
    if (d->m_cornerRadius == bounded)
        return;
    d->m_cornerRadius = bounded;
    ShadowWidget::setShadowCornerRadius(bounded);
    update();
}

int CardBox::contentPadding() const {
    return d->m_contentPadding;
}

void CardBox::setContentPadding(int padding) {
    const int bounded = qMax(0, padding);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::contentPadding(), bounded);
            },
            false);
        d->m_resolvedStyle = binding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }
    if (d->m_contentPadding == bounded)
        return;
    d->m_contentPadding = bounded;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
}

QColor CardBox::shadowColor() const {
    return ShadowWidget::shadowColor();
}

void CardBox::setShadowColor(const QColor& color) {
    ShadowWidget::setShadowColor(color);
}

int CardBox::shadowRadius() const {
    return ShadowWidget::shadowRadius();
}

void CardBox::setShadowRadius(int radius) {
    ShadowWidget::setShadowRadius(radius);
    updateGeometry();
}

int CardBox::shadowOffsetX() const {
    return shadowOffset().x();
}

void CardBox::setShadowOffsetX(int x) {
    setShadowOffset(QPoint(x, shadowOffset().y()));
}

int CardBox::shadowOffsetY() const {
    return shadowOffset().y();
}

void CardBox::setShadowOffsetY(int y) {
    setShadowOffset(QPoint(shadowOffset().x(), y));
}

QRect CardBox::contentRect() const {
    const QMargins margins = shadowMargins();
    return rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
}

QSize CardBox::sizeHint() const {
    if (!ensureThemeCurrent(true))
        return {};
    if (layout())
        return ShadowWidget::sizeHint();
    const QMargins margins = effectiveContentsMargins();
    return QSize(220 + margins.left() + margins.right(), 140 + margins.top() + margins.bottom());
}

QSize CardBox::minimumSizeHint() const {
    if (!ensureThemeCurrent(true))
        return {};
    if (layout())
        return ShadowWidget::minimumSizeHint();
    const QMargins margins = effectiveContentsMargins();
    return QSize(margins.left() + margins.right() + 2 * d->m_cornerRadius,
                 margins.top() + margins.bottom() + 2 * d->m_cornerRadius);
}

void CardBox::clearBackgroundOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::backgroundColor());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::backgroundColor());
            },
            true);
    }
}

void CardBox::clearBorderOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderColor());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::borderColor());
            },
            true);
    }
}

void CardBox::clearCornerRadiusOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); },
            true);
    }
}

void CardBox::clearBorderWidthOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, StateSet(StyleState::Disabled));
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderWidth());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::borderWidth());
            },
            true);
    }
}

void CardBox::clearContentPaddingOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::contentPadding()); },
            true);
    }
}

WidgetThemeSpec CardBox::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("CardBox"), QStringLiteral("ShadowWidget")};
    spec.handlesShadowBuiltIn = true;
    spec.supportedStates = StateSet(StyleState::Disabled);
    spec.semanticBindings = StyleResolverV2::standardContainerBindings(QStringLiteral("CardBox"));
    spec.derivableProperties = QStringList{StylePropertyNames::backgroundColor()};
    spec.stateProperties = QStringList{
        StylePropertyNames::backgroundColor(),
        StylePropertyNames::borderColor(),
        StylePropertyNames::borderWidth()
    };
    return spec;
}

QString CardBox::themeFamily() const {
    return QStringLiteral("card");
}

void CardBox::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    defaults.style.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(d->m_backgroundFill));
    defaults.style.setProperty(StylePropertyNames::borderColor(), d->m_borderColor);
    defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(d->m_borderWidth));
    defaults.style.setProperty(StylePropertyNames::cornerRadius(), d->m_cornerRadius);
    defaults.style.setProperty(StylePropertyNames::contentPadding(), d->m_contentPadding);
}

void CardBox::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    d->m_resolvedStyle = target;
    d->m_hasResolvedStyle = true;
    const StateSet activeStates = currentStyleStates();

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
        d->m_backgroundFill = target.backgroundFill();
        const SurfaceFill nextActive = target.backgroundFill(activeStates);
        if (!ResolvedSurface::fillsEqual(d->m_activeBackgroundFill, nextActive)) {
            d->m_activeBackgroundFill = nextActive;
            d->m_fillCache.clear();
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Color)) {
        const QColor nextNormalBorder = target.borderColor();
        if (nextNormalBorder.isValid())
            d->m_borderColor = nextNormalBorder;
        const QColor nextActiveBorder = target.borderColor(activeStates);
        const QColor resolvedActiveBorder = nextActiveBorder.isValid() ? nextActiveBorder : d->m_borderColor;
        if (d->m_activeBorderColor != resolvedActiveBorder) {
            d->m_activeBorderColor = resolvedActiveBorder;
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Geometry)) {
        d->m_borderWidth = qMax(0, qRound(target.borderWidth({}, qreal(d->m_borderWidth))));
        const int nextActiveBorderWidth = qMax(0, qRound(target.borderWidth(activeStates, qreal(d->m_borderWidth))));
        if (d->m_activeBorderWidth != nextActiveBorderWidth) {
            d->m_activeBorderWidth = nextActiveBorderWidth;
            geometryChanged = true;
            visualChanged = true;
        }

        const int nextRadius = qMax(0, target.cornerRadius(d->m_cornerRadius));
        if (d->m_cornerRadius != nextRadius) {
            d->m_cornerRadius = nextRadius;
            ShadowWidget::setShadowCornerRadius(nextRadius);
            geometryChanged = true;
            visualChanged = true;
        }

        const int nextPadding = qMax(0, target.contentPadding(d->m_contentPadding));
        if (d->m_contentPadding != nextPadding) {
            d->m_contentPadding = nextPadding;
            geometryChanged = true;
            visualChanged = true;
        }
    }
}

void CardBox::onThemeEnabledChanged() {
    if (!d->m_hasResolvedStyle)
        return;

    const StateSet activeStates = currentStyleStates();
    bool geometryChanged = false;
    bool visualChanged = false;

    const SurfaceFill nextFill = d->m_resolvedStyle.backgroundFill(activeStates);
    if (!ResolvedSurface::fillsEqual(d->m_activeBackgroundFill, nextFill)) {
        d->m_activeBackgroundFill = nextFill;
        d->m_fillCache.clear();
        visualChanged = true;
    }

    const QColor nextBorder = resolvedBorderColor(activeStates);
    if (d->m_activeBorderColor != nextBorder) {
        d->m_activeBorderColor = nextBorder;
        visualChanged = true;
    }

    const int nextBorderWidth = resolvedBorderWidth(activeStates);
    if (d->m_activeBorderWidth != nextBorderWidth) {
        d->m_activeBorderWidth = nextBorderWidth;
        geometryChanged = true;
        visualChanged = true;
    }

    if (geometryChanged) {
        updateShadowLayoutMargins();
        updateGeometry();
    }
    if (visualChanged)
        update();
}

QMargins CardBox::effectiveContentsMargins() const {
    const QMargins shadow = shadowMargins();
    const QMargins extra = rendererInsets();
    const int inset = d->m_contentPadding + (d->m_borderVisible ? d->m_activeBorderWidth : 0);
    return QMargins(shadow.left() + inset + extra.left(), shadow.top() + inset + extra.top(),
                    shadow.right() + inset + extra.right(), shadow.bottom() + inset + extra.bottom());
}

qreal CardBox::glassEdgeHighlightBorderWidth() const {
    return d->m_borderVisible && d->m_activeBorderWidth > 0 ? qreal(d->m_activeBorderWidth) : 1.0;
}

void CardBox::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    ShadowWidget::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Card;
    option.borderWidth = d->m_activeBorderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_contentPadding;
}

void CardBox::initPaintOption(ShadowSurfacePaintOption& option) const {
    ShadowWidget::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_activeBackgroundFill;
    option.surface.border = d->m_activeBorderColor;
    option.surface.drawBorder = d->m_borderVisible && d->m_activeBorderWidth > 0;
}

SurfaceFillPainter::Cache* CardBox::surfaceFillCache() const {
    return &d->m_fillCache;
}

} // namespace animatedwidgets

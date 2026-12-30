#include "animatedwidgets/containers/cardbox.h"

#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QLayout>
#include <QtMath>

namespace animatedwidgets {

struct CardBox::Private {
    SurfaceFill m_backgroundFill = SurfaceFill::solid(Qt::white);
    SurfaceFillPainter::Cache m_fillCache;
    QColor m_borderColor = QColor(QStringLiteral("#e2e6ec"));
    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 12;
    int m_contentPadding = 16;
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
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [fill](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            },
            false);
    }
    if (d->m_backgroundFill == fill)
        return;
    d->m_backgroundFill = fill;
    d->m_fillCache.clear();
    update();
}

QColor CardBox::borderColor() const {
    return d->m_borderColor;
}

void CardBox::setBorderColor(const QColor& color) {
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderColor(), color);
            },
            false);
    }
    if (d->m_borderColor == color)
        return;
    d->m_borderColor = color;
    update();
}

int CardBox::borderWidth() const {
    return d->m_borderWidth;
}

void CardBox::setBorderWidth(int width) {
    const int bounded = qMax(0, width);
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        binding->editExplicitOverrides(
            [bounded](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderWidth(), qreal(bounded));
            },
            false);
    }
    if (d->m_borderWidth == bounded)
        return;
    d->m_borderWidth = bounded;
    updateShadowLayoutMargins();
    updateGeometry();
    update();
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

void CardBox::clearBackgroundOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::backgroundColor()); },
            true);
    }
}

void CardBox::clearBorderOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::borderColor()); },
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

void CardBox::clearBorderWidthOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::borderWidth()); },
            true);
    }
}

QString CardBox::themeFamily() const {
    return QStringLiteral("card");
}

void CardBox::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    defaults.style.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(d->m_backgroundFill));
    defaults.style.setProperty(StylePropertyNames::borderColor(), d->m_borderColor);
    defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(d->m_borderWidth));
    defaults.style.setProperty(StylePropertyNames::cornerRadius(), d->m_cornerRadius);
}

void CardBox::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
        const SurfaceFill nextFill = target.backgroundFill();
        if (!ResolvedSurface::fillsEqual(d->m_backgroundFill, nextFill)) {
            d->m_backgroundFill = nextFill;
            d->m_fillCache.clear();
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Color)) {
        const QColor nextBorder = target.borderColor();
        if (nextBorder.isValid() && d->m_borderColor != nextBorder) {
            d->m_borderColor = nextBorder;
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Geometry)) {
        const int nextBorderWidth = qMax(0, qRound(target.borderWidth({}, qreal(d->m_borderWidth))));
        if (d->m_borderWidth != nextBorderWidth) {
            d->m_borderWidth = nextBorderWidth;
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
    }
}

QMargins CardBox::effectiveContentsMargins() const {
    const QMargins shadow = shadowMargins();
    const QMargins extra = rendererInsets();
    const int inset = d->m_contentPadding + (d->m_borderVisible ? d->m_borderWidth : 0);
    return QMargins(shadow.left() + inset + extra.left(), shadow.top() + inset + extra.top(),
                    shadow.right() + inset + extra.right(), shadow.bottom() + inset + extra.bottom());
}

qreal CardBox::glassEdgeHighlightBorderWidth() const {
    return d->m_borderVisible && d->m_borderWidth > 0 ? qreal(d->m_borderWidth) : 1.0;
}

void CardBox::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    ShadowWidget::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Card;
    option.borderWidth = d->m_borderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_contentPadding;
}

void CardBox::initPaintOption(ShadowSurfacePaintOption& option) const {
    ShadowWidget::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_backgroundFill;
    option.surface.border = d->m_borderColor;
    option.surface.drawBorder = d->m_borderVisible && d->m_borderWidth > 0;
}

SurfaceFillPainter::Cache* CardBox::surfaceFillCache() const {
    return &d->m_fillCache;
}

} // namespace animatedwidgets

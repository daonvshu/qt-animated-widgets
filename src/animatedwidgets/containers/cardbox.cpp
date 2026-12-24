#include "animatedwidgets/containers/cardbox.h"

#include "animatedwidgets/effects/internal/pipelineeffectutils.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QLayout>
#include <QtMath>

namespace animatedwidgets {

namespace {

class CardSheenTriggerUtils final {
public:
    static QString toString(SheenEffect::Trigger trigger) {
        switch (trigger) {
            case SheenEffect::Trigger::Manual:
                return QStringLiteral("Manual");
            case SheenEffect::Trigger::Loop:
                return QStringLiteral("Loop");
            case SheenEffect::Trigger::OnHover:
                break;
        }
        return QStringLiteral("OnHover");
    }

    static SheenEffect::Trigger fromVariant(const QVariant& value) {
        if (value.userType() == QMetaType::QString) {
            const QString key = value.toString();
            if (key == QLatin1String("Manual"))
                return SheenEffect::Trigger::Manual;
            if (key == QLatin1String("Loop"))
                return SheenEffect::Trigger::Loop;
            return SheenEffect::Trigger::OnHover;
        }
        const int code = value.toInt();
        if (code == int(SheenEffect::Trigger::Manual))
            return SheenEffect::Trigger::Manual;
        if (code == int(SheenEffect::Trigger::Loop))
            return SheenEffect::Trigger::Loop;
        return SheenEffect::Trigger::OnHover;
    }
};

} // namespace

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
            [fill](StyleRulePatch& patch) { patch.surface().background.normal = fill; }, false);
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
            [color](StyleRulePatch& patch) { patch.surface().border.normal = color; }, false);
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
            [bounded](StyleRulePatch& patch) { patch.surface().borderWidth = qreal(bounded); }, false);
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
            [bounded](StyleRulePatch& patch) { patch.surface().cornerRadius = bounded; }, false);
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

bool CardBox::isSheenEnabled() const {
    return isManagedEffectEnabled(SheenEffect::staticEffectId());
}

void CardBox::setSheenEnabled(bool enabled) {
    setManagedEffectEnabled(SheenEffect::staticEffectId(), enabled);
}

SheenEffect::Trigger CardBox::sheenTrigger() const {
    return CardSheenTriggerUtils::fromVariant(managedEffectProperty(
        SheenEffect::staticEffectId(), QStringLiteral("trigger"),
        CardSheenTriggerUtils::toString(SheenEffect::defaultTrigger())));
}

void CardBox::setSheenTrigger(SheenEffect::Trigger trigger) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("trigger"),
                             CardSheenTriggerUtils::toString(trigger));
}

QColor CardBox::sheenColor() const {
    return managedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("color"),
                                 SheenEffect::defaultColor())
        .value<QColor>();
}

void CardBox::setSheenColor(const QColor& color) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("color"), color);
}

double CardBox::sheenAngle() const {
    return managedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("angle"),
                                 SheenEffect::defaultAngle())
        .toDouble();
}

void CardBox::setSheenAngle(double degrees) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("angle"), degrees);
}

double CardBox::sheenWidth() const {
    return managedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("width"),
                                 SheenEffect::defaultWidth())
        .toDouble();
}

void CardBox::setSheenWidth(double normalizedWidth) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("width"), normalizedWidth);
}

int CardBox::sheenDuration() const {
    return managedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("duration"),
                                 SheenEffect::defaultDuration())
        .toInt();
}

void CardBox::setSheenDuration(int milliseconds) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("duration"), milliseconds);
}

int CardBox::sheenInterval() const {
    return managedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("interval"),
                                 SheenEffect::defaultInterval())
        .toInt();
}

void CardBox::setSheenInterval(int milliseconds) {
    setManagedEffectProperty(SheenEffect::staticEffectId(), QStringLiteral("interval"), milliseconds);
}

bool CardBox::isSpotlightEnabled() const {
    return isManagedEffectEnabled(SpotlightEffect::staticEffectId());
}

void CardBox::setSpotlightEnabled(bool enabled) {
    setManagedEffectEnabled(SpotlightEffect::staticEffectId(), enabled);
}

QColor CardBox::spotlightColor() const {
    return managedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("color"),
                                 SpotlightEffect::defaultColor())
        .value<QColor>();
}

void CardBox::setSpotlightColor(const QColor& color) {
    setManagedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("color"), color);
}

double CardBox::spotlightRadius() const {
    return managedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("radius"),
                                 SpotlightEffect::defaultRadius())
        .toDouble();
}

void CardBox::setSpotlightRadius(double radius) {
    setManagedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("radius"), radius);
}

bool CardBox::spotlightBorderHighlight() const {
    return managedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("borderHighlight"),
                                 SpotlightEffect::defaultBorderHighlight())
        .toBool();
}

void CardBox::setSpotlightBorderHighlight(bool enabled) {
    setManagedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("borderHighlight"), enabled);
}

QColor CardBox::spotlightBorderColor() const {
    return managedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("borderColor"),
                                 SpotlightEffect::defaultBorderColor())
        .value<QColor>();
}

void CardBox::setSpotlightBorderColor(const QColor& color) {
    setManagedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("borderColor"), color);
}

int CardBox::spotlightFadeDuration() const {
    return managedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("fadeDuration"),
                                 SpotlightEffect::defaultFadeDuration())
        .toInt();
}

void CardBox::setSpotlightFadeDuration(int milliseconds) {
    setManagedEffectProperty(SpotlightEffect::staticEffectId(), QStringLiteral("fadeDuration"), milliseconds);
}

void CardBox::playSheen() {
    PipelineEffectUtils::playSheen(surfacePipeline());
}

void CardBox::stopSheen() {
    PipelineEffectUtils::stopSheen(surfacePipeline());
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
            [](StyleRulePatch& patch) { patch.surface().background.normal = StylePatchValue<SurfaceFill>::inherit(); },
            true);
    }
}

void CardBox::clearBorderOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().border.normal = StylePatchValue<QColor>::inherit(); },
            true);
    }
}

void CardBox::clearCornerRadiusOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().cornerRadius = StylePatchValue<int>::inherit(); },
            true);
    }
}

void CardBox::clearBorderWidthOverride() {
    if (ThemeBinding* binding = mutableThemeBinding()) {
        binding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().borderWidth = StylePatchValue<qreal>::inherit(); },
            true);
    }
}

QString CardBox::themeFamily() const {
    return QStringLiteral("card");
}

void CardBox::captureSurfaceThemeDefaults(ResolvedStyle& defaults) const {
    defaults.surface.background.normal = d->m_backgroundFill;
    defaults.surface.border.normal = d->m_borderColor;
    defaults.surface.borderWidth = qreal(d->m_borderWidth);
    defaults.surface.cornerRadius = d->m_cornerRadius;
}

void CardBox::applySurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
                                bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
        if (!ResolvedSurface::fillsEqual(d->m_backgroundFill, target.surface.background.normal)) {
            d->m_backgroundFill = target.surface.background.normal;
            d->m_fillCache.clear();
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Color)) {
        if (d->m_borderColor != target.surface.border.normal) {
            d->m_borderColor = target.surface.border.normal;
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.borderWidth.has_value()) {
        const int nextBorderWidth = qMax(0, qRound(target.surface.borderWidth));
        if (d->m_borderWidth != nextBorderWidth) {
            d->m_borderWidth = nextBorderWidth;
            geometryChanged = true;
            visualChanged = true;
        }
    }

    if (forceFullSync || diff.cornerRadius.has_value()) {
        const int nextRadius = qMax(0, target.surface.cornerRadius);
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

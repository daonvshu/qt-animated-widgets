#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/switches/internal/switchstylepainter.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QShowEvent>
#include <QtMath>

#include <memory>

namespace animatedwidgets {

struct Switch::Private {
    IconSpin m_iconSpin;

    explicit Private(Switch* owner)
        : m_position(owner)
        , m_trackFill(owner)
        , m_thumbFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return owner->currentGeometry().trackRect;
            });
        });
    }

    SurfaceFill m_uncheckedTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#c8ccd4")));
    SurfaceFill m_checkedTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    SurfaceFill m_disabledTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#e5e7eb")));
    SurfaceFill m_uncheckedThumbFill = SurfaceFill::solid(Qt::white);
    SurfaceFill m_checkedThumbFill = SurfaceFill::solid(Qt::white);
    SurfaceFill m_disabledThumbFill = SurfaceFill::solid(QColor(QStringLiteral("#a8adb7")));
    QSize m_trackSize = QSize(44, 24);
    int m_thumbMargin = 3;
    int m_handleRadius = 0;
    QIcon m_handleIcon;
    bool m_handleIconVisible = true;
    double m_handleIconRotation = 0.0;
    bool m_iconHint = false;
    int m_textSpacing = 8;
    Qt::Alignment m_contentAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    ValueTransition m_position;
    SurfaceFillTransition m_trackFill;
    SurfaceFillTransition m_thumbFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;

    SurfaceFill resolveTrackFill(bool enabled, bool checked) const {
        const SurfaceFill base = checked
            ? (!m_checkedTrackFill.isEmpty() ? m_checkedTrackFill
                                             : (!m_uncheckedTrackFill.isEmpty() ? m_uncheckedTrackFill.adjusted(115) : SurfaceFill::none()))
            : m_uncheckedTrackFill;
        if (!enabled) {
            if (!m_disabledTrackFill.isEmpty())
                return m_disabledTrackFill;
            return !base.isEmpty() ? base.adjusted(100, 0.45) : SurfaceFill::none();
        }
        return base;
    }

    SurfaceFill resolveThumbFill(bool enabled, bool checked) const {
        const SurfaceFill& base = checked
            ? (!m_checkedThumbFill.isEmpty() ? m_checkedThumbFill : m_uncheckedThumbFill)
            : m_uncheckedThumbFill;
        if (!enabled) {
            if (!m_disabledThumbFill.isEmpty())
                return m_disabledThumbFill;
            return !base.isEmpty() ? base.adjusted(100, 0.45) : SurfaceFill::none();
        }
        return base;
    }

    static QColor solidFromFill(const SurfaceFill& fill) {
        if (fill.type() != SurfaceFill::Type::Solid)
            return {};
        QColor color = fill.solidColor();
        if (color.isValid() && fill.opacity() < 1.0 - 1e-4)
            color.setAlpha(qBound(0, qRound(color.alpha() * fill.opacity()), 255));
        return color;
    }
};

Switch::Switch(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    setTristate(false);
    d->m_position.setDuration(300);
    d->m_trackFill.setDuration(300);
    d->m_thumbFill.setDuration(300);
    connect(&d->m_position, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_thumbFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(this, &QCheckBox::toggled, this, [this] { updateTargets(); });
    updateTargets(true);
}

Switch::~Switch() = default;

void Switch::setSwitchRenderer(const RendererPtr& renderer) {
    const auto previous = switchRenderer();
    d->m_renderer = renderer;
    if (previous != switchRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

Switch::RendererPtr Switch::switchRenderer() const {
    return d->m_renderer ? d->m_renderer : SwitchStylePainter::defaultRenderer();
}

void Switch::resetSwitchRenderer() {
    setSwitchRenderer({});
}

double Switch::handleIconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void Switch::setHandleIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool Switch::handleIconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void Switch::setHandleIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_handleIconVisible && !d->m_handleIcon.isNull());
}

QString Switch::uncheckedTrackColor() const {
    return d->m_uncheckedTrackFill.toCssString();
}

void Switch::setUncheckedTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setUncheckedTrackFill(fill);
}

void Switch::setUncheckedTrackColor(const QColor& color) {
    setUncheckedTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::uncheckedTrackFill() const {
    return d->m_uncheckedTrackFill;
}

void Switch::setUncheckedTrackFill(const SurfaceFill& fill) {
    if (d->m_uncheckedTrackFill == fill)
        return;
    d->m_uncheckedTrackFill = fill;
    updateTargets(true);
}

QString Switch::checkedTrackColor() const {
    return d->m_checkedTrackFill.toCssString();
}

void Switch::setCheckedTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setCheckedTrackFill(fill);
}

void Switch::setCheckedTrackColor(const QColor& color) {
    setCheckedTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::checkedTrackFill() const {
    return d->m_checkedTrackFill;
}

void Switch::setCheckedTrackFill(const SurfaceFill& fill) {
    if (d->m_checkedTrackFill == fill)
        return;
    d->m_checkedTrackFill = fill;
    updateTargets(true);
}

QString Switch::disabledTrackColor() const {
    return d->m_disabledTrackFill.toCssString();
}

void Switch::setDisabledTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setDisabledTrackFill(fill);
}

void Switch::setDisabledTrackColor(const QColor& color) {
    setDisabledTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::disabledTrackFill() const {
    return d->m_disabledTrackFill;
}

void Switch::setDisabledTrackFill(const SurfaceFill& fill) {
    if (d->m_disabledTrackFill == fill)
        return;
    d->m_disabledTrackFill = fill;
    updateTargets(true);
}

QString Switch::uncheckedThumbColor() const {
    return d->m_uncheckedThumbFill.toCssString();
}

void Switch::setUncheckedThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setUncheckedThumbFill(fill);
}

void Switch::setUncheckedThumbColor(const QColor& color) {
    setUncheckedThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::uncheckedThumbFill() const {
    return d->m_uncheckedThumbFill;
}

void Switch::setUncheckedThumbFill(const SurfaceFill& fill) {
    if (d->m_uncheckedThumbFill == fill)
        return;
    d->m_uncheckedThumbFill = fill;
    updateTargets(true);
}

QString Switch::checkedThumbColor() const {
    return d->m_checkedThumbFill.toCssString();
}

void Switch::setCheckedThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setCheckedThumbFill(fill);
}

void Switch::setCheckedThumbColor(const QColor& color) {
    setCheckedThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::checkedThumbFill() const {
    return d->m_checkedThumbFill;
}

void Switch::setCheckedThumbFill(const SurfaceFill& fill) {
    if (d->m_checkedThumbFill == fill)
        return;
    d->m_checkedThumbFill = fill;
    updateTargets(true);
}

QString Switch::disabledThumbColor() const {
    return d->m_disabledThumbFill.toCssString();
}

void Switch::setDisabledThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setDisabledThumbFill(fill);
}

void Switch::setDisabledThumbColor(const QColor& color) {
    setDisabledThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::disabledThumbFill() const {
    return d->m_disabledThumbFill;
}

void Switch::setDisabledThumbFill(const SurfaceFill& fill) {
    if (d->m_disabledThumbFill == fill)
        return;
    d->m_disabledThumbFill = fill;
    updateTargets(true);
}

QSize Switch::trackSize() const {
    return d->m_trackSize;
}

void Switch::setTrackSize(const QSize& size) {
    const int height = qMax(2, size.height());
    d->m_trackSize = QSize(qMax(height, size.width()), height);
    if (d->m_pipeline->isGlassEnabled())
        PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    updateGeometry();
    update();
}

int Switch::thumbMargin() const {
    return d->m_thumbMargin;
}

void Switch::setThumbMargin(int margin) {
    d->m_thumbMargin = qMax(0, margin);
    update();
}

int Switch::handleRadius() const {
    return d->m_handleRadius > 0 ? d->m_handleRadius : qMax(1, (d->m_trackSize.height() - 2 * d->m_thumbMargin) / 2);
}

void Switch::setHandleRadius(int radius) {
    d->m_handleRadius = qMax(0, radius);
    update();
}

QIcon Switch::handleIcon() const {
    return d->m_handleIcon;
}

void Switch::setHandleIcon(const QIcon& icon) {
    d->m_handleIcon = icon;
    update();
}

bool Switch::handleIconVisible() const {
    return d->m_handleIconVisible;
}

void Switch::setHandleIconVisible(bool visible) {
    if (d->m_handleIconVisible == visible)
        return;
    d->m_handleIconVisible = visible;
    update();
}

double Switch::handleIconRotation() const {
    return d->m_handleIconRotation;
}

void Switch::setHandleIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_handleIconRotation == degrees)
        return;
    d->m_handleIconRotation = degrees;
    update();
}

bool Switch::iconHint() const {
    return d->m_iconHint;
}

void Switch::setIconHint(bool enabled) {
    if (d->m_iconHint == enabled)
        return;
    d->m_iconHint = enabled;
    update();
}

int Switch::textSpacing() const {
    return d->m_textSpacing;
}

void Switch::setTextSpacing(int spacing) {
    d->m_textSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

int Switch::animationDuration() const {
    return d->m_position.duration();
}

void Switch::setAnimationDuration(int duration) {
    const int bounded = qMax(0, duration);
    d->m_position.setDuration(bounded);
    d->m_trackFill.setDuration(bounded);
    d->m_thumbFill.setDuration(bounded);
    if (bounded <= 0)
        updateTargets(true);
}

Qt::Alignment Switch::contentAlignment() const {
    return d->m_contentAlignment;
}

void Switch::setContentAlignment(Qt::Alignment alignment) {
    if (d->m_contentAlignment == alignment)
        return;
    d->m_contentAlignment = alignment;
    if (d->m_pipeline->isGlassEnabled())
        PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    update();
}

GlassStyle Switch::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void Switch::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool Switch::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void Switch::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double Switch::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void Switch::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double Switch::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void Switch::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor Switch::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void Switch::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double Switch::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void Switch::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double Switch::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void Switch::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double Switch::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void Switch::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool Switch::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void Switch::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor Switch::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void Switch::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool Switch::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void Switch::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* Switch::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* Switch::surfacePipeline() const {
    return d->m_pipeline.get();
}

void Switch::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize Switch::sizeHint() const {
    const auto renderer = switchRenderer();
    SwitchLayoutOption option;
    initLayoutOption(option);
    return SwitchStylePainter::sizeHint(*this, option, *renderer);
}

void Switch::updateTargets(bool immediate) {
    const bool instant = immediate || !isVisible();
    const qreal dpr = devicePixelRatioF();
    d->m_position.setTarget(isChecked() ? 1.0 : 0.0, instant);
    d->m_trackFill.setTarget(d->resolveTrackFill(isEnabled(), isChecked()),
                             instant, QSizeF(d->m_trackSize), dpr);
    const int thumbDiam = qMax(2, 2 * handleRadius());
    d->m_thumbFill.setTarget(d->resolveThumbFill(isEnabled(), isChecked()),
                             instant, QSizeF(thumbDiam, thumbDiam), dpr);
}

SwitchGeometry Switch::currentGeometry() const {
    const auto renderer = switchRenderer();
    SwitchPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SwitchStylePainter::contentInsets(option, *renderer);
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.position = animatedPosition();
    return SwitchStylePainter::layout(option);
}

bool Switch::hitButton(const QPoint& pos) const {
    const QRectF hitArea = currentGeometry().contentRect;
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void Switch::initLayoutOption(SwitchLayoutOption& option) const {
    option.trackSize = d->m_trackSize;
    option.thumbMargin = d->m_thumbMargin;
    option.handleRadius = handleRadius();
    option.textSpacing = d->m_textSpacing;
    option.text = text();
    option.font = font();
    option.alignment = d->m_contentAlignment;
    option.direction = layoutDirection();
}

void Switch::initPaintOption(SwitchPaintOption& option) const {
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.enabled = isEnabled();
    option.checked = isChecked();
    option.focused = hasFocus();
    option.position = animatedPosition();
    option.handle.icon = d->m_handleIcon;
    option.handle.iconVisible = d->m_handleIconVisible;
    option.handle.iconHint = d->m_iconHint;
    option.handle.iconRotation = d->m_iconSpin.angle(d->m_handleIconRotation);
    option.handle.tintColor = animatedThumbColor();
}

void Switch::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_handleIconVisible && !d->m_handleIcon.isNull());
    const auto renderer = switchRenderer();
    SwitchPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SwitchStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const SwitchPaintResources resources{*this, *d->m_pipeline, d->m_trackFill, d->m_thumbFill};
    SwitchStylePainter::draw(painter, option, *renderer, resources);
}

QColor Switch::animatedTrackColor() const {
    return Private::solidFromFill(d->m_trackFill.currentFill());
}

QColor Switch::animatedThumbColor() const {
    return Private::solidFromFill(d->m_thumbFill.currentFill());
}

qreal Switch::animatedPosition() const {
    return qBound(qreal(0), d->m_position.current().toReal(), qreal(1));
}

void Switch::changeEvent(QEvent* event) {
    QCheckBox::changeEvent(event);
    switch (event->type()) {
        case QEvent::EnabledChange:
            updateTargets(true);
            break;
        case QEvent::FontChange:
        case QEvent::StyleChange:
        case QEvent::LayoutDirectionChange:
            updateGeometry();
            update();
            break;
        default:
            break;
    }
}

void Switch::showEvent(QShowEvent* event) {
    QCheckBox::showEvent(event);
    updateTargets(true);
}

void Switch::checkStateSet() {
    QCheckBox::checkStateSet();
    updateTargets(!isVisible());
}

void Switch::nextCheckState() {
    setChecked(!isChecked());
}

} // namespace animatedwidgets

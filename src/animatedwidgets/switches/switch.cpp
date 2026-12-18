#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/checkablelayout.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QShowEvent>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QtMath>

#include <memory>

namespace animatedwidgets {

struct Switch::Private {
    IconSpin m_iconSpin;

    explicit Private(Switch* owner)
        : m_position(owner)
        , m_trackFill(owner)
        , m_thumbFill(owner)
        , m_glass(std::make_unique<GlassSurface>(owner))
    {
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
    std::unique_ptr<GlassSurface> m_glass;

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

    CheckableLayoutOptions layoutOptions(const Switch& owner) const {
        CheckableLayoutOptions options;
        options.indicatorSize = m_trackSize;
        options.spacing = m_textSpacing;
        options.font = owner.font();
        options.text = owner.text();
        options.direction = owner.layoutDirection();
        options.alignment = m_contentAlignment;
        return options;
    }

    CheckableGeometry contentLayout(const Switch& owner) const {
        const QRectF bounds = WidgetMarginUtils::contentRectF(owner);
        if (bounds.isEmpty())
            return {};
        const qreal insetX = qMin(2.0, qMax(0.0, (bounds.width() - m_trackSize.width()) / 2.0));
        const qreal insetY = qMin(2.0, qMax(0.0, (bounds.height() - m_trackSize.height()) / 2.0));
        const QRectF inner = bounds.adjusted(insetX, insetY, -insetX, -insetY);
        return CheckableLayout::calculate(inner, layoutOptions(owner));
    }
};

Switch::Switch(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    setTristate(false);
    d->m_glass->setTargetRectProvider([this] {
        return d->contentLayout(*this).indicatorRect;
    });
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
    if (d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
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
    if (d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
    update();
}

GlassStyle Switch::glassStyle() const {
    return d->m_glass->glassStyle();
}

void Switch::setGlassStyle(const GlassStyle& style) {
    d->m_glass->setGlassStyle(style);
}

bool Switch::isGlassEnabled() const {
    return d->m_glass->isEnabled();
}

void Switch::setGlassEnabled(bool enabled) {
    d->m_glass->setEnabled(enabled);
}

double Switch::glassBlurRadius() const {
    return d->m_glass->blurRadius();
}

void Switch::setGlassBlurRadius(double radius) {
    d->m_glass->setBlurRadius(radius);
}

double Switch::glassDownsampleRatio() const {
    return d->m_glass->downsampleRatio();
}

void Switch::setGlassDownsampleRatio(double ratio) {
    d->m_glass->setDownsampleRatio(ratio);
}

QColor Switch::glassTint() const {
    return d->m_glass->tint();
}

void Switch::setGlassTint(const QColor& color) {
    d->m_glass->setTint(color);
}

double Switch::glassSaturation() const {
    return d->m_glass->saturation();
}

void Switch::setGlassSaturation(double saturation) {
    d->m_glass->setSaturation(saturation);
}

double Switch::glassBrightness() const {
    return d->m_glass->brightness();
}

void Switch::setGlassBrightness(double brightness) {
    d->m_glass->setBrightness(brightness);
}

double Switch::glassHue() const {
    return d->m_glass->hueDegrees();
}

void Switch::setGlassHue(double degrees) {
    d->m_glass->setHueDegrees(degrees);
}

bool Switch::glassEdgeHighlight() const {
    return d->m_glass->edgeHighlight();
}

void Switch::setGlassEdgeHighlight(bool enabled) {
    d->m_glass->setEdgeHighlight(enabled);
}

QColor Switch::glassEdgeHighlightColor() const {
    return d->m_glass->edgeHighlightColor();
}

void Switch::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_glass->setEdgeHighlightColor(color);
}

bool Switch::isGlassRealtime() const {
    return d->m_glass->isRealtime();
}

void Switch::setGlassRealtime(bool realtime) {
    d->m_glass->setRealtime(realtime);
}

GlassSurface* Switch::glassSurface() const {
    return d->m_glass.get();
}

void Switch::refreshGlassBackdrop() {
    d->m_glass->refreshBackdrop();
}

QSize Switch::sizeHint() const {
    const QSize baseSize = CheckableLayout::sizeHint(d->layoutOptions(*this)) + QSize(4, 4);
    return WidgetMarginUtils::expandByMargins(baseSize, WidgetMarginUtils::contentMargins(*this));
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

bool Switch::hitButton(const QPoint& pos) const {
    const QRectF hitArea = d->contentLayout(*this).contentRect;
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void Switch::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_handleIconVisible && !d->m_handleIcon.isNull());
    const auto layout = d->contentLayout(*this);
    if (layout.contentRect.isEmpty())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF track = layout.indicatorRect;
    drawTrack(painter, track);

    const qreal margin = qMin(qreal(d->m_thumbMargin), (track.height() - 2) / 2);
    const qreal radius = qMin(qreal(handleRadius()), (track.height() - 2 * margin) / 2);
    const qreal diameter = 2 * radius;
    const qreal travel = qMax(qreal(0), track.width() - 2 * (margin + radius));
    const qreal progress = animatedPosition();
    const qreal offset = (layoutDirection() == Qt::RightToLeft ? 1.0 - progress : progress) * travel;
    const QRectF handle(track.left() + margin + offset, track.center().y() - radius, diameter, diameter);
    drawHandle(painter, handle);

    if (!text().isEmpty() && !layout.textRect.isEmpty())
        drawText(painter, layout.textRect);

    if (hasFocus())
        drawFocusFrame(painter, track);
}

void Switch::drawTrack(QPainter& painter, const QRectF& trackRect) {
    const qreal radius = trackRect.height() / 2.0;
    if (d->m_glass->isEnabled())
        d->m_glass->paintBackdrop(painter, trackRect, radius, false);
    d->m_trackFill.paint(painter, trackRect, radius, false);
    if (d->m_glass->isEnabled())
        d->m_glass->paintEdgeHighlight(painter, trackRect, radius, 1.0, false);
}

void Switch::drawHandle(QPainter& painter, const QRectF& handleRect) {
    if (!d->m_handleIconVisible || d->m_handleIcon.isNull()) {
        d->m_thumbFill.paint(painter, handleRect, handleRect.height() / 2.0, true);
        return;
    }

    const QIcon::Mode mode = isEnabled() ? QIcon::Normal : QIcon::Disabled;
    const QIcon::State state = isChecked() ? QIcon::On : QIcon::Off;
    IconPainter::draw(painter, handleRect, d->m_handleIcon, d->m_iconHint ? animatedThumbColor() : QColor(), mode, state,
                      d->m_iconSpin.angle(d->m_handleIconRotation));
}

void Switch::drawText(QPainter& painter, const QRectF& textRect) {
    const int alignment = Qt::AlignVCenter | (layoutDirection() == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    style()->drawItemText(&painter, textRect.toAlignedRect(), alignment | Qt::TextShowMnemonic, palette(), isEnabled(), text(), QPalette::WindowText);
}

void Switch::drawFocusFrame(QPainter& painter, const QRectF& trackRect) {
    QStyleOptionFocusRect option;
    option.initFrom(this);
    option.rect = QRect(QPoint(), d->m_trackSize).adjusted(-2, -2, 2, 2);
    option.backgroundColor = palette().color(QPalette::Window);

    painter.save();
    painter.translate(trackRect.topLeft());
    style()->drawPrimitive(QStyle::PE_FrameFocusRect, &option, &painter, this);
    painter.restore();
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

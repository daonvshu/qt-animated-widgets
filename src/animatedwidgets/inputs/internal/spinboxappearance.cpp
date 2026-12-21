#include "animatedwidgets/inputs/internal/spinboxappearance.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractSpinBox>
#include <QEvent>
#include <QFontMetrics>
#include <QLineEdit>
#include <QPainter>

namespace animatedwidgets {

SpinBoxAppearance::SpinBoxAppearance(QAbstractSpinBox* owner)
    : m_owner(owner)
    , m_borderTransition(owner)
    , m_backgroundFill(owner)
    , m_pipeline(std::make_unique<SurfacePipeline>(owner))
{
    QSizePolicy policy = owner->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    owner->setSizePolicy(policy);
    ColorTransitionUtils::configure(m_borderTransition);
    m_borderTransition.setDuration(m_animationDuration);
    m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(&m_borderTransition, &ValueTransition::valueChanged, owner, [owner] { owner->update(); });
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    refresh(true);
}

SpinBoxAppearance::~SpinBoxAppearance() = default;

void SpinBoxAppearance::setEditor(QLineEdit* editor) {
    m_editor = editor;
    InputContextMenu::install(editor, m_owner);
    m_editor->setFrame(false);
    m_editor->setAutoFillBackground(false);
    QObject::connect(editor, &QLineEdit::returnPressed, m_owner, &QWidget::clearFocus, Qt::QueuedConnection);
    updateEditorPalette();
    updateEditorMargins();
}

void SpinBoxAppearance::handleEvent(QEvent* event) {
    if (event->type() == QEvent::Enter)
        m_hovered = true;
    if (event->type() == QEvent::Leave)
        m_hovered = false;
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refresh();
            break;
        case QEvent::LayoutDirectionChange:
            updateEditorMargins();
            m_owner->updateGeometry();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            updateEditorPalette();
            updateEditorMargins();
            break;
        default:
            break;
    }
}

void SpinBoxAppearance::setInputRenderer(const RendererPtr& renderer) {
    const auto previous = inputRenderer();
    m_renderer = renderer;
    if (previous != inputRenderer()) {
        updateEditorMargins();
        m_owner->updateGeometry();
        m_owner->update();
    }
}

SpinBoxAppearance::RendererPtr SpinBoxAppearance::inputRenderer() const {
    return m_renderer ? m_renderer : InputStylePainter::defaultRenderer();
}

void SpinBoxAppearance::resetInputRenderer() {
    setInputRenderer({});
}

void SpinBoxAppearance::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::SpinBox;
    option.borderWidth = m_borderWidth;
    option.borderVisible = m_borderVisible;
    option.cornerRadius = m_cornerRadius;
    option.contentPadding = m_contentPadding;
    option.direction = m_owner ? m_owner->layoutDirection() : Qt::LeftToRight;
}

void SpinBoxAppearance::initPaintOption(InputPaintOption& option) const {
    option.rect = m_owner ? QRectF(m_owner->rect()) : QRectF();
    option.contentRect = m_owner ? WidgetMarginUtils::contentRectF(*m_owner) : QRectF();
    const bool enabled = m_owner && m_owner->isEnabled();
    const bool focused = m_owner && m_owner->hasFocus();
    option.state = InputStylePainter::resolveState(enabled, m_hasError, focused, m_hovered);
    option.surface.border = currentBorderColor();
    option.surface.drawBorder = m_borderVisible;
}

QMargins SpinBoxAppearance::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

void SpinBoxAppearance::paint(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const {
    if (!m_owner || option.rect.isEmpty())
        return;

    const InputPaintResources resources{*m_owner, *m_pipeline, m_backgroundFill};
    InputStylePainter::draw(painter, option, renderer, resources);
}

QColor SpinBoxAppearance::currentBorderColor() const {
    return m_borderTransition.current().value<QColor>();
}

QColor SpinBoxAppearance::currentBackgroundColor() const {
    return m_backgroundFill.currentSolidColor();
}

bool SpinBoxAppearance::hasError() const {
    return m_hasError;
}

void SpinBoxAppearance::setHasError(bool error) {
    if (m_hasError == error)
        return;
    m_hasError = error;
    refresh();
}

QColor SpinBoxAppearance::borderNormal() const {
    return m_normalBorderColor;
}

void SpinBoxAppearance::setBorderNormal(const QColor& color) {
    m_normalBorderColor = color;
    refresh();
}

QColor SpinBoxAppearance::borderHover() const {
    return m_hoverBorderColor;
}

void SpinBoxAppearance::setBorderHover(const QColor& color) {
    m_hoverBorderColor = color;
    refresh();
}

QColor SpinBoxAppearance::borderFocus() const {
    return m_focusBorderColor;
}

void SpinBoxAppearance::setBorderFocus(const QColor& color) {
    m_focusBorderColor = color;
    refresh();
}

QColor SpinBoxAppearance::borderError() const {
    return m_errorBorderColor;
}

void SpinBoxAppearance::setBorderError(const QColor& color) {
    m_errorBorderColor = color;
    refresh();
}

QColor SpinBoxAppearance::borderDisabled() const {
    return m_disabledBorderColor;
}

void SpinBoxAppearance::setBorderDisabled(const QColor& color) {
    m_disabledBorderColor = color;
    refresh();
}

QString SpinBoxAppearance::backgroundNormal() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void SpinBoxAppearance::setBackgroundNormal(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Normal, css))
        refresh();
}

void SpinBoxAppearance::setBackgroundNormal(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Normal, color))
        refresh();
}

void SpinBoxAppearance::setBackgroundNormal(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refresh();
}

QString SpinBoxAppearance::backgroundHover() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void SpinBoxAppearance::setBackgroundHover(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Hover, css))
        refresh();
}

void SpinBoxAppearance::setBackgroundHover(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Hover, color))
        refresh();
}

void SpinBoxAppearance::setBackgroundHover(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refresh();
}

QString SpinBoxAppearance::backgroundFocus() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void SpinBoxAppearance::setBackgroundFocus(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Focus, css))
        refresh();
}

void SpinBoxAppearance::setBackgroundFocus(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Focus, color))
        refresh();
}

void SpinBoxAppearance::setBackgroundFocus(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refresh();
}

QString SpinBoxAppearance::backgroundError() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void SpinBoxAppearance::setBackgroundError(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Error, css))
        refresh();
}

void SpinBoxAppearance::setBackgroundError(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Error, color))
        refresh();
}

void SpinBoxAppearance::setBackgroundError(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refresh();
}

QString SpinBoxAppearance::backgroundDisabled() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void SpinBoxAppearance::setBackgroundDisabled(const QString& css) {
    if (m_backgroundFill.setCss(InputSurfaceFillState::State::Disabled, css))
        refresh();
}

void SpinBoxAppearance::setBackgroundDisabled(const QColor& color) {
    if (m_backgroundFill.setColor(InputSurfaceFillState::State::Disabled, color))
        refresh();
}

void SpinBoxAppearance::setBackgroundDisabled(const SurfaceFill& fill) {
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refresh();
}

QColor SpinBoxAppearance::textColor() const {
    return m_textColor;
}

void SpinBoxAppearance::setTextColor(const QColor& color) {
    m_textColor = color;
    updateEditorPalette();
}

QColor SpinBoxAppearance::disabledTextColor() const {
    return m_disabledTextColor;
}

void SpinBoxAppearance::setDisabledTextColor(const QColor& color) {
    m_disabledTextColor = color;
    updateEditorPalette();
}

int SpinBoxAppearance::borderWidth() const {
    return m_borderWidth;
}

void SpinBoxAppearance::setBorderWidth(int width) {
    m_borderWidth = qMax(0, width);
    updateEditorMargins();
    m_owner->updateGeometry();
    m_owner->update();
}

bool SpinBoxAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void SpinBoxAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    updateEditorMargins();
    m_owner->updateGeometry();
    m_owner->update();
}

int SpinBoxAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void SpinBoxAppearance::setCornerRadius(int radius) {
    m_cornerRadius = qMax(0, radius);
    updateEditorMargins();
    m_owner->updateGeometry();
    m_owner->update();
}

int SpinBoxAppearance::contentPadding() const {
    return m_contentPadding;
}

void SpinBoxAppearance::setContentPadding(int padding) {
    m_contentPadding = qMax(0, padding);
    updateEditorMargins();
    m_owner->updateGeometry();
}

void SpinBoxAppearance::setTrailingControlWidth(int width) {
    m_trailingControlWidth = qMax(0, width);
    updateEditorMargins();
    m_owner->updateGeometry();
}

int SpinBoxAppearance::animationDuration() const {
    return m_animationDuration;
}

void SpinBoxAppearance::setAnimationDuration(int duration) {
    m_animationDuration = qMax(0, duration);
    m_borderTransition.setDuration(m_animationDuration);
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    if (m_animationDuration == 0)
        refresh(true);
}

GlassStyle SpinBoxAppearance::glassStyle() const {
    return PipelineGlassUtils::glassStyle(m_pipeline.get());
}

void SpinBoxAppearance::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(m_pipeline.get(), style);
}

GlassSurface* SpinBoxAppearance::glassSurface() const {
    return PipelineGlassUtils::glassSurface(m_pipeline.get());
}

SurfacePipeline* SpinBoxAppearance::surfacePipeline() const {
    return m_pipeline.get();
}

void SpinBoxAppearance::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
}

QColor SpinBoxAppearance::targetBorderColor() const {
    if (!m_owner->isEnabled())
        return m_disabledBorderColor;
    if (m_hasError)
        return m_errorBorderColor;
    if (m_owner->hasFocus())
        return m_focusBorderColor;
    if (m_hovered)
        return m_hoverBorderColor;
    return m_normalBorderColor;
}

void SpinBoxAppearance::refresh(bool immediate) {
    ColorTransitionUtils::setTarget(m_borderTransition, targetBorderColor(), immediate || !m_owner || !m_owner->isVisible());
    if (m_owner)
        m_backgroundFill.refresh(m_owner->isEnabled(), m_hasError, m_owner->hasFocus(), m_hovered, immediate);
}

void SpinBoxAppearance::updateEditorPalette() {
    if (!m_editor)
        return;
    QPalette colors = m_editor->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, m_disabledTextColor);
    m_editor->setPalette(colors);
}

void SpinBoxAppearance::updateEditorMargins() {
    if (!m_editor)
        return;
    const QMargins extra = rendererInsets();
    m_editor->setTextMargins(m_contentPadding + extra.left(), extra.top(),
                             m_trailingControlWidth + m_contentPadding + extra.right(), extra.bottom());
}

QSize SpinBoxAppearance::sizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const {
    const QString content = m_editor ? m_editor->text() : m_owner->text();
    const int textWidth = content.isEmpty() ? 0 : QFontMetrics(m_owner->font()).horizontalAdvance(content);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const QMargins extra = rendererInsets();
    const int border = m_borderVisible ? 2 * m_borderWidth : 0;
    const int width = textWidth + 2 * m_contentPadding + m_trailingControlWidth + border
        + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = qMax(baseHint.height(), stepButtonsHeight + margins.top() + margins.bottom())
        + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

QSize SpinBoxAppearance::minimumSizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const {
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const QMargins extra = rendererInsets();
    const int border = m_borderVisible ? 2 * m_borderWidth : 0;
    const int width = 2 * m_contentPadding + m_trailingControlWidth + border
        + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = qMax(baseHint.height(), stepButtonsHeight + margins.top() + margins.bottom())
        + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

} // namespace animatedwidgets

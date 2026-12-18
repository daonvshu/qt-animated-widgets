#include "animatedwidgets/comboboxes/combobox.h"
#include <memory>
#include <optional>
#include <QPointer>
#include <QCompleter>
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/popups/internal/popupdismissfilter.h"

#include <QApplication>
#include <QAbstractItemView>
#include <QEvent>
#include <QFontMetrics>
#include <QFontMetricsF>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>

#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QStyle>
#include <QTimer>

namespace animatedwidgets {

struct ComboBox::Private {
    explicit Private(ComboBox* owner)
        : m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
    }

    static DefaultPopupMenuStyle mergePopupStyle(const DefaultPopupMenuStyle& target, const PopupMenuStyle* existing) {
        DefaultPopupMenuStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        if (!merged.hasPopupBackgroundFill && merged.popupBackground == defaults.popupBackground
            && (current->hasPopupBackgroundFill || current->popupBackground != defaults.popupBackground)) {
            merged.popupBackground = current->popupBackground;
            merged.popupBackgroundFill = current->popupBackgroundFill;
            merged.hasPopupBackgroundFill = current->hasPopupBackgroundFill;
        }
        keepQss(&DefaultPopupMenuStyle::popupBorder);
        keepQss(&DefaultPopupMenuStyle::shadowColor);
        keepQss(&DefaultPopupMenuStyle::popupBorderWidth);
        keepQss(&DefaultPopupMenuStyle::popupCornerRadius);
        keepQss(&DefaultPopupMenuStyle::shadowRadius);
        keepQss(&DefaultPopupMenuStyle::shadowVisible);
        keepQss(&DefaultPopupMenuStyle::borderVisible);
        return merged;
    }

    static DefaultPopupMenuListStyle mergePopupListStyle(const DefaultPopupMenuListStyle& target, const PopupMenuListStyle* existing) {
        DefaultPopupMenuListStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuListStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuListStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        keepQss(&DefaultPopupMenuListStyle::background);
        keepQss(&DefaultPopupMenuListStyle::itemBackground);
        keepQss(&DefaultPopupMenuListStyle::itemHoverBackground);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBackground);
        keepQss(&DefaultPopupMenuListStyle::itemText);
        keepQss(&DefaultPopupMenuListStyle::itemHoverText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedText);
        keepQss(&DefaultPopupMenuListStyle::itemDisabledText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBold);
        keepQss(&DefaultPopupMenuListStyle::separator);
        keepQss(&DefaultPopupMenuListStyle::groupTitleText);
        return merged;
    }

    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    const SurfaceGeometry* m_activePaintGeometry = nullptr;
    QPointer<QLineEdit> m_editor;
    QPointer<ComboListPopup> m_popup;
    QPointer<QCompleter> m_inlineCompleter;
    QCompleter::CompletionMode m_savedCompletionMode = QCompleter::PopupCompletion;
    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));
    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));
    QIcon m_arrowIcon;
    QSize m_arrowIconSize = QSize(14, 14);
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarStyle> m_popupScrollBarStyle;
    QString m_popupScrollBarStyleSheet;
    int m_borderWidth = 1;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    int m_arrowRightMargin = 10;
    int m_popupWidth = 0;
    Qt::Alignment m_popupAlign = Qt::AlignLeft;
    bool m_borderVisible = true;
    bool m_arrowVisible = true;
    bool m_itemIconHint = false;
    bool m_arrowIconHint = false;
    bool m_hasError = false;
    bool m_hovered = false;
    bool m_popupOpen = false;
    bool m_popupOnEdit = true;
    bool m_fitPopupItems = true;
    bool m_popupNavigation = false;
    bool m_preediting = false;
};

ComboBox::ComboBox(QWidget* parent)
    : QComboBox(parent)
    , d(new Private(this))
{
    setFrame(false);
    setFocusPolicy(Qt::ClickFocus);
    QSizePolicy policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    setSizePolicy(policy);
    // Qt can deliver editable-combo keyboard events directly to the focus proxy.
    installEventFilter(this);
    setAttribute(Qt::WA_Hover, true);
    Q_INIT_RESOURCE(comboboxes);
    d->m_arrowIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/dropdown.svg"));

    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* current) {
        if (old == this || current == this || (old && isAncestorOf(old)) || (current && isAncestorOf(current)))
            refreshState();
    });
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (!d->m_fitPopupItems)
            updateGeometry();
    });
    refreshState(true);
}

ComboBox::~ComboBox() {
    disconnect(qApp, nullptr, this, nullptr);
    removeEventFilter(this);
    if (d->m_editor) {
        d->m_editor->removeEventFilter(this);
        disconnect(d->m_editor, nullptr, this, nullptr);
    }
    for (auto* popup : findChildren<ComboListPopup*>(QString(), Qt::FindDirectChildrenOnly))
        disconnect(popup, nullptr, this, nullptr);
}

bool ComboBox::addGroupTitle(const QString& text) {
    return insertGroupTitle(count(), text);
}

bool ComboBox::insertGroupTitle(int index, const QString& text) {
    auto* items = qobject_cast<QStandardItemModel*>(model());
    if (!items)
        return false;

    QStandardItem* root = rootModelIndex().isValid()
        ? items->itemFromIndex(rootModelIndex()) : items->invisibleRootItem();
    if (!root)
        return false;

    QList<QStandardItem*> row;
    for (int column = 0; column <= modelColumn(); ++column) {
        auto* item = new QStandardItem(column == modelColumn() ? text : QString());
        item->setData(QStringLiteral("groupTitle"), Qt::AccessibleDescriptionRole);
        item->setFlags(Qt::NoItemFlags);
        row.append(item);
    }

    // Do not let QComboBox select a heading when inserting into an empty model.
    const bool hadSelection = currentIndex() >= 0;
    QSignalBlocker blocker(this);
    if (hadSelection)
        blocker.unblock();
    root->insertRow(qBound(0, index, count()), row);
    if (!hadSelection)
        setCurrentIndex(-1);
    return true;
}

bool ComboBox::isGroupTitle(int index) const {
    return index >= 0 && index < count()
        && itemData(index, Qt::AccessibleDescriptionRole).toString() == QStringLiteral("groupTitle");
}

bool ComboBox::popupOnEdit() const {
    return d->m_popupOnEdit;
}

void ComboBox::setPopupOnEdit(bool enabled) {
    d->m_popupOnEdit = enabled;
    updateCompleter();
}

bool ComboBox::iconHint() const {
    return itemIconHint() && arrowIconHint();
}

void ComboBox::setIconHint(bool enabled) {
    setItemIconHint(enabled);
    setArrowIconHint(enabled);
}

bool ComboBox::itemIconHint() const {
    return d->m_itemIconHint;
}

void ComboBox::setItemIconHint(bool enabled) {
    if (d->m_itemIconHint == enabled)
        return;
    d->m_itemIconHint = enabled;
    if (d->m_popup)
        d->m_popup->setIconHint(enabled);
    update();
}

bool ComboBox::arrowIconHint() const {
    return d->m_arrowIconHint;
}

void ComboBox::setArrowIconHint(bool enabled) {
    if (d->m_arrowIconHint == enabled)
        return;
    d->m_arrowIconHint = enabled;
    update();
}

bool ComboBox::hasError() const {
    return d->m_hasError;
}

void ComboBox::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    refreshState();
    emit hasErrorChanged(error);
}

QColor ComboBox::borderNormal() const {
    return d->m_normalBorderColor;
}

void ComboBox::setBorderNormal(const QColor& color) {
    d->m_normalBorderColor = color;
    refreshState();
}

QColor ComboBox::borderHover() const {
    return d->m_hoverBorderColor;
}

void ComboBox::setBorderHover(const QColor& color) {
    d->m_hoverBorderColor = color;
    refreshState();
}

QColor ComboBox::borderFocus() const {
    return d->m_focusBorderColor;
}

void ComboBox::setBorderFocus(const QColor& color) {
    d->m_focusBorderColor = color;
    refreshState();
}

QColor ComboBox::borderError() const {
    return d->m_errorBorderColor;
}

void ComboBox::setBorderError(const QColor& color) {
    d->m_errorBorderColor = color;
    refreshState();
}

QColor ComboBox::borderDisabled() const {
    return d->m_disabledBorderColor;
}

void ComboBox::setBorderDisabled(const QColor& color) {
    d->m_disabledBorderColor = color;
    refreshState();
}

QString ComboBox::backgroundNormal() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void ComboBox::setBackgroundNormal(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Normal, css))
        refreshState();
}

void ComboBox::setBackgroundNormal(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Normal, color))
        refreshState();
}

void ComboBox::setBackgroundNormal(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshState();
}

QString ComboBox::backgroundHover() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void ComboBox::setBackgroundHover(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Hover, css))
        refreshState();
}

void ComboBox::setBackgroundHover(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Hover, color))
        refreshState();
}

void ComboBox::setBackgroundHover(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshState();
}

QString ComboBox::backgroundFocus() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void ComboBox::setBackgroundFocus(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Focus, css))
        refreshState();
}

void ComboBox::setBackgroundFocus(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Focus, color))
        refreshState();
}

void ComboBox::setBackgroundFocus(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshState();
}

QString ComboBox::backgroundError() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void ComboBox::setBackgroundError(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Error, css))
        refreshState();
}

void ComboBox::setBackgroundError(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Error, color))
        refreshState();
}

void ComboBox::setBackgroundError(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshState();
}

QString ComboBox::backgroundDisabled() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void ComboBox::setBackgroundDisabled(const QString& css) {
    if (d->m_backgroundFill.setCss(InputSurfaceFillState::State::Disabled, css))
        refreshState();
}

void ComboBox::setBackgroundDisabled(const QColor& color) {
    if (d->m_backgroundFill.setColor(InputSurfaceFillState::State::Disabled, color))
        refreshState();
}

void ComboBox::setBackgroundDisabled(const SurfaceFill& fill) {
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshState();
}

QColor ComboBox::textColor() const {
    return d->m_textColor;
}

void ComboBox::setTextColor(const QColor& color) {
    d->m_textColor = color;
    updateEditorPalette();
    update();
}

QColor ComboBox::disabledTextColor() const {
    return d->m_disabledTextColor;
}

void ComboBox::setDisabledTextColor(const QColor& color) {
    d->m_disabledTextColor = color;
    updateEditorPalette();
    update();
}

int ComboBox::borderWidth() const {
    return d->m_borderWidth;
}

void ComboBox::setBorderWidth(int width) {
    d->m_borderWidth = qMax(0, width);
    updateGeometry();
    update();
}

bool ComboBox::isBorderVisible() const {
    return d->m_borderVisible;
}

void ComboBox::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateGeometry();
    update();
}

int ComboBox::cornerRadius() const {
    return d->m_cornerRadius;
}

void ComboBox::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

int ComboBox::contentPadding() const {
    return d->m_contentPadding;
}

void ComboBox::setContentPadding(int padding) {
    d->m_contentPadding = qMax(0, padding);
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::animationDuration() const {
    return d->m_animationDuration;
}

void ComboBox::setAnimationDuration(int duration) {
    d->m_animationDuration = qMax(0, duration);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshState(true);
}

QIcon ComboBox::arrowIcon() const {
    return d->m_arrowIcon;
}

void ComboBox::setArrowIcon(const QIcon& icon) {
    d->m_arrowIcon = icon;
    update();
}

QSize ComboBox::arrowIconSize() const {
    return d->m_arrowIconSize;
}

void ComboBox::setArrowIconSize(const QSize& size) {
    d->m_arrowIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::arrowRightMargin() const {
    return d->m_arrowRightMargin;
}

void ComboBox::setArrowRightMargin(int margin) {
    d->m_arrowRightMargin = qMax(0, margin);
    updateEditorMargins();
    updateGeometry();
    update();
}

bool ComboBox::arrowVisible() const {
    return d->m_arrowVisible;
}

int ComboBox::popupWidth() const {
    return d->m_popupWidth;
}

void ComboBox::setPopupWidth(int width) {
    d->m_popupWidth = qMax(0, width);
}

bool ComboBox::fitPopupItems() const {
    return d->m_fitPopupItems;
}

void ComboBox::setFitPopupItems(bool enabled) {
    if (d->m_fitPopupItems == enabled)
        return;
    d->m_fitPopupItems = enabled;
    updateGeometry();
}

Qt::Alignment ComboBox::popupAlign() const {
    return d->m_popupAlign;
}

void ComboBox::setPopupAlign(Qt::Alignment align) {
    d->m_popupAlign = align;
}

DefaultPopupMenuStyle ComboBox::popupStyle() const {
    return d->m_popupStyle.value_or(DefaultPopupMenuStyle{});
}

void ComboBox::setPopupStyle(const DefaultPopupMenuStyle& style) {
    d->m_popupStyle = style;
    if (d->m_popup)
        d->m_popup->setPopupStyle(new DefaultPopupMenuStyle(style));
}

DefaultPopupMenuListStyle ComboBox::popupListStyle() const {
    if (d->m_popupListStyle)
        return *d->m_popupListStyle;

    DefaultPopupMenuListStyle style;
    style.checkedIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/checked.svg"));
    style.checkedIconAlignment = Qt::AlignRight;
    return style;
}

void ComboBox::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    d->m_popupListStyle = style;
    if (d->m_popup) {
        d->m_popup->setListStyle(new DefaultPopupMenuListStyle(style));
        d->m_popup->setIconHint(d->m_itemIconHint);
    }
}

ScrollBarStyle ComboBox::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarStyle{});
}

void ComboBox::setPopupScrollBarStyle(const ScrollBarStyle& style) {
    d->m_popupScrollBarStyle = style;
    if (d->m_popup)
        d->m_popup->setScrollBarStyle(style);
}

QString ComboBox::popupScrollBarStyleSheet() const {
    return d->m_popupScrollBarStyleSheet;
}

void ComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    d->m_popupScrollBarStyleSheet = styleSheet;
    if (d->m_popup)
        d->m_popup->setScrollBarStyleSheet(styleSheet);
}

GlassStyle ComboBox::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void ComboBox::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
    if (d->m_popup)
        d->m_popup->setGlassStyle(style);
}

bool ComboBox::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void ComboBox::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double ComboBox::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void ComboBox::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double ComboBox::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void ComboBox::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor ComboBox::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void ComboBox::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double ComboBox::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void ComboBox::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double ComboBox::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void ComboBox::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double ComboBox::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void ComboBox::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool ComboBox::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void ComboBox::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor ComboBox::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void ComboBox::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool ComboBox::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void ComboBox::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* ComboBox::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* ComboBox::surfacePipeline() const {
    return d->m_pipeline.get();
}

void ComboBox::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

void ComboBox::setArrowVisible(bool visible) {
    d->m_arrowVisible = visible;
    updateEditorMargins();
    updateGeometry();
    update();
}

QSize ComboBox::sizeHint() const {
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const QFontMetrics metrics(font());
    int contentWidth = 0;
    const auto measure = [&](const QString& text, const QIcon& icon) {
        int width = text.isEmpty() ? 0 : metrics.horizontalAdvance(text);
        if (!isEditable() && !icon.isNull())
            width += iconSize().width() + (text.isEmpty() ? 0 : 6);
        contentWidth = qMax(contentWidth, width);
    };

    if (d->m_fitPopupItems) {
        const QString currentLabel = displayText();
        const QIcon currentItemIcon = !isEditable() && currentIndex() >= 0 ? itemIcon(currentIndex()) : QIcon();
        measure(currentLabel, currentItemIcon);

        if (currentLabel.isEmpty() && isEditable() && lineEdit())
            measure(lineEdit()->placeholderText(), QIcon());
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
        else if (currentLabel.isEmpty() && !placeholderText().isEmpty())
            measure(placeholderText(), QIcon());
#endif

        const int itemCount = qMin(count(), 256);
        for (int row = 0; row < itemCount; ++row)
            measure(itemText(row), itemIcon(row));
    } else if (!isEditable() && currentIndex() >= 0 && !itemIcon(currentIndex()).isNull()) {
        contentWidth = iconSize().width();
    }

    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = contentWidth + 2 * d->m_contentPadding + arrowButtonWidth() + border + margins.left() + margins.right()
        + (d->m_fitPopupItems && contentWidth > 0 ? 4 : 0);
    const int requiredHeight = qMax(metrics.height(), d->m_arrowVisible ? d->m_arrowIconSize.height() : 0) + margins.top() + margins.bottom();
    const int height = qMax(QComboBox::sizeHint().height(), requiredHeight);
    return QSize(qMax(1, width), height);
}

QSize ComboBox::minimumSizeHint() const {
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = 2 * d->m_contentPadding + arrowButtonWidth() + border + margins.left() + margins.right();
    const int requiredHeight = qMax(QFontMetrics(font()).height(), d->m_arrowVisible ? d->m_arrowIconSize.height() : 0) + margins.top() + margins.bottom();
    const int height = qMax(QComboBox::minimumSizeHint().height(), requiredHeight);
    return QSize(qMax(1, width), height);
}

bool ComboBox::eventFilter(QObject* watched, QEvent* event) {
    if (isEditable() && (watched == lineEdit() || watched == this)) {
        if (event->type() == QEvent::InputMethod)
            d->m_preediting = !static_cast<QInputMethodEvent*>(event)->preeditString().isEmpty();
        if (watched == lineEdit() && event->type() == QEvent::MouseButtonRelease
            && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
            // Preserve the editor's cursor and selection handling before opening the popup.
            QTimer::singleShot(0, this, [this] {
                if (d->m_popupOnEdit && isEditable() && isEnabled() && lineEdit()
                    && lineEdit()->hasFocus() && !lineEdit()->isReadOnly() && !currentPopup())
                    showPopup();
            });
        }
        if (event->type() == QEvent::FocusOut) {
            d->m_preediting = false;
            QTimer::singleShot(0, this, [this] {
                if (lineEdit() && !lineEdit()->hasFocus() && currentPopup())
                    hidePopup();
            });
        }
        if (event->type() == QEvent::KeyPress && d->m_popup) {
            const auto* key = static_cast<QKeyEvent*>(event);
            if (d->m_preediting)
                return false;
            if (key->key() == Qt::Key_Escape) {
                hidePopup();
                return true;
            }
            if (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down) {
                d->m_popupNavigation = true;
                d->m_popup->moveSelection(key->key() == Qt::Key_Down ? 1 : -1);
                return true;
            }
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
                if (d->m_popupNavigation) {
                    commitCurrentPopupItem();
                    return true;
                }
                hidePopup();
            } else if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
                hidePopup();
            }
        }
    }
    return QComboBox::eventFilter(watched, event);
}

void ComboBox::showPopup() {
    if (d->m_popup || !canShowPopup() || !isEnabled())
        return;

    d->m_popupNavigation = false;
    auto* popup = createPopup();
    if (!popup)
        return;
    d->m_popup = popup;
    if (d->m_popupStyle)
        popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, popup->popupStyle())));
    if (d->m_popupListStyle)
        popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, popup->listStyle())));
    popup->setIconHint(d->m_itemIconHint);
    if (d->m_popupScrollBarStyle)
        popup->setScrollBarStyle(*d->m_popupScrollBarStyle);
    if (!d->m_popupScrollBarStyleSheet.isNull())
        popup->setScrollBarStyleSheet(d->m_popupScrollBarStyleSheet);
    popup->setGlassBackdropOwner(this);
    popup->setGlassStyle(glassStyle());

    connect(popup, &ComboListPopup::modelIndexChosen, this, [this](const QModelIndex& index) {
        QPointer<ComboBox> guard(this);
        choosePopupIndex(index);
        if (!guard)
            return;
        emit activated(currentIndex());
        if (!guard)
            return;
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        emit textActivated(currentText());
        if (!guard)
            return;
#endif
        hidePopup();
    });
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), popup, [this, popup](int row) {
        popup->setCurrentModelIndex(model()->index(row, modelColumn(), rootModelIndex()));
    });
    connect(popup, &BasePopupDlg::closeRequested, this, [this, popup] {
        if (d->m_popup == popup) {
            d->m_popup = nullptr;
            d->m_popupOpen = false;
            popupClosed();
            refreshState();
        }
    });
    connect(popup, &QObject::destroyed, this, [this] {
        if (!d->m_popup) {
            d->m_popupOpen = false;
            refreshState();
        }
    });

    QPointer<ComboBox> guard(this);
    emit popupAboutToShow(popup);
    if (!guard || d->m_popup != popup)
        return;
    popup->view()->setIconSize(iconSize());
    popup->setItems(model(), popupRootModelIndex(), modelColumn(), currentIndex(), maxVisibleItems(), resolvedPopupWidth());
    configurePopup(popup);
    popup->moveToTargetBottom(this, d->m_popupAlign);
    d->m_popupOpen = true;
    refreshState();
    popup->show();
}

void ComboBox::hidePopup() {
    d->m_popupNavigation = false;
    if (d->m_popup) {
        ComboListPopup* popup = d->m_popup;
        d->m_popup = nullptr;
        popupClosed();
        popup->close();
    }
    d->m_popupOpen = false;
    refreshState();
}

QColor ComboBox::targetBorderColor() const {
    if (!isEnabled())
        return d->m_disabledBorderColor;
    if (d->m_hasError)
        return d->m_errorBorderColor;
    QWidget* focused = QApplication::focusWidget();
    if (d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused)))
        return d->m_focusBorderColor;
    if (d->m_hovered)
        return d->m_hoverBorderColor;
    return d->m_normalBorderColor;
}

QColor ComboBox::targetBackgroundColor() const {
    QWidget* focused = QApplication::focusWidget();
    const bool isFocused = d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused));
    const SurfaceFill fill = d->m_backgroundFill.resolve(isEnabled(), d->m_hasError, isFocused, d->m_hovered);
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void ComboBox::refreshState(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, targetBorderColor(), immediate || !isVisible());
    QWidget* focused = QApplication::focusWidget();
    const bool isFocused = d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused));
    d->m_backgroundFill.refresh(isEnabled(), d->m_hasError, isFocused, d->m_hovered, immediate);
}

void ComboBox::syncEditor() {
    updateCompleter();
    QLineEdit* editor = lineEdit();
    if (editor == d->m_editor)
        return;
    if (d->m_editor) {
        d->m_editor->removeEventFilter(this);
        disconnect(d->m_editor, &QLineEdit::textEdited, this, nullptr);
    }
    d->m_editor = editor;
    d->m_preediting = false;
    if (!d->m_editor)
        return;
    InputContextMenu::install(d->m_editor);
    d->m_editor->setFrame(false);
    d->m_editor->setAutoFillBackground(false);
    d->m_editor->installEventFilter(this);
    connect(editor, &QLineEdit::returnPressed, this, [this, editor = QPointer<QLineEdit>(editor)] {
        if (editor && editor == lineEdit() && !editor->isReadOnly())
            clearFocus();
    }, Qt::QueuedConnection);
    connect(d->m_editor.data(), &QLineEdit::textEdited, this, [this] {
        d->m_popupNavigation = false;
        // Run after textEdited handlers so derived controls can update their query first.
        QTimer::singleShot(0, this, [this] {
            if (d->m_popupOnEdit && isEditable() && isEnabled() && lineEdit()
                && lineEdit()->hasFocus() && !lineEdit()->isReadOnly() && !currentPopup())
                showPopup();
        });
    });
    updateEditorPalette();
    updateEditorMargins();
}

void ComboBox::updateCompleter() {
    QCompleter* current = completer();
    if (d->m_inlineCompleter && (!d->m_popupOnEdit || current != d->m_inlineCompleter)) {
        d->m_inlineCompleter->setCompletionMode(d->m_savedCompletionMode);
        d->m_inlineCompleter = nullptr;
    }
    if (d->m_popupOnEdit && current && !d->m_inlineCompleter) {
        d->m_inlineCompleter = current;
        d->m_savedCompletionMode = current->completionMode();
        current->setCompletionMode(QCompleter::InlineCompletion);
    }
}

void ComboBox::updateEditorPalette() {
    if (!d->m_editor)
        return;
    QPalette colors = d->m_editor->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, d->m_disabledTextColor);
    d->m_editor->setPalette(colors);
}

void ComboBox::updateEditorMargins() {
    if (!d->m_editor)
        return;

    const int inset = d->m_borderVisible ? d->m_borderWidth : 0;
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    QRect editorRect = rect().adjusted(qMax(inset, margins.left()), qMax(inset, margins.top()),
                                       -qMax(inset, margins.right()), -qMax(inset, margins.bottom()));
    const QRect buttonRect = arrowButtonRect();
    if (!buttonRect.isEmpty()) {
        if (layoutDirection() == Qt::RightToLeft)
            editorRect.setLeft(qMax(editorRect.left(), buttonRect.right() + 1));
        else
            editorRect.setRight(qMin(editorRect.right(), buttonRect.left() - 1));
    }

    d->m_editor->setGeometry(editorRect);
    d->m_editor->setTextMargins(d->m_contentPadding, 0, d->m_contentPadding, 0);
}

int ComboBox::arrowButtonWidth() const {
    return d->m_arrowVisible ? d->m_arrowIconSize.width() + d->m_arrowRightMargin : 0;
}

QRect ComboBox::arrowButtonRect() const {
    if (!d->m_arrowVisible)
        return QRect();

    const QRect inner = WidgetMarginUtils::contentRect(*this);
    const int buttonWidth = qMin(inner.width(), arrowButtonWidth());
    if (buttonWidth <= 0 || inner.height() <= 0)
        return QRect();
    if (layoutDirection() == Qt::RightToLeft)
        return QRect(inner.left(), inner.top(), buttonWidth, inner.height());
    return QRect(inner.right() + 1 - buttonWidth, inner.top(), buttonWidth, inner.height());
}

void ComboBox::mousePressEvent(QMouseEvent* event) {
    if (isEditable() && event->button() == Qt::LeftButton && arrowButtonRect().contains(event->pos())) {
        event->accept();
        if (d->m_popup)
            hidePopup();
        else
            showPopup();
        return;
    }

    QComboBox::mousePressEvent(event);
}

bool ComboBox::event(QEvent* event) {
    if (event->type() == QEvent::Enter)
        d->m_hovered = true;
    if (event->type() == QEvent::Leave)
        d->m_hovered = false;

    const bool handled = QComboBox::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshState();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            syncEditor();
            updateEditorPalette();
            updateEditorMargins();
            updateGeometry();
            break;
        case QEvent::ContentsRectChange:
            syncEditor();
            updateEditorMargins();
            updateGeometry();
            break;
        case QEvent::LayoutDirectionChange:
        case QEvent::Resize:
        case QEvent::FontChange:
        case QEvent::LayoutRequest:
        case QEvent::Show:
            syncEditor();
            updateEditorMargins();
            break;
        default:
            break;
    }
    return handled;
}

void ComboBox::paintEvent(QPaintEvent*) {
    syncEditor();
    updateEditorMargins();

    QPainter painter(this);
    const QRectF bounds(rect());
    const qreal strokeWidth = d->m_borderVisible ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, bounds, animatedBorderColor(), strokeWidth);
    const SurfaceGeometry geometry = SurfaceGeometry::fromRect(bounds, d->m_cornerRadius, false, strokeWidth, border.rect);

    d->m_activePaintGeometry = &geometry;
    drawFrame(painter, bounds);
    d->m_activePaintGeometry = nullptr;

    const QRectF inner = WidgetMarginUtils::contentRectF(*this);
    if (!inner.isEmpty()) {
        const bool rightToLeft = layoutDirection() == Qt::RightToLeft;
        if (d->m_arrowVisible && !d->m_arrowIcon.isNull()) {
            const qreal arrowX = rightToLeft ? inner.left() + d->m_arrowRightMargin : inner.right() - d->m_arrowRightMargin - d->m_arrowIconSize.width();
            const QRectF arrowRect(arrowX, inner.center().y() - d->m_arrowIconSize.height() / 2.0, d->m_arrowIconSize.width(), d->m_arrowIconSize.height());
            drawArrow(painter, arrowRect);
        }

        if (!isEditable()) {
            const qreal arrowSpace = arrowButtonWidth();
            QRectF textRect = inner.adjusted(d->m_contentPadding, 0, -d->m_contentPadding, 0);
            if (rightToLeft)
                textRect.setLeft(textRect.left() + arrowSpace);
            else
                textRect.setRight(textRect.right() - arrowSpace);

            drawContent(painter, textRect);
        }
    }

    if (d->m_pipeline && !geometry.isEmpty())
        d->m_pipeline->paintAfterContent(painter, geometry);
}

void ComboBox::drawFrame(QPainter& painter, const QRectF& rect) {
    if (rect.isEmpty())
        return;

    painter.setRenderHint(QPainter::Antialiasing);
    const qreal strokeWidth = d->m_borderVisible ? qreal(d->m_borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, rect, animatedBorderColor(), strokeWidth);
    const SurfaceGeometry geometry = (d->m_activePaintGeometry && d->m_activePaintGeometry->outerRect() == rect)
        ? *d->m_activePaintGeometry
        : SurfaceGeometry::fromRect(rect, d->m_cornerRadius, false, strokeWidth, border.rect);

    d->m_pipeline->paintBeforeContent(
        painter, geometry,
        [this, &geometry](QPainter& targetPainter) {
            d->m_backgroundFill.paint(targetPainter, geometry.effectiveFillRect(), d->m_cornerRadius);
        },
        [this, &border, &geometry](QPainter& targetPainter) {
            if (border.pen.style() != Qt::NoPen) {
                targetPainter.setBrush(Qt::NoBrush);
                targetPainter.setPen(border.pen);
                targetPainter.drawRoundedRect(geometry.effectiveFillRect(), d->m_cornerRadius, d->m_cornerRadius);
            }
        });
}

void ComboBox::drawArrow(QPainter& painter, const QRectF& arrowRect) {
    IconPainter::draw(painter, arrowRect, d->m_arrowIcon, d->m_arrowIconHint ? (isEnabled() ? d->m_textColor : d->m_disabledTextColor) : QColor(),
                      isEnabled() ? QIcon::Normal : QIcon::Disabled);
}

void ComboBox::drawContent(QPainter& painter, const QRectF& contentRect) {
    const bool rightToLeft = layoutDirection() == Qt::RightToLeft;
    QRectF textRect = contentRect;
    const QIcon itemIcon = currentIndex() >= 0 ? this->itemIcon(currentIndex()) : QIcon();
    if (!itemIcon.isNull() && !textRect.isEmpty()) {
        const QSizeF itemSize = QSizeF(iconSize()).boundedTo(textRect.size());
        const qreal iconX = rightToLeft ? textRect.right() - itemSize.width() : textRect.left();
        IconPainter::draw(painter, QRectF(QPointF(iconX, textRect.center().y() - itemSize.height() / 2.0), itemSize), itemIcon,
                          d->m_itemIconHint ? (isEnabled() ? d->m_textColor : d->m_disabledTextColor) : QColor(),
                          isEnabled() ? QIcon::Normal : QIcon::Disabled);
        if (rightToLeft)
            textRect.setRight(iconX - 6);
        else
            textRect.setLeft(iconX + itemSize.width() + 6);
    }

    painter.setPen(isEnabled() ? d->m_textColor : d->m_disabledTextColor);
    const QString label = QFontMetricsF(font()).elidedText(displayText(), Qt::ElideRight, qMax(qreal(0), textRect.width()));
    painter.drawText(textRect, Qt::AlignVCenter | (rightToLeft ? Qt::AlignRight : Qt::AlignLeft), label);
}

QColor ComboBox::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor ComboBox::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

ComboListPopup* ComboBox::currentPopup() const {
    return d->m_popup;
}

int ComboBox::resolvedPopupWidth() const {
    if (d->m_popupWidth > 0)
        return d->m_popupWidth;
    return d->m_fitPopupItems ? width() : 0;
}

bool ComboBox::editorIsComposing() const {
    return d->m_preediting;
}

void ComboBox::commitCurrentPopupItem() {
    if (!d->m_popup)
        return;

    const QPointer<ComboBox> guard(this);
    d->m_popup->triggerCurrentItem();
    if (guard && !d->m_popup)
        clearFocus();
}

ComboListPopup* ComboBox::createPopup() {
    return new ComboListPopup(this);
}

bool ComboBox::canShowPopup() const {
    return model()->rowCount(popupRootModelIndex()) > 0;
}

QString ComboBox::displayText() const {
    return currentText();
}

QModelIndex ComboBox::popupRootModelIndex() const {
    return rootModelIndex();
}

void ComboBox::choosePopupIndex(const QModelIndex& index) {
    setCurrentIndex(index.row());
}

void ComboBox::configurePopup(ComboListPopup* popup) {
    if (!isEditable())
        return;

    // Editable combos keep keyboard and IME input in their editor.
    popup->setWindowFlags((popup->windowFlags() & ~Qt::WindowFlags(Qt::WindowType_Mask)) | Qt::Tool | Qt::WindowDoesNotAcceptFocus);
    popup->setAttribute(Qt::WA_ShowWithoutActivating);
    popup->setFocusProxy(nullptr);
    popup->setFocusPolicy(Qt::NoFocus);
    popup->view()->setFocusPolicy(Qt::NoFocus);

    auto* dismissFilter = new PopupDismissFilter(popup, this);
    connect(dismissFilter, &PopupDismissFilter::dismissRequested, popup, &QWidget::close);
    connect(popup, &BasePopupDlg::closeRequested, dismissFilter, &PopupDismissFilter::stop);
}

void ComboBox::popupClosed() {
}

} // namespace animatedwidgets

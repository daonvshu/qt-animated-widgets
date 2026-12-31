#include "animatedwidgets/calendars/calendaryearselectpopup.h"

#include "animatedwidgets/calendars/calendaryearselector.h"
#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QBoxLayout>
#include <QDateTime>
#include <QPointer>
#include <QTimer>

namespace animatedwidgets {

struct CalendarYearSelectPopup::Private {
    CalendarAppearance m_calendarStyle;
    SurfaceFillPainter::Cache m_fillCache;
    QPointer<CalendarYearSelector> yearSelector;
};

CalendarYearSelectPopup::CalendarYearSelectPopup(QWidget* parent)
    : BasePopupDlg(parent, true)
    , d(new Private)
{
    setObjectName(QStringLiteral("CalendarYearSelectPopup"));

    auto vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->setSpacing(0);

    d->yearSelector = new CalendarYearSelector(this);
    connect(d->yearSelector, &CalendarYearSelector::selectedYearChanged, this, [this](int year) {
        QTimer::singleShot(1, this, &BasePopupDlg::close);
        emit yearSelected(year);
    });
    vLayout->addWidget(d->yearSelector);

    resizeContent(280, 41 + 272);
    showArrow(true);
    applyPopupAppearance(d->m_calendarStyle);
    initThemeBinding();
}

CalendarYearSelectPopup::~CalendarYearSelectPopup() = default;

void CalendarYearSelectPopup::setCurrentYear(int year) const {
    if (d->yearSelector)
        d->yearSelector->setCurrentSelectedYear(year);
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarYearSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarYearSelectPopup::setCalendarStyle(const CalendarAppearance& style) {
    d->m_calendarStyle = style;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        CalendarThemeBridge::setPopupOverrides(*binding, style);
        return;
    }
    applyPopupAppearance(d->m_calendarStyle);
}

WidgetThemeSpec CalendarYearSelectPopup::buildSurfaceWidgetSpec() const {
    return CalendarThemeBridge::buildPopupSpec();
}

void CalendarYearSelectPopup::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    CalendarThemeBridge::captureDefaults(d->m_calendarStyle, true, defaults);
}

void CalendarYearSelectPopup::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                                bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (CalendarThemeBridge::applyResolvedStyle(target, diff, forceFullSync, true, d->m_calendarStyle, geometryChanged)
        || forceFullSync) {
        applyPopupAppearance(d->m_calendarStyle, false);
        visualChanged = true;
    }
}

void CalendarYearSelectPopup::onThemeContextChanged(ThemeContext* context) {
    BasePopupDlg::onThemeContextChanged(context);
    if (d->yearSelector)
        d->yearSelector->setThemeContext(context);
}

void CalendarYearSelectPopup::onThemeAnchorChanged(QWidget* anchor) {
    BasePopupDlg::onThemeAnchorChanged(anchor);
    if (d->yearSelector) {
        if (ThemeBinding* binding = ThemeBinding::find(d->yearSelector))
            binding->setAnchorWidget(anchor ? anchor : this);
    }
}

void CalendarYearSelectPopup::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    BasePopupDlg::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Popup;
    option.borderWidth = qMax(0, d->m_calendarStyle.popupBorderWidth);
    option.borderVisible = d->m_calendarStyle.popupBorderVisible;
    option.cornerRadius = qMax(0, d->m_calendarStyle.popupCornerRadius);
}

void CalendarYearSelectPopup::initPaintOption(ShadowSurfacePaintOption& option) const {
    BasePopupDlg::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_calendarStyle.popupBackground.isValid()
        ? SurfaceFill::solid(d->m_calendarStyle.popupBackground)
        : SurfaceFill::none();
    option.surface.border = d->m_calendarStyle.popupBorder;
    option.surface.drawBorder = d->m_calendarStyle.popupBorderVisible && d->m_calendarStyle.popupBorderWidth > 0;
}

SurfaceFillPainter::Cache* CalendarYearSelectPopup::surfaceFillCache() const {
    return &d->m_fillCache;
}

void CalendarYearSelectPopup::applyPopupAppearance(const CalendarAppearance& style, bool syncShadow) {
    setSuppressShadowOverrideRecording(true);
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    arrowFilledColor = style.popupBackground;
    if (syncShadow) {
        setShadowColor(style.shadowColor);
        setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    }
    setSuppressShadowOverrideRecording(false);
    showArrow(style.arrowVisible);
    d->m_fillCache.clear();

    ThemeContext* explicitCtx = themeBinding() ? themeBinding()->explicitContext() : nullptr;
    QWidget* effectiveAnchor = anchorWidget() ? anchorWidget() : this;
    CalendarThemeBridge::configureHostedSelector(d->yearSelector, style, effectiveAnchor, explicitCtx);
    CalendarStyleUtils::applyChildren(this, style, effectiveAnchor);
    update();
}

} // namespace animatedwidgets

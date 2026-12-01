#include "animatedwidgets/scrollbars/scrollbar.h"

#include "animatedwidgets/scrollbars/scrollbarhandleanimation.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QTimer>

#include <typeinfo>

namespace animatedwidgets {

ScrollBar::ScrollBar(QWidget* parent)
    : ScrollBar(Qt::Vertical, parent)
{
}

ScrollBar::ScrollBar(Qt::Orientation orientation, QWidget* parent)
    : QScrollBar(orientation, parent)
{
    applyStyleSheet(*this, m_scrollBarStyle);
}

const ScrollBarStyle& ScrollBar::scrollBarStyle() const {
    return m_scrollBarStyle;
}

void ScrollBar::setScrollBarStyle(const ScrollBarStyle& style) {
    m_scrollBarStyle = style;
    m_scrollBarStyle.idleOpacity = qBound(0.0, style.idleOpacity, 1.0);
    if (m_managedByMultilineInput) {
        scheduleStyleUpdate();
        return;
    }

    applyStyleSheet(*this, m_scrollBarStyle);
    emit scrollBarStyleChanged();
}

QColor ScrollBar::handleNormal() const {
    return m_scrollBarStyle.handleNormal;
}

void ScrollBar::setHandleNormal(const QColor& color) {
    setStyleValue(m_scrollBarStyle.handleNormal, color);
}

QColor ScrollBar::handleHover() const {
    return m_scrollBarStyle.handleHover;
}

void ScrollBar::setHandleHover(const QColor& color) {
    setStyleValue(m_scrollBarStyle.handleHover, color);
}

QColor ScrollBar::handlePressed() const {
    return m_scrollBarStyle.handlePressed;
}

void ScrollBar::setHandlePressed(const QColor& color) {
    setStyleValue(m_scrollBarStyle.handlePressed, color);
}

QColor ScrollBar::handleDisabled() const {
    return m_scrollBarStyle.handleDisabled;
}

void ScrollBar::setHandleDisabled(const QColor& color) {
    setStyleValue(m_scrollBarStyle.handleDisabled, color);
}

int ScrollBar::extent() const {
    return m_scrollBarStyle.extent;
}

void ScrollBar::setExtent(int value) {
    setStyleValue(m_scrollBarStyle.extent, value);
}

int ScrollBar::handleThickness() const {
    return m_scrollBarStyle.handleThickness;
}

void ScrollBar::setHandleThickness(int value) {
    setStyleValue(m_scrollBarStyle.handleThickness, value);
}

int ScrollBar::minimumHandleLength() const {
    return m_scrollBarStyle.minimumHandleLength;
}

void ScrollBar::setMinimumHandleLength(int value) {
    setStyleValue(m_scrollBarStyle.minimumHandleLength, value);
}

int ScrollBar::cornerRadius() const {
    return m_scrollBarStyle.cornerRadius;
}

void ScrollBar::setCornerRadius(int value) {
    setStyleValue(m_scrollBarStyle.cornerRadius, value);
}

int ScrollBar::endInset() const {
    return m_scrollBarStyle.endInset;
}

void ScrollBar::setEndInset(int value) {
    setStyleValue(m_scrollBarStyle.endInset, value);
}

int ScrollBar::animationDuration() const {
    return m_scrollBarStyle.animationDuration;
}

void ScrollBar::setAnimationDuration(int duration) {
    setStyleValue(m_scrollBarStyle.animationDuration, qMax(0, duration));
}

bool ScrollBar::isAutoHideEnabled() const {
    return m_scrollBarStyle.autoHideEnabled;
}

void ScrollBar::setAutoHideEnabled(bool enabled) {
    setStyleValue(m_scrollBarStyle.autoHideEnabled, enabled);
}

int ScrollBar::autoHideDelay() const {
    return m_scrollBarStyle.autoHideDelay;
}

void ScrollBar::setAutoHideDelay(int delay) {
    setStyleValue(m_scrollBarStyle.autoHideDelay, qMax(0, delay));
}

int ScrollBar::autoHideAnimationDuration() const {
    return m_scrollBarStyle.autoHideAnimationDuration;
}

void ScrollBar::setAutoHideAnimationDuration(int duration) {
    setStyleValue(m_scrollBarStyle.autoHideAnimationDuration, qMax(0, duration));
}

double ScrollBar::idleOpacity() const {
    return m_scrollBarStyle.idleOpacity;
}

void ScrollBar::setIdleOpacity(double opacity) {
    setStyleValue(m_scrollBarStyle.idleOpacity, qBound(0.0, opacity, 1.0));
}

void ScrollBar::setCustomStyleSheet(const QString& styleSheet) {
    if (m_customStyleSheet == styleSheet && this->styleSheet() == m_generatedStyleSheet + m_customStyleSheet)
        return;

    m_customStyleSheet = styleSheet;
    if (m_managedByMultilineInput) {
        scheduleStyleUpdate();
        return;
    }

    applyStyleSheet(*this, m_scrollBarStyle);
    emit scrollBarStyleChanged();
}

bool ScrollBar::event(QEvent* event) {
    const bool handled = QScrollBar::event(event);
    if ((event->type() == QEvent::StyleChange || event->type() == QEvent::Polish)
        && styleSheet() != m_generatedStyleSheet + m_customStyleSheet) {
        // The Style Editor appends user rules to the current stylesheet before the first polish.
        const QString incoming = styleSheet();
        m_customStyleSheet = incoming.startsWith(m_generatedStyleSheet) ? incoming.mid(m_generatedStyleSheet.size()) : incoming;
        scheduleStyleUpdate();
    }
    return handled;
}

void ScrollBar::scheduleStyleUpdate() {
    if (m_styleUpdatePending)
        return;

    // Qt writes qproperties during polish. Defer replacing the generated stylesheet until polish is finished.
    m_styleUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        m_styleUpdatePending = false;
        if (!m_managedByMultilineInput)
            applyStyleSheet(*this, m_scrollBarStyle);
        emit scrollBarStyleChanged();
    });
}

void ScrollBar::installOn(QAbstractScrollArea& area, Qt::Orientations orientations) {
    auto* itemView = qobject_cast<QAbstractItemView*>(&area);
    for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
        if (!orientations.testFlag(orientation))
            continue;

        const bool vertical = orientation == Qt::Vertical;
        // QPlainTextEdit's original vertical bar is wired to its page navigation.
        if (vertical && qobject_cast<QPlainTextEdit*>(&area))
            continue;

        auto* current = vertical ? area.verticalScrollBar() : area.horizontalScrollBar();
        if (typeid(*current) != typeid(QScrollBar))
            continue;

        auto* bar = new ScrollBar(orientation, &area);
        bar->setObjectName(current->objectName());
        bar->setCustomStyleSheet(current->styleSheet());
        if (vertical)
            area.setVerticalScrollBar(bar);
        else
            area.setHorizontalScrollBar(bar);

        if (itemView) {
            // QAbstractScrollArea restores its own connections only after replacing a bar.
            connect(bar, SIGNAL(actionTriggered(int)), itemView, vertical ? SLOT(verticalScrollbarAction(int)) : SLOT(horizontalScrollbarAction(int)));
            connect(bar, SIGNAL(valueChanged(int)), itemView, vertical ? SLOT(verticalScrollbarValueChanged(int)) : SLOT(horizontalScrollbarValueChanged(int)));
        }

        connect(bar, &ScrollBar::scrollBarStyleChanged, &area, [&area] {
            QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
        });
        QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
    }
}

void ScrollBar::applyStyle(QScrollBar& bar, const ScrollBarStyle& style) {
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar))
        scrollBar->setScrollBarStyle(style);
    else
        applyStyleSheet(bar, style);
}

void ScrollBar::applyStyleSheet(QScrollBar& bar, const ScrollBarStyle& style) {
    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int handleInset = extent - thickness;
    const int leadingInset = handleInset / 2;
    const int trailingInset = handleInset - leadingInset;

    QString sheet = QStringLiteral(R"(
QScrollBar {
    background: transparent;
    border: none;
}
QScrollBar:vertical {
    width: %1px;
    margin: %2px 0;
}
QScrollBar:horizontal {
    height: %1px;
    margin: 0 %2px;
}
QScrollBar::handle {
    background: %3;
    border: none;
    border-radius: %4px;
}
QScrollBar::handle:vertical {
    min-height: %5px;
    margin: 0 %6px 0 %7px;
}
QScrollBar::handle:horizontal {
    min-width: %5px;
    margin: %7px 0 %6px 0;
}
QScrollBar::handle:hover {
    background: %8;
}
QScrollBar::handle:pressed {
    background: %9;
}
QScrollBar::handle:disabled {
    background: %10;
}
QScrollBar::add-page,
QScrollBar::sub-page {
    background: transparent;
}
QScrollBar::add-line,
QScrollBar::sub-line {
    width: 0;
    height: 0;
    background: transparent;
    border: none;
}
)")
                              .arg(extent)
                              .arg(qMax(0, style.endInset))
                              .arg(style.handleNormal.name(QColor::HexArgb))
                              .arg(qBound(0, style.cornerRadius, thickness / 2))
                              .arg(qMax(1, style.minimumHandleLength))
                              .arg(trailingInset)
                              .arg(leadingInset)
                              .arg(style.handleHover.name(QColor::HexArgb))
                              .arg(style.handlePressed.name(QColor::HexArgb))
                              .arg(style.handleDisabled.name(QColor::HexArgb));
    bool useNativeHandle = false;
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar)) {
        static const QRegularExpression handleSelector(QStringLiteral(R"(::\s*handle\b)"), QRegularExpression::CaseInsensitiveOption);
        useNativeHandle = handleSelector.match(scrollBar->m_customStyleSheet).hasMatch();
        scrollBar->m_generatedStyleSheet = sheet;
        sheet += scrollBar->m_customStyleSheet;
    }

    if (bar.styleSheet() != sheet) {
        bar.setStyleSheet(sheet);
        bar.setAttribute(Qt::WA_OpaquePaintEvent, false);
        bar.updateGeometry();
    }
    ScrollBarHandleAnimation::apply(bar, style, useNativeHandle);
}

} // namespace animatedwidgets

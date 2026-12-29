#include "stylepreviewcanvas.h"

#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/themecodec.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <QEvent>
#include <QFileInfo>
#include <QJsonObject>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPointer>
#include <QVBoxLayout>

class StylePreviewCanvas::BoundsOverlay : public QWidget {
public:
    explicit BoundsOverlay(QWidget* parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }

    void setOverlay(const QColor& color, const QRect& bounds) {
        if (m_color == color && m_bounds == bounds)
            return;
        m_color = color;
        m_bounds = bounds;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (!m_color.isValid() || m_bounds.isEmpty())
            return;

        QPainter painter(this);
        QPen pen(m_color, 1.0, Qt::CustomDashLine);
        pen.setCosmetic(true);
        pen.setDashPattern({4.0, 3.0});
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(m_bounds).adjusted(0.5, 0.5, -0.5, -0.5));
    }

private:
    QColor m_color;
    QRect m_bounds;
};

StylePreviewCanvas::StylePreviewCanvas()
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint)
{
    m_previewThemeScope = animatedwidgets::ThemeScope::ensure(
        this, animatedwidgets::ThemeScope::Mode::Replace, &m_previewThemeContext);
    createLayout();
}

StylePreviewCanvas::~StylePreviewCanvas() = default;

animatedwidgets::ThemeContext& StylePreviewCanvas::previewThemeContext() {
    return m_previewThemeContext;
}

animatedwidgets::ThemeScope* StylePreviewCanvas::previewThemeScope() const {
    return m_previewThemeScope;
}

StylePreviewCanvas::ScopeSyncState StylePreviewCanvas::syncScopeToCommittedTheme(
    quint64* syncedSerialOut, quint64* syncedRevisionOut) {
    QPointer<StylePreviewCanvas> selfGuard(this);
    QPointer<animatedwidgets::ThemeScope> scopeGuard(m_previewThemeScope);
    const quint64 syncSerial = ++m_previewThemeSyncSerial;
    const quint64 committedRevision = m_previewThemeContext.themeManager().revision();
    if (syncedSerialOut)
        *syncedSerialOut = syncSerial;
    if (syncedRevisionOut)
        *syncedRevisionOut = committedRevision;
    if (!scopeGuard)
        return ScopeSyncState::Synced;

    const animatedwidgets::ThemeSnapshotPtr committed =
        m_previewThemeContext.themeManager().currentSnapshot();
    const bool hasCommitted = committed && committed->isValid();
    const animatedwidgets::NativeStyleSheetPolicy targetPolicy =
        (hasCommitted && !committed->nativeStyleSheet().isEmpty())
            ? animatedwidgets::NativeStyleSheetPolicy::Replace
            : animatedwidgets::NativeStyleSheetPolicy::Preserve;

    scopeGuard->setNativeStyleSheetPolicy(targetPolicy);
    if (!selfGuard)
        return ScopeSyncState::Destroyed;
    if (m_previewThemeSyncSerial != syncSerial
        || m_previewThemeContext.themeManager().revision() != committedRevision) {
        return ScopeSyncState::Superseded;
    }
    if (!scopeGuard || scopeGuard != m_previewThemeScope)
        return ScopeSyncState::Synced;

    if (hasCommitted)
        scopeGuard->setTheme(animatedwidgets::Theme::fromSnapshot(committed));
    else
        scopeGuard->clearTheme();
    if (!selfGuard)
        return ScopeSyncState::Destroyed;
    if (m_previewThemeSyncSerial != syncSerial
        || m_previewThemeContext.themeManager().revision() != committedRevision) {
        return ScopeSyncState::Superseded;
    }
    return ScopeSyncState::Synced;
}

bool StylePreviewCanvas::setPreviewTheme(const std::optional<animatedwidgets::Theme>& theme, QString* errorOut) {
    QPointer<StylePreviewCanvas> selfGuard(this);
    const std::optional<animatedwidgets::Theme> previousTheme =
        m_previewThemeContext.themeManager().currentTheme();

    const auto submitToManager = [this](const std::optional<animatedwidgets::Theme>& target) {
        return target.has_value()
            ? m_previewThemeContext.themeManager().setTheme(*target)
            : m_previewThemeContext.themeManager().resetTheme();
    };

    const animatedwidgets::ThemeCommitReport commitReport = submitToManager(theme);
    if (!selfGuard)
        return false;

    if (!commitReport.ok) {
        if (errorOut) {
            if (!commitReport.validationErrors.isEmpty()) {
                const auto& first = commitReport.validationErrors.first();
                *errorOut = first.field.isEmpty()
                    ? QStringLiteral("Invalid preview theme: %1").arg(first.message)
                    : QStringLiteral("Invalid preview theme at '%1': %2").arg(first.field, first.message);
            } else {
                *errorOut = QStringLiteral("Invalid preview theme.");
            }
        }
        return false;
    }

    // Reentrant calls only enqueue onto ThemeManager; the outer call synchronizes the scope once drained.
    if (commitReport.queued)
        return true;

    quint64 syncedSerial = 0;
    quint64 syncedRevision = 0;
    const ScopeSyncState syncState = syncScopeToCommittedTheme(&syncedSerial, &syncedRevision);
    if (syncState == ScopeSyncState::Destroyed)
        return false;
    if (syncState == ScopeSyncState::Superseded)
        return true;

    if (!syncPreviewBindings(errorOut)) {
        if (!selfGuard)
            return false;
        if (m_previewThemeSyncSerial != syncedSerial
            || m_previewThemeContext.themeManager().revision() != syncedRevision) {
            return true;
        }

        // Roll back both manager and scope together to the last valid theme.
        const animatedwidgets::ThemeSnapshotPtr committedNow =
            m_previewThemeContext.themeManager().currentSnapshot();
        const animatedwidgets::ThemeSnapshotPtr previousSnap =
            previousTheme.has_value() ? previousTheme->snapshot() : animatedwidgets::ThemeSnapshotPtr{};
        const bool differsFromPrevious =
            (committedNow != previousSnap)
            && !(committedNow && previousSnap && (*committedNow == *previousSnap));
        if (differsFromPrevious) {
            const animatedwidgets::ThemeCommitReport rollbackReport = submitToManager(previousTheme);
            if (!selfGuard)
                return false;
            if (rollbackReport.ok && !rollbackReport.queued) {
                const ScopeSyncState rollbackSync = syncScopeToCommittedTheme();
                if (rollbackSync != ScopeSyncState::Synced)
                    return false;
                syncPreviewBindings(nullptr);
            }
        }
        return false;
    }
    return true;
}

bool StylePreviewCanvas::syncPreviewBindings(QString* errorOut) {
    const QVector<animatedwidgets::ThemeBinding*> rawBindings =
        animatedwidgets::ThemeBinding::collectSubtreeBindings(this);
    QVector<QPointer<animatedwidgets::ThemeBinding>> bindings;
    bindings.reserve(rawBindings.size());
    for (animatedwidgets::ThemeBinding* binding : rawBindings) {
        if (binding)
            bindings.append(binding);
    }

    for (const QPointer<animatedwidgets::ThemeBinding>& binding : bindings) {
        if (!binding)
            continue;
        if (!binding->isDirty() && !binding->isFailedForCurrentTarget() && binding->hasAppliedStyle())
            continue;

        animatedwidgets::ThemeCommitDiagnostic diag;
        binding->clearFailureState();
        const auto outcome = binding->syncNow(true, &diag);
        if (outcome == animatedwidgets::ThemeBinding::SyncOutcome::Destroyed)
            continue;
        if (outcome == animatedwidgets::ThemeBinding::SyncOutcome::Failed) {
            if (errorOut) {
                const QString selector = diag.selector.isEmpty()
                    ? (binding ? binding->selector().toString() : QString())
                    : diag.selector;
                const QString field = diag.field.isEmpty() ? QStringLiteral("theme") : diag.field;
                const QString reason = diag.reason.isEmpty()
                    ? QStringLiteral("Style commit failed")
                    : diag.reason;
                *errorOut = QStringLiteral("Preview theme apply failed for '%1' at '%2': %3")
                                .arg(selector, field, reason);
            }
            return false;
        }
    }
    return true;
}

bool StylePreviewCanvas::applyThemeValue(const QJsonValue& themeValue, QString* errorOut) {
    if (themeValue.isObject()) {
        QVector<animatedwidgets::StyleValidationError> errors;
        const animatedwidgets::Theme decoded = animatedwidgets::ThemeCodec::themeFromJsonObject(
            themeValue.toObject(), &m_previewThemeContext.effectSchemas(), &errors);
        if (!decoded.isValid()) {
            if (errorOut) {
                QString detail = QStringLiteral("Invalid preview theme JSON.");
                if (!errors.isEmpty()) {
                    const auto& first = errors.first();
                    const QString loc = first.selector.isEmpty()
                        ? first.field
                        : QStringLiteral("%1 (%2)").arg(first.field, first.selector);
                    detail = loc.isEmpty()
                        ? QStringLiteral("Invalid preview theme: %1").arg(first.message)
                        : QStringLiteral("Invalid preview theme at '%1': %2").arg(loc, first.message);
                }
                *errorOut = detail;
            }
            return false;
        }
        return setPreviewTheme(decoded, errorOut);
    }

    if (themeValue.isString()) {
        const QString id = themeValue.toString();
        if (id == QLatin1String("dark"))
            return setPreviewTheme(animatedwidgets::LegacyThemeBridge::makeDark(), errorOut);
        if (id == QLatin1String("light"))
            return setPreviewTheme(animatedwidgets::LegacyThemeBridge::makeLight(), errorOut);
        if (id.isEmpty())
            return setPreviewTheme(std::nullopt, errorOut);
        if (errorOut)
            *errorOut = QStringLiteral("Unknown preview theme '%1' at 'theme'.").arg(id);
        return false;
    }

    if (themeValue.isNull())
        return setPreviewTheme(std::nullopt, errorOut);

    if (errorOut)
        *errorOut = QStringLiteral("Invalid preview theme type at 'theme'.");
    return false;
}

void StylePreviewCanvas::createLayout() {
    setWindowTitle(QStringLiteral("Widget preview"));
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_boundsOverlay = new BoundsOverlay(this);
    rebuildLayout();
}

void StylePreviewCanvas::rebuildLayout() {
    if (m_layout) {
        if (m_preview)
            m_layout->removeWidget(m_preview);
        delete m_layout;
        m_layout = nullptr;
    }

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSizeConstraint(QLayout::SetNoConstraint);
    m_layout->setAlignment(m_layoutMode == StylePreviewLayoutMode::Fixed ? Qt::Alignment() : Qt::AlignCenter);
    addPreviewToLayout();
    refreshLayout();
}

void StylePreviewCanvas::addPreviewToLayout() {
    if (!m_layout || !m_preview)
        return;

    if (m_layoutMode == StylePreviewLayoutMode::Fixed)
        m_layout->addWidget(m_preview, 0, Qt::AlignCenter);
    else
        m_layout->addWidget(m_preview);
}

void StylePreviewCanvas::addPreview(QWidget* preview) {
    if (m_preview) {
        m_preview->removeEventFilter(this);
        if (m_layout)
            m_layout->removeWidget(m_preview);
    }

    m_preview = preview;
    if (m_preview) {
        addPreviewToLayout();
        m_preview->installEventFilter(this);
    }
    updateBoundsOverlay();
}

void StylePreviewCanvas::setLayoutMode(StylePreviewLayoutMode mode) {
    if (m_layoutMode == mode && m_layout)
        return;

    m_layoutMode = mode;
    rebuildLayout();
}

void StylePreviewCanvas::refreshLayout() {
    if (m_preview)
        m_preview->updateGeometry();
    if (m_layout) {
        m_layout->invalidate();
        m_layout->activate();
    }
    updateBoundsOverlay();
}

QSize StylePreviewCanvas::minimumLayoutSize() const {
    if (!m_layout)
        return QSize(1, 1);
    return m_layout->minimumSize().expandedTo(QSize(1, 1));
}

void StylePreviewCanvas::setBackground(const QColor& color, const QColor& themeColor) {
    if (m_background == color && m_themeBackground == themeColor)
        return;

    m_background = color;
    m_themeBackground = themeColor;
    update();
    animatedwidgets::GlassSurface::refreshWindowBackdrops(this);
}

void StylePreviewCanvas::setBackgroundImage(const QString& filePath) {
    const QDateTime modified = filePath.isEmpty() ? QDateTime() : QFileInfo(filePath).lastModified();
    if (m_backgroundImagePath == filePath && m_backgroundImageModified == modified)
        return;

    m_backgroundImagePath = filePath;
    m_backgroundImageModified = modified;
    m_backgroundPixmap = filePath.isEmpty() ? QPixmap() : QPixmap(filePath);
    m_scaledBackgroundPixmap = {};
    m_scaledBackgroundSize = {};
    m_scaledBackgroundDpr = 0.0;
    update();
    animatedwidgets::GlassSurface::refreshWindowBackdrops(this);
}

void StylePreviewCanvas::setBoundsOverlay(bool visible, const QColor& color) {
    if (m_boundsVisible == visible && m_boundsColor == color)
        return;

    m_boundsVisible = visible;
    m_boundsColor = color;
    updateBoundsOverlay();
}

bool StylePreviewCanvas::event(QEvent* event) {
    const bool handled = QWidget::event(event);
    switch (event->type()) {
        case QEvent::Resize:
        case QEvent::Show:
        case QEvent::LayoutRequest:
            updateBoundsOverlay();
            break;
        default:
            break;
    }
    return handled;
}

bool StylePreviewCanvas::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_preview) {
        switch (event->type()) {
            case QEvent::Move:
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::Hide:
                updateBoundsOverlay();
                break;
            case QEvent::Destroy:
                m_preview = nullptr;
                updateBoundsOverlay();
                break;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void StylePreviewCanvas::updateBoundsOverlay() {
    if (!m_boundsOverlay)
        return;

    m_boundsOverlay->setGeometry(rect());
    const QRect bounds = m_preview ? QRect(m_preview->mapTo(this, QPoint(0, 0)), m_preview->size()) : QRect();
    const bool active = m_boundsVisible && m_boundsColor.isValid()
        && m_preview && m_preview->isVisible() && !bounds.isEmpty();
    m_boundsOverlay->setOverlay(m_boundsColor, active ? bounds : QRect());
    m_boundsOverlay->setVisible(active);
    if (active)
        m_boundsOverlay->raise();
}

void StylePreviewCanvas::updateScaledBackgroundPixmap() {
    const qreal dpr = devicePixelRatioF();
    const QSize targetSize(qMax(1, qRound(width() * dpr)), qMax(1, qRound(height() * dpr)));
    if (m_backgroundPixmap.isNull() || width() <= 0 || height() <= 0) {
        m_scaledBackgroundPixmap = {};
        m_scaledBackgroundSize = {};
        m_scaledBackgroundDpr = 0.0;
        return;
    }
    if (!m_scaledBackgroundPixmap.isNull()
        && m_scaledBackgroundSize == targetSize
        && qFuzzyCompare(m_scaledBackgroundDpr, dpr)) {
        return;
    }

    const QSizeF sourceSize(m_backgroundPixmap.size());
    const qreal scale = qMax(targetSize.width() / sourceSize.width(),
                             targetSize.height() / sourceSize.height());
    const QSizeF drawSize(sourceSize.width() * scale, sourceSize.height() * scale);
    const QRectF targetRect((targetSize.width() - drawSize.width()) / 2.0,
                            (targetSize.height() - drawSize.height()) / 2.0,
                            drawSize.width(),
                            drawSize.height());

    QPixmap result(targetSize);
    result.fill(Qt::transparent);
    {
        QPainter pixmapPainter(&result);
        pixmapPainter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        pixmapPainter.drawPixmap(targetRect, m_backgroundPixmap, QRectF(QPointF(0.0, 0.0), sourceSize));
    }
    result.setDevicePixelRatio(dpr);
    m_scaledBackgroundPixmap = std::move(result);
    m_scaledBackgroundSize = targetSize;
    m_scaledBackgroundDpr = dpr;
}

void StylePreviewCanvas::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    const QRect dirty = event->rect();
    if (m_background.isValid() && m_background.alpha() == 255) {
        painter.fillRect(QRectF(dirty), m_background);
    } else {
        QColor base = m_themeBackground.isValid() ? m_themeBackground : palette().color(QPalette::Window);
        base.setAlpha(255);
        painter.fillRect(QRectF(dirty), base);

        constexpr int tileSize = 12;
        const QColor alternate = base.lightness() < 128 ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 20);
        const int firstColumn = dirty.left() / tileSize;
        const int lastColumn = dirty.right() / tileSize;
        const int lastRow = dirty.bottom() / tileSize;
        for (int row = dirty.top() / tileSize; row <= lastRow; ++row) {
            for (int column = firstColumn + (row + firstColumn) % 2; column <= lastColumn; column += 2)
                painter.fillRect(QRectF(column * tileSize, row * tileSize, tileSize, tileSize), alternate);
        }

        if (m_background.isValid())
            painter.fillRect(QRectF(dirty), m_background);
    }

    if (!m_backgroundPixmap.isNull()) {
        updateScaledBackgroundPixmap();
        if (!m_scaledBackgroundPixmap.isNull())
            painter.drawPixmap(0, 0, m_scaledBackgroundPixmap);
    }
}

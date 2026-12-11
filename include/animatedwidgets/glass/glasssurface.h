#pragma once

#include "animatedwidgets/glass/glassstyle.h"

#include <QImage>
#include <QObject>
#include <QPainterPath>
#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QScopedPointer>
#include <QString>

#include <functional>

class QPainter;
class QPixmap;
class QWidget;

namespace animatedwidgets {

class GlassSurface : public QObject {
    Q_OBJECT

public:
    enum class Status {
        Idle,
        Updated,
        Unchanged,
        Failed,
    };
    Q_ENUM(Status)

    struct Stats {
        int captures = 0;
        int blurs = 0;
        int cacheHits = 0;
        int failures = 0;
        qint64 lastCaptureNs = 0;
        qint64 lastBlurNs = 0;
        qint64 lastColorNs = 0;
        qint64 lastTotalNs = 0;
        qint64 cacheBytes = 0;
    };

    explicit GlassSurface(QWidget* target, QObject* parent = nullptr);
    ~GlassSurface() override;

    const GlassStyle& glassStyle() const;
    void setGlassStyle(const GlassStyle& style);

    bool isEnabled() const;
    void setEnabled(bool enabled);

    qreal blurRadius() const;
    void setBlurRadius(qreal radius);
    qreal downsampleRatio() const;
    void setDownsampleRatio(qreal ratio);
    QColor tint() const;
    void setTint(const QColor& color);
    qreal saturation() const;
    void setSaturation(qreal saturation);
    qreal brightness() const;
    void setBrightness(qreal brightness);
    qreal hueDegrees() const;
    void setHueDegrees(qreal degrees);
    bool edgeHighlight() const;
    void setEdgeHighlight(bool enabled);
    QColor edgeHighlightColor() const;
    void setEdgeHighlightColor(const QColor& color);
    bool isRealtime() const;
    void setRealtime(bool realtime);
    GlassStyle::BlurAlgorithm blurAlgorithm() const;
    void setBlurAlgorithm(GlassStyle::BlurAlgorithm algorithm);
    GlassStyle::BlurOutput blurOutput() const;
    void setBlurOutput(GlassStyle::BlurOutput output);

    GlassStyle::BackdropMode backdropMode() const;
    void setBackdropMode(GlassStyle::BackdropMode mode);

    QWidget* sourceWidget() const;
    void setSourceWidget(QWidget* source);
    bool addOverlayWidget(QWidget* widget);
    bool removeOverlayWidget(QWidget* widget);

    void setBackgroundImage(const QImage& image);
    void setBackgroundImage(const QPixmap& pixmap);
    void setImageAnchor(QWidget* anchor, const QPoint& origin = {});

    QWidget* backdropOwner() const;
    void setBackdropOwner(QWidget* owner);

    bool isDesktopCaptureEnabled() const;
    void setDesktopCaptureEnabled(bool enabled);
    bool preparePopupBackdrop(const QRect& sweptGlobalRect = {});
    void setPopupDesktopBackdrop(const QImage& image, const QRect& globalRect);
    void clearPopupDesktopBackdrop();

    void setTargetRectProvider(std::function<QRectF()> provider);
    void setRefreshInterval(int milliseconds);

    void refreshBackdrop();
    void refreshBackdropNow();

    void paintBackdrop(QPainter& painter, const QRectF& rect, qreal cornerRadius, bool circle = false) const;
    void paintBackdrop(QPainter& painter, const QPainterPath& clipPath) const;
    void paintEdgeHighlight(QPainter& painter, const QRectF& rect, qreal cornerRadius, qreal borderWidth = 1.0, bool circle = false) const;
    void paintEdgeHighlight(QPainter& painter, const QPainterPath& strokePath, const QRectF& bounds, qreal borderWidth = 1.0) const;

    Status status() const;
    QString statusMessage() const;
    QImage rawBackdrop() const;
    QImage blurredBackdrop() const;
    QImage displayBackdrop() const;
    QRect backdropGlobalRect() const;
    Stats stats() const;
    void resetStats();

    static bool isActiveGlassWidget(const QWidget* widget);
    static bool isActiveGlassSubtree(const QWidget* widget);
    static bool isRenderingBackdrop();
    static void refreshWindowBackdrops(const QWidget* window);

signals:
    void refreshed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

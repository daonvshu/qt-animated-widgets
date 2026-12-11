#pragma once

#include <QImage>
#include <QList>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QWidget>

namespace animatedwidgets::glassdetail {

struct BackdropRequest {
    QWidget& target;
    QRect globalRect;
    qreal devicePixelRatio = 1.0;
    QWidget* hostWindow = nullptr;
    QImage desktopBackdrop;
    QRect desktopBackdropRect;
};

struct BackdropFrame {
    QImage image;
    QRect globalRect;
    QString error;
};

class BackdropSource {
public:
    virtual ~BackdropSource() = default;
    virtual BackdropFrame capture(const BackdropRequest& request) = 0;
};

class WidgetBackdrop final : public BackdropSource {
public:
    explicit WidgetBackdrop(QWidget* source = nullptr);

    void setSourceWidget(QWidget* source);
    QWidget* sourceWidget() const;
    bool addOverlayWidget(QWidget* widget);
    bool removeOverlayWidget(QWidget* widget);
    const QList<QPointer<QWidget>>& overlayWidgets() const { return m_overlays; }
    BackdropFrame capture(const BackdropRequest& request) override;

private:
    QPointer<QWidget> m_source;
    QList<QPointer<QWidget>> m_overlays;
};

class WindowBackdrop final : public BackdropSource {
public:
    BackdropFrame capture(const BackdropRequest& request) override;
};

class ImageBackdrop final : public BackdropSource {
public:
    explicit ImageBackdrop(QWidget* anchor = nullptr, QPoint originInAnchor = {});

    void setAnchor(QWidget* anchor, const QPoint& originInAnchor = {});
    QWidget* anchorWidget() const;
    bool setImage(const QImage& image);
    BackdropFrame capture(const BackdropRequest& request) override;

private:
    QImage m_image;
    QPointer<QWidget> m_anchor;
    bool m_hasAnchor = false;
    QPoint m_origin;
};

class BackdropUtils final {
public:
    static bool isRenderingBackdrop();
    static bool stacksBelowTarget(QWidget& widget, QWidget& target);
    static QImage captureDesktopRegion(const QRect& globalRect, qreal devicePixelRatio);
};

} // namespace animatedwidgets::glassdetail

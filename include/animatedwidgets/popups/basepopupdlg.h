#pragma once

#include "animatedwidgets/shadow/shadowwidget.h"

#include <QScopedPointer>
#include <QRect>

namespace animatedwidgets {

class PopupAnimation;

class BasePopupDlg : public ShadowWidget {
    Q_OBJECT
    Q_PROPERTY(bool keepInsideHostWindow READ keepInsideHostWindow WRITE setKeepInsideHostWindow)

public:
    explicit BasePopupDlg(QWidget* parent = nullptr);
    ~BasePopupDlg() override;

    void moveTo(const QPoint& pos, Qt::Edge edgeAlign = Qt::TopEdge, Qt::Alignment posAlign = Qt::AlignHCenter);
    void moveToTargetBottom(const QWidget* target, Qt::Alignment posAlign = Qt::AlignLeft, int yOffset = 4);
    void moveToTargetTop(const QWidget* target, Qt::Alignment posAlign = Qt::AlignLeft, int yOffset = 4);
    void moveToTargetLeft(const QWidget* target, Qt::Alignment posAlign = Qt::AlignTop, int xOffset = 4);
    void moveToTargetRight(const QWidget* target, Qt::Alignment posAlign = Qt::AlignTop, int xOffset = 4);
    void moveToTargetBottom(const QRect& targetRectGlobal, Qt::Alignment posAlign = Qt::AlignLeft, int yOffset = 4);
    void moveToTargetTop(const QRect& targetRectGlobal, Qt::Alignment posAlign = Qt::AlignLeft, int yOffset = 4);
    void moveToTargetLeft(const QRect& targetRectGlobal, Qt::Alignment posAlign = Qt::AlignTop, int xOffset = 4);
    void moveToTargetRight(const QRect& targetRectGlobal, Qt::Alignment posAlign = Qt::AlignTop, int xOffset = 4);
    PopupAnimation* popupAnimation() const;
    void setPopupAnimation(PopupAnimation* animation);
    bool keepInsideHostWindow() const;
    void setKeepInsideHostWindow(bool enabled);
    QWidget* anchorWidget() const;
    void setAnchorWidget(QWidget* anchor);

    void setVisible(bool visible) override;

signals:
    void closeRequested();
    void popClosed();

protected:
    explicit BasePopupDlg(QWidget* parent, bool deferThemeInit);
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    QString themeFamily() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void initLayoutOption(ShadowSurfaceLayoutOption& option) const override;
    void initPaintOption(ShadowSurfacePaintOption& option) const override;
    SurfaceFillPainter::Cache* surfaceFillCache() const override;
    void onThemeEnabledChanged() override;
    void onThemeGeometryChanged() override;

    void updatePopupPlacement();
    void stopShowAnimation();
    QRect screenAvailableRectForPlacement() const;

    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void startHideAnimation();
    void finishClose(int generation);
    void placePopup();
    QRect hostWindowRectForPlacement(const QRect& screenRect) const;
    void resolveEdgeAndAlign(const QRect& bounds, bool bodyOnly, Qt::Edge& edgeAlign, Qt::Alignment& posAlign) const;
    void moveToTarget(const QWidget* target, Qt::Edge edgeAlign, Qt::Alignment posAlign, const QPoint& offset);
    void moveToTargetRect(const QRect& rect, Qt::Edge edge, Qt::Alignment alignment, const QPoint& offset);
    QPoint calcAnchorPoint(Qt::Edge edge, Qt::Alignment alignment) const;
    QRect calcPopupRect(Qt::Edge edge, Qt::Alignment alignment) const;
    QRect bodyRectForPopupRect(const QRect& popupRect) const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

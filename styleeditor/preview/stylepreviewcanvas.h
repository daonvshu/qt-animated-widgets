#pragma once

#include "../document/stylepreviewsettings.h"

#include <QColor>
#include <QPointer>
#include <QSize>
#include <QWidget>

class QVBoxLayout;

class StylePreviewCanvas : public QWidget {
public:
    StylePreviewCanvas();

    void addPreview(QWidget* preview);
    void setLayoutMode(StylePreviewLayoutMode mode);
    void refreshLayout();
    QSize minimumLayoutSize() const;
    void setBackground(const QColor& color, const QColor& themeColor);
    void setBoundsOverlay(bool visible, const QColor& color);

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    class BoundsOverlay;

    void createLayout();
    void rebuildLayout();
    void addPreviewToLayout();
    void updateBoundsOverlay();

    QVBoxLayout* m_layout = nullptr;
    BoundsOverlay* m_boundsOverlay = nullptr;
    QPointer<QWidget> m_preview;
    StylePreviewLayoutMode m_layoutMode = StylePreviewLayoutMode::Fixed;
    QColor m_background;
    QColor m_themeBackground;
    QColor m_boundsColor;
    bool m_boundsVisible = false;
};

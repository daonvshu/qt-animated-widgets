#pragma once

#include "../document/stylepreviewsettings.h"

#include <QColor>
#include <QDateTime>
#include <QPixmap>
#include <QPointer>
#include <QSize>
#include <QString>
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
    void setBackgroundImage(const QString& filePath);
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
    void updateScaledBackgroundPixmap();

    QVBoxLayout* m_layout = nullptr;
    BoundsOverlay* m_boundsOverlay = nullptr;
    QPointer<QWidget> m_preview;
    StylePreviewLayoutMode m_layoutMode = StylePreviewLayoutMode::Fixed;
    QColor m_background;
    QColor m_themeBackground;
    QString m_backgroundImagePath;
    QDateTime m_backgroundImageModified;
    QPixmap m_backgroundPixmap;
    QPixmap m_scaledBackgroundPixmap;
    QSize m_scaledBackgroundSize;
    qreal m_scaledBackgroundDpr = 0.0;
    QColor m_boundsColor;
    bool m_boundsVisible = false;
};

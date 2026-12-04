#pragma once

#include <QColor>
#include <QPointer>
#include <QWidget>

class QVBoxLayout;

class StylePreviewCanvas : public QWidget {
public:
    StylePreviewCanvas();

    void addPreview(QWidget* preview);
    void setBackground(const QColor& color, const QColor& themeColor);
    void setBoundsOverlay(bool visible, const QColor& color);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    class BoundsOverlay;

    void createLayout();
    void updateBoundsOverlay();

    QVBoxLayout* m_layout = nullptr;
    BoundsOverlay* m_boundsOverlay = nullptr;
    QPointer<QWidget> m_preview;
    QColor m_background;
    QColor m_themeBackground;
    QColor m_boundsColor;
    bool m_boundsVisible = false;
};

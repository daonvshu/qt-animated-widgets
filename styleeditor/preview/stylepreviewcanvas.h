#pragma once

#include "../document/stylepreviewsettings.h"

#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/theme/themecontext.h"

#include <QColor>
#include <QDateTime>
#include <QJsonValue>
#include <QPixmap>
#include <QPointer>
#include <QSize>
#include <QString>
#include <QWidget>

class QVBoxLayout;

namespace animatedwidgets {
class ThemeScope;
}

class StylePreviewCanvas : public QWidget {
public:
    StylePreviewCanvas();
    ~StylePreviewCanvas() override;

    animatedwidgets::ThemeContext& previewThemeContext();
    animatedwidgets::ThemeScope* previewThemeScope() const;
    bool setPreviewTheme(const animatedwidgets::ThemePtr& theme, QString* errorOut = nullptr);
    bool applyThemeValue(const QJsonValue& themeValue, QString* errorOut = nullptr);
    bool syncPreviewBindings(QString* errorOut = nullptr);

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

    animatedwidgets::ThemeContext m_previewThemeContext;
    QPointer<animatedwidgets::ThemeScope> m_previewThemeScope;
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

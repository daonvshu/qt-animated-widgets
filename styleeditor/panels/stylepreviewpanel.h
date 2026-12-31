#pragma once

#include "../document/styleeditoritem.h"
#include "ui_stylepreviewpanel.h"

#include <QJsonValue>
#include <QPointer>

class ColorPickerDialog;
class StylePopupDialog;
class StylePreviewClient;
class StyleSheetPopup;
class QWindow;

class StylePreviewPanel : public QWidget {
    Q_OBJECT

public:
    explicit StylePreviewPanel(QWidget* parent = nullptr);
    ~StylePreviewPanel() override;

    void setPreview(const StyleEditorItem* item, const StyleResourceSettings& resources = {});

    QColor previewBackground() const;
    void setPreviewBackground(const QColor& color);

    QString previewBackgroundImage() const;
    void setPreviewBackgroundImage(const QString& filePath);

    void setThemeBackground(const QColor& color);

    QJsonValue previewTheme() const;
    void setPreviewTheme(const QJsonValue& theme);
    void clearPreviewTheme();
    QJsonObject buildPreviewSnapshot() const;

signals:
    void settingsEdited(const StylePreviewSettings& settings);
    void backgroundEdited(const QColor& color);
    void previewStateChanged();
    void previewThemeChanged();
    void styleSheetEdited(const QString& itemId, const QString& styleSheet);
    void dialogRequested(StylePopupDialog* popup);
    void previewUpdated(const QString& itemId, const QList<animatedwidgets::styleeditor::StyleProperty>& properties, const StyleCodePreview& code);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void on_previewLayoutCombo_currentIndexChanged(int index);
    void on_previewWidthSpin_valueChanged(int value);
    void on_previewHeightSpin_valueChanged(int value);
    void on_previewWidthAutoButton_toggled(bool checked);
    void on_previewHeightAutoButton_toggled(bool checked);
    void on_previewMaxWidthSpin_valueChanged(int value);
    void on_previewMaxHeightSpin_valueChanged(int value);
    void on_previewMaxWidthAutoButton_toggled(bool checked);
    void on_previewMaxHeightAutoButton_toggled(bool checked);
    void on_previewBackgroundButton_clicked();
    void on_previewBackgroundImageButton_clicked();
    void on_previewBackgroundImageClearButton_clicked();
    void on_previewBoundsSwitch_toggled(bool checked);
    void on_previewBoundsColorButton_clicked();
    void on_stateCombo_currentIndexChanged(int index);
    void on_styleSheetButton_clicked();
    void on_resetPreviewButton_clicked();
    void on_previewRetryButton_clicked();

private:
    void createLayout();
    void updateSize();
    void updateLayoutModeControls();
    void updateBackground();
    void updateBackgroundImageControls();
    void updateBoundsControls();
    QColor resolvedBoundsColor() const;
    void applySizeInput();
    void applyMaxSizeInput();
    void applyAdaptiveSetting(bool width, bool enabled);
    void applyMaxAdaptiveSetting(bool width, bool enabled);
    void requestPreview();
    void attachWindow(quintptr windowId);
    void detachWindow();
    void receivePreview(const QJsonObject& message);
    void showStatus(const QString& text, bool retry);

    Ui::StylePreviewPanel ui;

    StylePreviewClient* m_client = nullptr;
    QPointer<QWidget> m_container;
    QPointer<QWindow> m_foreignWindow;
    QPointer<ColorPickerDialog> m_colorPopup;
    QPointer<StyleSheetPopup> m_styleSheetPopup;
    StylePreviewSettings m_settings;
    StylePreviewLayoutMode m_layoutMode = StylePreviewLayoutMode::Fixed;
    QColor m_background;
    QString m_backgroundImagePath;
    QColor m_themeBackground;
    QJsonValue m_previewTheme;
    QColor m_boundsColor;
    QSize m_suggestedSize;
    QSize m_sizeHint;
    QJsonObject m_itemData;
    StyleResourceSettings m_resources;
    quint64 m_generation = 0;
    bool m_boundsVisible = false;
    bool m_layoutReady = false;
    bool m_updatingBackground = false;
    bool m_updatingLayoutMode = false;
    bool m_updatingSize = false;
};

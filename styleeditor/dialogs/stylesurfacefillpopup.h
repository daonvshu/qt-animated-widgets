#pragma once

#include "stylepopupdialog.h"
#include "../document/styleresourceentry.h"
#include "../document/styleresourcesettings.h"
#include "animatedwidgets/style/surfacefill.h"
#include "ui_stylesurfacefillpopup.h"

#include <QColor>
#include <QGradient>
#include <QList>
#include <QPointer>
#include <QVector>

#include <functional>

class ColorPickerDialog;
class StyleIconResourcePopup;

class StyleSurfaceFillPopup : public StylePopupDialog {
    Q_OBJECT

public:
    explicit StyleSurfaceFillPopup(const QString& title, const QString& currentCss,
                                   const StyleResourceSettings& resources,
                                   const QList<StyleResourceEntry>& entries,
                                   QWidget* parent = nullptr);

    StyleResourceSettings resourceSettings() const;

signals:
    void fillAccepted(const QString& css);

private slots:
    void on_solidColorButton_clicked();
    void on_linearAngleSpin_valueChanged(int value);
    void on_centerXSpin_valueChanged(int value);
    void on_centerYSpin_valueChanged(int value);
    void on_radiusSpin_valueChanged(int value);
    void on_angleSpin_valueChanged(int value);
    void on_spreadCombo_currentIndexChanged(int index);
    void on_addStopButton_clicked();
    void on_imagePathEdit_textChanged(const QString& text);
    void on_chooseResourceButton_clicked();
    void on_browseFileButton_clicked();
    void on_imageFillModeCombo_currentIndexChanged(int index);
    void on_marginLeftSpin_valueChanged(int value);
    void on_marginTopSpin_valueChanged(int value);
    void on_marginRightSpin_valueChanged(int value);
    void on_marginBottomSpin_valueChanged(int value);
    void on_opacitySlider_valueChanged(int value);
    void on_clearButton_clicked();
    void on_cancelButton_clicked();
    void on_acceptButton_clicked();

private:
    class PreviewCanvas;

    void createLayout();
    void loadFromCss(const QString& css);
    void rebuildGradientRows();
    void rebuildMeshPointRows();
    void rebuildRadialStopRows();
    void refreshSelectionStyles();
    void sortStopsKeepingSelection(int trackIndex);
    void refreshSolidButton();
    void refreshPreview();
    void syncModeVisibility();
    void openColorPicker(const QColor& initial, std::function<void(const QColor&)> onAccepted);
    void editMeshPointColor(int index);
    void editStopColor(int index);
    animatedwidgets::SurfaceFill buildFill(bool resolveImageForPreview) const;

    Ui::StyleSurfaceFillPopup ui;

    PreviewCanvas* m_previewCanvas = nullptr;
    QPointer<ColorPickerDialog> m_colorPopup;
    QPointer<StyleIconResourcePopup> m_resourcePopup;
    StyleResourceSettings m_resources;
    QList<StyleResourceEntry> m_resourceEntries;
    QVector<aw::SpinBox*> m_stopSpinBoxes;
    QVector<aw::SpinBox*> m_meshXSpinBoxes;
    QVector<aw::SpinBox*> m_meshYSpinBoxes;
    QVector<aw::BorderedButton*> m_rowSwatches;

    QColor m_solidColor = QColor(QStringLiteral("#3478f6"));
    QVector<animatedwidgets::SurfaceFill::MeshPoint> m_meshPoints = {
        {QPointF(0.0, 0.0), QColor(QStringLiteral("#667eea"))},
        {QPointF(1.0, 0.0), QColor(QStringLiteral("#f093fb"))},
        {QPointF(0.0, 1.0), QColor(QStringLiteral("#4facfe"))},
        {QPointF(1.0, 1.0), QColor(QStringLiteral("#764ba2"))}
    };
    QGradientStops m_stops = {{0.0, QColor(QStringLiteral("#667eea"))}, {1.0, QColor(QStringLiteral("#764ba2"))}};
    int m_selectedMeshIndex = 0;
    int m_selectedStopIndex = -1;
    QString m_acceptedCss;
    bool m_updating = false;
};

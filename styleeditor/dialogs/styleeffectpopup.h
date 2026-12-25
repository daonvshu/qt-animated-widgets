#pragma once

#include "stylepopupdialog.h"
#include "animatedwidgets/styleeditor/api/styleproperty.h"
#include "ui_styleeffectpopup.h"

#include <QHash>
#include <QList>
#include <QPoint>
#include <QPointer>
#include <QStringList>

class ColorPickerDialog;
class StylePropertyRow;

class StyleEffectPopup : public StylePopupDialog {
    Q_OBJECT

public:
    enum class Mode {
        Add,
        Edit
    };

    struct EffectEntry {
        QString id;
        QString title;
        QStringList parameterNames;
    };

    StyleEffectPopup(Mode mode, const QList<EffectEntry>& effects, const QString& initialEffectId,
                     const QList<animatedwidgets::styleeditor::StyleProperty>& allProperties,
                     QWidget* parent = nullptr);

    Mode mode() const;
    QString currentEffectId() const;
    void setAnchorWidget(QWidget* anchor);
    void syncProperties(const QList<animatedwidgets::styleeditor::StyleProperty>& allProperties);
    void dismissWithoutAnimation();

    void showDialog() override;

signals:
    void effectCandidateChanged(const QString& previousEffectId, const QString& newEffectId);
    void propertyEdited(const QString& name, const QVariant& value);
    void resetEffectRequested(const QString& effectId);
    void effectAdded(const QString& effectId);
    void addCancelled(const QString& effectId);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void on_typeCombo_currentIndexChanged(int index);
    void on_resetButton_clicked();
    void on_cancelButton_clicked();
    void on_acceptButton_clicked();
    void on_closeButton_clicked();
    void on_closeFooterButton_clicked();

private:
    void createLayout();
    void rebuildParameterRows();
    void clearParameterRows();
    void bindParameterRows();
    const animatedwidgets::styleeditor::StyleProperty* findProperty(const QString& name) const;
    void openColorPicker(const QString& propertyName, const QColor& color);
    void cancelAndClose();

    Ui::StyleEffectPopup ui;

    Mode m_mode = Mode::Edit;
    QList<EffectEntry> m_effects;
    QList<animatedwidgets::styleeditor::StyleProperty> m_allProperties;
    QString m_currentEffectId;
    QHash<QString, StylePropertyRow*> m_rows;
    QPointer<ColorPickerDialog> m_colorPopup;
    QPointer<QWidget> m_anchor;
    bool m_updatingCombo = false;
    bool m_committedAdd = false;
    bool m_cancelledNotified = false;
    bool m_dragging = false;
    QPoint m_dragOffset;
};

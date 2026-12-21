#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QColor>
#include <QMargins>
#include <QSharedPointer>
#include <QSize>
#include <QString>

#include <memory>

class QAbstractSpinBox;
class QEvent;
class QLineEdit;
class QPainter;

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;

class SpinBoxAppearance {
public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit SpinBoxAppearance(QAbstractSpinBox* owner);
    ~SpinBoxAppearance();

    void setEditor(QLineEdit* editor);
    void handleEvent(QEvent* event);
    void initLayoutOption(InputLayoutOption& option) const;
    void initPaintOption(InputPaintOption& option) const;
    void paint(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const;
    QMargins rendererInsets() const;
    QColor currentBorderColor() const;
    QColor currentBackgroundColor() const;
    QSize sizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const;
    QSize minimumSizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const;

    void setInputRenderer(const RendererPtr& renderer);
    RendererPtr inputRenderer() const;
    void resetInputRenderer();

    bool hasError() const;
    void setHasError(bool error);

    QColor borderNormal() const;
    void setBorderNormal(const QColor& color);
    QColor borderHover() const;
    void setBorderHover(const QColor& color);
    QColor borderFocus() const;
    void setBorderFocus(const QColor& color);
    QColor borderError() const;
    void setBorderError(const QColor& color);
    QColor borderDisabled() const;
    void setBorderDisabled(const QColor& color);

    QString backgroundNormal() const;
    void setBackgroundNormal(const QString& css);
    void setBackgroundNormal(const QColor& color);
    void setBackgroundNormal(const SurfaceFill& fill);
    QString backgroundHover() const;
    void setBackgroundHover(const QString& css);
    void setBackgroundHover(const QColor& color);
    void setBackgroundHover(const SurfaceFill& fill);
    QString backgroundFocus() const;
    void setBackgroundFocus(const QString& css);
    void setBackgroundFocus(const QColor& color);
    void setBackgroundFocus(const SurfaceFill& fill);
    QString backgroundError() const;
    void setBackgroundError(const QString& css);
    void setBackgroundError(const QColor& color);
    void setBackgroundError(const SurfaceFill& fill);
    QString backgroundDisabled() const;
    void setBackgroundDisabled(const QString& css);
    void setBackgroundDisabled(const QColor& color);
    void setBackgroundDisabled(const SurfaceFill& fill);

    QColor textColor() const;
    void setTextColor(const QColor& color);
    QColor disabledTextColor() const;
    void setDisabledTextColor(const QColor& color);

    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    void setTrailingControlWidth(int width);
    int animationDuration() const;
    void setAnimationDuration(int duration);

    GlassStyle glassStyle() const;
    void setGlassStyle(const GlassStyle& style);
    GlassSurface* glassSurface() const;
    SurfacePipeline* surfacePipeline() const;
    void refreshGlassBackdrop();

private:
    QColor targetBorderColor() const;
    void refresh(bool immediate = false);
    void updateEditorPalette();
    void updateEditorMargins();

    QAbstractSpinBox* m_owner = nullptr;
    QLineEdit* m_editor = nullptr;
    ValueTransition m_borderTransition;
    mutable InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;

    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));

    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));

    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_trailingControlWidth = 0;
    int m_animationDuration = 300;
    bool m_hasError = false;
    bool m_hovered = false;
};

} // namespace animatedwidgets

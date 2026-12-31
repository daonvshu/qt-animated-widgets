#pragma once

#include "animatedwidgets/comboboxes/comboboxrenderer.h"
#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QComboBox>
#include <QEasingCurve>
#include <QIcon>
#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QVector>

namespace animatedwidgets {

class ComboListPopup;
class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
struct SemanticPropertyBinding;
class WidgetStyleData;

class ComboBox : public QComboBox {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool hasError READ hasError WRITE setHasError NOTIFY hasErrorChanged)
    Q_PROPERTY(QColor borderNormal READ borderNormal WRITE setBorderNormal)
    Q_PROPERTY(QColor borderHover READ borderHover WRITE setBorderHover)
    Q_PROPERTY(QColor borderFocus READ borderFocus WRITE setBorderFocus)
    Q_PROPERTY(QColor borderError READ borderError WRITE setBorderError)
    Q_PROPERTY(QColor borderDisabled READ borderDisabled WRITE setBorderDisabled)
    Q_PROPERTY(QString backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QString backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QString backgroundFocus READ backgroundFocus WRITE setBackgroundFocus)
    Q_PROPERTY(QString backgroundError READ backgroundError WRITE setBackgroundError)
    Q_PROPERTY(QString backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor)
    Q_PROPERTY(QColor disabledTextColor READ disabledTextColor WRITE setDisabledTextColor)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding NOTIFY contentPaddingChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type easingCurve READ easingCurve WRITE setEasingCurve)
    Q_PROPERTY(QIcon arrowIcon READ arrowIcon WRITE setArrowIcon)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool itemIconHint READ itemIconHint WRITE setItemIconHint)
    Q_PROPERTY(bool arrowIconHint READ arrowIconHint WRITE setArrowIconHint)
    Q_PROPERTY(QSize arrowIconSize READ arrowIconSize WRITE setArrowIconSize)
    Q_PROPERTY(int arrowRightMargin READ arrowRightMargin WRITE setArrowRightMargin)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible)
    Q_PROPERTY(int popupWidth READ popupWidth WRITE setPopupWidth)
    Q_PROPERTY(bool fitPopupItems READ fitPopupItems WRITE setFitPopupItems)
    Q_PROPERTY(Qt::Alignment popupAlign READ popupAlign WRITE setPopupAlign)
    Q_PROPERTY(bool popupOnEdit READ popupOnEdit WRITE setPopupOnEdit)

    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)

public:
    using RendererPtr = QSharedPointer<const ComboBoxRenderer>;

    explicit ComboBox(QWidget* parent = nullptr);
    ~ComboBox() override;

    // Passing a null pointer or calling resetComboBoxRenderer() selects the shared default renderer.
    void setComboBoxRenderer(const RendererPtr& renderer);
    RendererPtr comboBoxRenderer() const;
    void resetComboBoxRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;

    StateSet currentStyleStates() const;
    SurfaceFill resolvedBackgroundFill(StateSet states = {}) const;
    QColor resolvedBorderColor(StateSet states = {}) const;
    qreal resolvedBorderWidth(StateSet states = {}) const;
    QColor resolvedTextColor(StateSet states = {}) const;

    void setBackgroundFill(StateSet states, const SurfaceFill& fill);
    void setBorderColor(StateSet states, const QColor& color);
    void setTextColor(StateSet states, const QColor& color);

    void resetThemeOverrides();
    void clearBackgroundOverride(StateSet states = {});
    void clearBorderOverride(StateSet states = {});
    void clearTextOverride(StateSet states = {});
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride(StateSet states = {});
    void clearContentPaddingOverride();
    void clearAnimationDurationOverride();
    void clearEasingCurveOverride();
    void clearItemIconHintOverride();
    void clearArrowIconHintOverride();
    void clearRendererOverride();

    SurfaceEffects* effects() const;

    bool addGroupTitle(const QString& text);
    bool insertGroupTitle(int index, const QString& text);
    bool isGroupTitle(int index) const;

    bool popupOnEdit() const;
    void setPopupOnEdit(bool enabled);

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
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type easingCurve() const;
    void setEasingCurve(QEasingCurve::Type curve);

    QIcon arrowIcon() const;
    void setArrowIcon(const QIcon& icon);
    bool iconHint() const;
    void setIconHint(bool enabled);
    bool itemIconHint() const;
    void setItemIconHint(bool enabled);
    bool arrowIconHint() const;
    void setArrowIconHint(bool enabled);
    QSize arrowIconSize() const;
    void setArrowIconSize(const QSize& size);
    int arrowRightMargin() const;
    void setArrowRightMargin(int margin);
    bool arrowVisible() const;
    void setArrowVisible(bool visible);
    int popupWidth() const;
    void setPopupWidth(int width);
    bool fitPopupItems() const;
    void setFitPopupItems(bool enabled);
    Qt::Alignment popupAlign() const;
    void setPopupAlign(Qt::Alignment align);

    DefaultPopupMenuStyle popupStyle() const;
    void setPopupStyle(const DefaultPopupMenuStyle& style);
    DefaultPopupMenuListStyle popupListStyle() const;
    void setPopupListStyle(const DefaultPopupMenuListStyle& style);

    ScrollBarAppearance popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarAppearance& style);
    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showPopup() override;
    void hidePopup() override;

signals:
    void hasErrorChanged(bool error);
    void contentPaddingChanged(int padding);
    void popupAboutToShow(PopupMenu* popup);

protected:
    enum class InitMode {
        Standalone,
        Subclassed
    };

    explicit ComboBox(InitMode initMode, QWidget* parent = nullptr);
    void initThemeBinding();
    ThemeBinding* mutableThemeBinding() const;
    bool isApplyingTheme() const;
    void recomputeLocalResolvedStyle(bool immediate = false);

    virtual QStringList themeTypeChain() const;
    virtual QVector<SemanticPropertyBinding> themeSemanticBindings() const;
    virtual void captureComboThemeDefaults(WidgetStyleData& defaults) const;
    virtual void applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                      bool& geometryChanged, bool& visualChanged);
    virtual void onThemeContextChanged(ThemeContext* context);
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Size hints, hit-testing, and painting use these layout inputs.
    virtual void initLayoutOption(ComboBoxLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(ComboBoxPaintOption& option) const;
    QColor animatedBorderColor() const;
    QColor animatedBackgroundColor() const;
    void mousePressEvent(QMouseEvent* event) override;

    ComboListPopup* currentPopup() const;
    int resolvedPopupWidth() const;
    bool editorIsComposing() const;
    void commitCurrentPopupItem();
    virtual ComboListPopup* createPopup();
    virtual bool canShowPopup() const;
    virtual QString displayText() const;
    virtual QModelIndex popupRootModelIndex() const;
    virtual void choosePopupIndex(const QModelIndex& index);
    virtual void configurePopup(ComboListPopup* popup);
    virtual void popupClosed();

private:
    QMargins rendererInsets() const;
    QColor targetBorderColor() const;
    void refreshState(bool immediate = false);
    void syncEditor();
    void updateCompleter();
    void updateEditorPalette();
    void updateEditorMargins();
    int arrowButtonWidth() const;
    QRect arrowButtonRect() const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ComboBox = animatedwidgets::ComboBox;
#endif

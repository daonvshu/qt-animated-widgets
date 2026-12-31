#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"

namespace animatedwidgets {

class ComboBox;

class CompositeComboBox : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentText READ currentText WRITE setCurrentText NOTIFY currentTextChanged)
    Q_PROPERTY(bool editable READ isEditable WRITE setEditable)
    Q_PROPERTY(bool popupOnEdit READ popupOnEdit WRITE setPopupOnEdit)
    Q_PROPERTY(bool fitPopupItems READ fitPopupItems WRITE setFitPopupItems)
    Q_PROPERTY(bool arrowVisible READ arrowVisible WRITE setArrowVisible)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool itemIconHint READ itemIconHint WRITE setItemIconHint)
    Q_PROPERTY(bool arrowIconHint READ arrowIconHint WRITE setArrowIconHint)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)

    Q_PROPERTY(QString popupScrollBarStyleSheet READ popupScrollBarStyleSheet WRITE setPopupScrollBarStyleSheet)

public:
    explicit CompositeComboBox(QWidget* parent = nullptr);
    ~CompositeComboBox() override;

    ComboBox* editor() const;

    int currentIndex() const;
    void setCurrentIndex(int index);
    QString currentText() const;
    void setCurrentText(const QString& text);
    bool isEditable() const;
    void setEditable(bool editable);
    bool popupOnEdit() const;
    void setPopupOnEdit(bool enabled);
    bool fitPopupItems() const;
    void setFitPopupItems(bool enabled);
    bool arrowVisible() const;
    void setArrowVisible(bool visible);
    bool iconHint() const;
    void setIconHint(bool enabled);
    bool itemIconHint() const;
    void setItemIconHint(bool enabled);
    bool arrowIconHint() const;
    void setArrowIconHint(bool enabled);
    int contentPadding() const;
    void setContentPadding(int padding);

    DefaultPopupMenuStyle popupStyle() const;
    void setPopupStyle(const DefaultPopupMenuStyle& style);
    DefaultPopupMenuListStyle popupListStyle() const;
    void setPopupListStyle(const DefaultPopupMenuListStyle& style);

    ScrollBarAppearance popupScrollBarStyle() const;
    void setPopupScrollBarStyle(const ScrollBarAppearance& style);
    QString popupScrollBarStyleSheet() const;
    void setPopupScrollBarStyleSheet(const QString& styleSheet);

signals:
    void currentIndexChanged(int index);
    void currentTextChanged(const QString& text);
    void popupAboutToShow(PopupMenu* popup);

protected:
    QVector<SemanticPropertyBinding> compositeSemanticBindings(const QString& widgetType) const override;
    void applyCompositeThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                  bool& geometryChanged, bool& visualChanged) override;
    void onGlassChanged() override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CompositeComboBox = animatedwidgets::CompositeComboBox;
#endif

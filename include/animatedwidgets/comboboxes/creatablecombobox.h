#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/comboboxes/searchcombobox.h"

namespace animatedwidgets {

class HoverButton;

class CreatableComboBox : public SearchComboBox {
    Q_OBJECT
    Q_PROPERTY(bool creationEnabled READ creationEnabled WRITE setCreationEnabled)
    Q_PROPERTY(QString createText READ createText WRITE setCreateText)
    Q_PROPERTY(Qt::CaseSensitivity creationCaseSensitivity READ creationCaseSensitivity WRITE setCreationCaseSensitivity)
    Q_PROPERTY(int minimumCreateLength READ minimumCreateLength WRITE setMinimumCreateLength)
    Q_PROPERTY(QColor createButtonContentNormal READ createButtonContentNormal WRITE setCreateButtonContentNormal)
    Q_PROPERTY(QColor createButtonContentHover READ createButtonContentHover WRITE setCreateButtonContentHover)
    Q_PROPERTY(QColor createButtonContentPressed READ createButtonContentPressed WRITE setCreateButtonContentPressed)
    Q_PROPERTY(QColor createButtonBackgroundHover READ createButtonBackgroundHover WRITE setCreateButtonBackgroundHover)
    Q_PROPERTY(QColor createButtonBackgroundPressed READ createButtonBackgroundPressed WRITE setCreateButtonBackgroundPressed)
    Q_PROPERTY(int createButtonCornerRadius READ createButtonCornerRadius WRITE setCreateButtonCornerRadius)

public:
    explicit CreatableComboBox(QWidget* parent = nullptr);
    ~CreatableComboBox() override;

    bool creationEnabled() const;
    void setCreationEnabled(bool enabled);

    QString createText() const;
    void setCreateText(const QString& text);

    Qt::CaseSensitivity creationCaseSensitivity() const;
    void setCreationCaseSensitivity(Qt::CaseSensitivity sensitivity);

    int minimumCreateLength() const;
    void setMinimumCreateLength(int length);

    QColor createButtonContentNormal() const;
    void setCreateButtonContentNormal(const QColor& color);
    QColor createButtonContentHover() const;
    void setCreateButtonContentHover(const QColor& color);
    QColor createButtonContentPressed() const;
    void setCreateButtonContentPressed(const QColor& color);

    QColor createButtonBackgroundHover() const;
    void setCreateButtonBackgroundHover(const QColor& color);
    QColor createButtonBackgroundPressed() const;
    void setCreateButtonBackgroundPressed(const QColor& color);

    int createButtonCornerRadius() const;
    void setCreateButtonCornerRadius(int radius);

    QString creationCandidate() const;
    // Available while the popup is open; the popup owns the button.
    HoverButton* createButton() const;

    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void requestCreation();

signals:
    void createRequested(const QString& text);

protected:
    QStringList themeTypeChain() const override;
    void captureComboThemeDefaults(WidgetStyleData& defaults) const override;
    void applyComboThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                              bool& geometryChanged, bool& visualChanged) override;
    void onThemeContextChanged(ThemeContext* context) override;
    bool event(QEvent* event) override;
    ComboListPopup* createPopup() override;
    bool canShowPopup() const override;
    void configurePopup(ComboListPopup* popup) override;
    void popupClosed() override;

private:
    void applyCreateButtonStyle(const ComboListPopup* popup = nullptr);
    void updateCreationEntry();
    void disconnectCreationModel();
    void selectCreationEntry(bool selected);
    bool navigateCreationEntry(int direction);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CreatableComboBox = animatedwidgets::CreatableComboBox;
#endif

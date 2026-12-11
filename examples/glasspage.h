#pragma once

#include <QWidget>

#include <memory>

namespace Ui {
class GlassPage;
}

namespace animatedwidgets {
class BorderedButton;
class CardBox;
class ComboBox;
class FilledButton;
class LineEdit;
class MultiSelectComboBox;
class OutlineButton;
class SpinBox;
class TagWidget;
} // namespace animatedwidgets

class GlassPage : public QWidget {
    Q_OBJECT

public:
    explicit GlassPage(QWidget* parent = nullptr);
    ~GlassPage() override;

private:
    void buildShowcase();
    void applySettings();

    std::unique_ptr<Ui::GlassPage> m_ui;
    animatedwidgets::CardBox* m_leftCard = nullptr;
    animatedwidgets::CardBox* m_rightCard = nullptr;
    animatedwidgets::FilledButton* m_filledButton = nullptr;
    animatedwidgets::BorderedButton* m_borderedButton = nullptr;
    animatedwidgets::OutlineButton* m_outlineButton = nullptr;
    animatedwidgets::TagWidget* m_tagWidget = nullptr;
    animatedwidgets::LineEdit* m_lineEdit = nullptr;
    animatedwidgets::SpinBox* m_spinBox = nullptr;
    animatedwidgets::ComboBox* m_comboBox = nullptr;
    animatedwidgets::MultiSelectComboBox* m_multiCombo = nullptr;
};

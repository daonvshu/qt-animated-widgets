#pragma once

#include <QWidget>

namespace animatedwidgets {
class OutlineButton;
}

class StyleEffectAddRow : public QWidget {
    Q_OBJECT

public:
    explicit StyleEffectAddRow(QWidget* parent = nullptr);

    void bind(bool enabled);
    void unbind();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void addRequested();

private:
    void createLayout();

    animatedwidgets::OutlineButton* m_addButton = nullptr;
};

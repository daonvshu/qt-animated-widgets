#pragma once

#include <QWidget>

class QLabel;
class QModelIndex;

class StylePropertyGroupRow : public QWidget {
public:
    explicit StylePropertyGroupRow(QWidget* parent = nullptr);

    void bind(const QModelIndex& index);
    void unbind();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    void createLayout();

    QLabel* m_titleLabel = nullptr;
};

#pragma once

#include "animatedwidgets/comboboxes/combobox.h"

#include <QScopedPointer>
#include <QStringList>

namespace animatedwidgets {

class HierarchicalComboBox : public ComboBox {
    Q_OBJECT
    Q_PROPERTY(bool leafOnly READ leafOnly WRITE setLeafOnly)
    Q_PROPERTY(bool showFullPath READ showFullPath WRITE setShowFullPath)
    Q_PROPERTY(QString pathSeparator READ pathSeparator WRITE setPathSeparator)

public:
    explicit HierarchicalComboBox(QWidget* parent = nullptr);
    ~HierarchicalComboBox() override;

    void setModel(QAbstractItemModel* model);
    QModelIndex treeRootIndex() const;
    void setTreeRootIndex(const QModelIndex& index);
    QModelIndex currentModelIndex() const;
    void setCurrentModelIndex(const QModelIndex& index);
    QList<QModelIndex> currentPath() const;
    QStringList currentPathTexts() const;

    bool leafOnly() const;
    void setLeafOnly(bool enabled);
    bool showFullPath() const;
    void setShowFullPath(bool enabled);
    QString pathSeparator() const;
    void setPathSeparator(const QString& separator);

signals:
    void currentModelIndexChanged(const QModelIndex& index);
    void modelIndexActivated(const QModelIndex& index);

protected:
    explicit HierarchicalComboBox(InitMode initMode, QWidget* parent = nullptr);
    QString displayText() const override;
    QModelIndex popupRootModelIndex() const override;
    void choosePopupIndex(const QModelIndex& index) override;

private:
    void notifySelection();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

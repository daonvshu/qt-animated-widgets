#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/inputs/compositeinputbase.h"

namespace animatedwidgets {

class IconLineEdit;

class CompositeLineEdit : public CompositeInputBase {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(bool readOnly READ isReadOnly WRITE setReadOnly)
    Q_PROPERTY(QColor background READ background WRITE setBackground)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool leadingIconHint READ leadingIconHint WRITE setLeadingIconHint)
    Q_PROPERTY(bool trailingIconHint READ trailingIconHint WRITE setTrailingIconHint)

public:
    explicit CompositeLineEdit(QWidget* parent = nullptr);
    ~CompositeLineEdit() override;

    IconLineEdit* editor() const;

    QString text() const;
    void setText(const QString& text);
    QString placeholderText() const;
    void setPlaceholderText(const QString& text);
    bool isReadOnly() const;
    void setReadOnly(bool readOnly);

    QColor background() const;
    void setBackground(const QColor& color);

    int contentPadding() const;
    void setContentPadding(int padding);

    bool iconHint() const;
    void setIconHint(bool enabled);
    bool leadingIconHint() const;
    void setLeadingIconHint(bool enabled);
    bool trailingIconHint() const;
    void setTrailingIconHint(bool enabled);

signals:
    void textChanged(const QString& text);

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CompositeLineEdit = animatedwidgets::CompositeLineEdit;
#endif

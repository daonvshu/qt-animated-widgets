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
    Q_PROPERTY(QString background READ background WRITE setBackground)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint DESIGNABLE false STORED false)
    Q_PROPERTY(bool leadingIconHint READ leadingIconHint WRITE setLeadingIconHint)
    Q_PROPERTY(bool trailingIconHint READ trailingIconHint WRITE setTrailingIconHint)
    Q_PROPERTY(bool leadingIconVisible READ leadingIconVisible WRITE setLeadingIconVisible)
    Q_PROPERTY(double leadingIconRotation READ leadingIconRotation WRITE setLeadingIconRotation)
    Q_PROPERTY(bool leadingIconRotating READ leadingIconRotating WRITE setLeadingIconRotating)
    Q_PROPERTY(double leadingIconRotationSpeed READ leadingIconRotationSpeed WRITE setLeadingIconRotationSpeed)
    Q_PROPERTY(bool trailingIconVisible READ trailingIconVisible WRITE setTrailingIconVisible)
    Q_PROPERTY(double trailingIconRotation READ trailingIconRotation WRITE setTrailingIconRotation)
    Q_PROPERTY(bool trailingIconRotating READ trailingIconRotating WRITE setTrailingIconRotating)
    Q_PROPERTY(double trailingIconRotationSpeed READ trailingIconRotationSpeed WRITE setTrailingIconRotationSpeed)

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

    QString background() const;
    void setBackground(const QString& css);
    void setBackground(const QColor& color);
    void setBackground(const SurfaceFill& fill);

    int contentPadding() const;
    void setContentPadding(int padding);

    bool iconHint() const;
    void setIconHint(bool enabled);
    bool leadingIconHint() const;
    void setLeadingIconHint(bool enabled);
    bool trailingIconHint() const;
    void setTrailingIconHint(bool enabled);
    bool leadingIconVisible() const;
    void setLeadingIconVisible(bool visible);
    double leadingIconRotation() const;
    void setLeadingIconRotation(double degrees);
    bool leadingIconRotating() const;
    void setLeadingIconRotating(bool rotating);
    double leadingIconRotationSpeed() const;
    void setLeadingIconRotationSpeed(double revolutionsPerSecond);
    bool trailingIconVisible() const;
    void setTrailingIconVisible(bool visible);
    double trailingIconRotation() const;
    void setTrailingIconRotation(double degrees);
    bool trailingIconRotating() const;
    void setTrailingIconRotating(bool rotating);
    double trailingIconRotationSpeed() const;
    void setTrailingIconRotationSpeed(double revolutionsPerSecond);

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

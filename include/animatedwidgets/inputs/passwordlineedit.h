#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/inputs/iconlineedit.h"

namespace animatedwidgets {

class PasswordLineEdit : public IconLineEdit {
    Q_OBJECT
    Q_PROPERTY(bool passwordVisible READ passwordVisible WRITE setPasswordVisible)
    Q_PROPERTY(QIcon showPasswordIcon READ showPasswordIcon WRITE setShowPasswordIcon)
    Q_PROPERTY(QIcon hidePasswordIcon READ hidePasswordIcon WRITE setHidePasswordIcon)
    Q_PROPERTY(bool autoHideEnabled READ autoHideEnabled WRITE setAutoHideEnabled)
    Q_PROPERTY(int autoHideDuration READ autoHideDuration WRITE setAutoHideDuration)

public:
    explicit PasswordLineEdit(QWidget* parent = nullptr);
    ~PasswordLineEdit() override;

    bool passwordVisible() const;
    void setPasswordVisible(bool visible);
    QIcon showPasswordIcon() const;
    void setShowPasswordIcon(const QIcon& icon);
    QIcon hidePasswordIcon() const;
    void setHidePasswordIcon(const QIcon& icon);
    bool autoHideEnabled() const;
    void setAutoHideEnabled(bool enabled);
    int autoHideDuration() const;
    void setAutoHideDuration(int duration);

protected:
    QStringList themeTypeChain() const override;
    bool event(QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using PasswordLineEdit = animatedwidgets::PasswordLineEdit;
#endif

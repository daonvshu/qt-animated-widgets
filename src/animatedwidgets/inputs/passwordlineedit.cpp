#include "animatedwidgets/inputs/passwordlineedit.h"

#include <QEvent>
#include <QPointer>
#include <QTimer>

namespace animatedwidgets {

struct PasswordLineEdit::Private {
    explicit Private(PasswordLineEdit* owner)
        : m_autoHideTimer(owner)
    {
    }

    QIcon m_showPasswordIcon;
    QIcon m_hidePasswordIcon;
    QTimer m_autoHideTimer;
    bool m_passwordVisible = false;
    bool m_autoHideEnabled = true;
    int m_autoHideDuration = 3000;
};

PasswordLineEdit::PasswordLineEdit(QWidget* parent)
    : IconLineEdit(InitMode::Subclassed, parent)
    , d(new Private(this))
{
    d->m_showPasswordIcon = QIcon(QStringLiteral(":/animatedwidgets/inputs/eyeopen.svg"));
    d->m_hidePasswordIcon = QIcon(QStringLiteral(":/animatedwidgets/inputs/eyeclosed.svg"));
    setEchoMode(QLineEdit::Password);
    setTrailingIcon(d->m_showPasswordIcon);
    d->m_autoHideTimer.setSingleShot(true);
    connect(&d->m_autoHideTimer, &QTimer::timeout, this, [this] { setPasswordVisible(false); });
    connect(this, &IconLineEdit::trailingIconClicked, this, [this] { setPasswordVisible(!d->m_passwordVisible); });
    initThemeBinding();
}

PasswordLineEdit::~PasswordLineEdit() = default;

QStringList PasswordLineEdit::themeTypeChain() const {
    return {
        QStringLiteral("PasswordLineEdit"),
        QStringLiteral("IconLineEdit"),
        QStringLiteral("LineEdit"),
        QStringLiteral("Input")
    };
}

bool PasswordLineEdit::passwordVisible() const {
    return d->m_passwordVisible;
}

void PasswordLineEdit::setPasswordVisible(bool visible) {
    if (d->m_passwordVisible == visible)
        return;
    d->m_passwordVisible = visible;
    setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
    setTrailingIcon(visible ? d->m_hidePasswordIcon : d->m_showPasswordIcon);
    if (visible && d->m_autoHideEnabled)
        d->m_autoHideTimer.start(d->m_autoHideDuration);
    else
        d->m_autoHideTimer.stop();
}

QIcon PasswordLineEdit::showPasswordIcon() const {
    return d->m_showPasswordIcon;
}

void PasswordLineEdit::setShowPasswordIcon(const QIcon& icon) {
    d->m_showPasswordIcon = icon;
    if (!d->m_passwordVisible)
        setTrailingIcon(icon);
}

QIcon PasswordLineEdit::hidePasswordIcon() const {
    return d->m_hidePasswordIcon;
}

void PasswordLineEdit::setHidePasswordIcon(const QIcon& icon) {
    d->m_hidePasswordIcon = icon;
    if (d->m_passwordVisible)
        setTrailingIcon(icon);
}

bool PasswordLineEdit::autoHideEnabled() const {
    return d->m_autoHideEnabled;
}

void PasswordLineEdit::setAutoHideEnabled(bool enabled) {
    d->m_autoHideEnabled = enabled;
    if (enabled && d->m_passwordVisible)
        d->m_autoHideTimer.start(d->m_autoHideDuration);
    else
        d->m_autoHideTimer.stop();
}

int PasswordLineEdit::autoHideDuration() const {
    return d->m_autoHideDuration;
}

void PasswordLineEdit::setAutoHideDuration(int duration) {
    d->m_autoHideDuration = qMax(0, duration);
    if (d->m_autoHideEnabled && d->m_passwordVisible)
        d->m_autoHideTimer.start(d->m_autoHideDuration);
}

bool PasswordLineEdit::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    QPointer<PasswordLineEdit> selfGuard(this);
    const bool handled = IconLineEdit::event(event);
    if (!selfGuard)
        return handled;
    if (eventType == QEvent::FocusOut || eventType == QEvent::EnabledChange) {
        if (!isEnabled() || !hasFocus())
            setPasswordVisible(false);
    }
    return handled;
}

} // namespace animatedwidgets

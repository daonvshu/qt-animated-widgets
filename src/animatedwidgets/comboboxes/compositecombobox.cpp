#include "animatedwidgets/comboboxes/compositecombobox.h"

#include "animatedwidgets/comboboxes/combobox.h"

namespace animatedwidgets {

CompositeComboBox::CompositeComboBox(QWidget* parent)
    : CompositeInputBase(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    m_editor = new ComboBox(this);
    m_editor->setBorderVisible(false);
    m_editor->setBackgroundNormal(Qt::transparent);
    m_editor->setBackgroundHover(Qt::transparent);
    m_editor->setBackgroundFocus(Qt::transparent);
    m_editor->setBackgroundError(Qt::transparent);
    m_editor->setBackgroundDisabled(Qt::transparent);
    m_editor->setAnimationDuration(0);
    setEditorWidget(m_editor);
    setContentPadding(m_editor->contentPadding());

    connect(m_editor, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CompositeComboBox::currentIndexChanged);
    connect(m_editor, &QComboBox::currentTextChanged, this, &CompositeComboBox::currentTextChanged);
    connect(m_editor, &ComboBox::popupAboutToShow, this, &CompositeComboBox::popupAboutToShow);
    connect(m_editor, &ComboBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, m_editor, &ComboBox::setHasError);
}

ComboBox* CompositeComboBox::editor() const {
    return m_editor;
}

int CompositeComboBox::currentIndex() const {
    return m_editor->currentIndex();
}

void CompositeComboBox::setCurrentIndex(int index) {
    m_editor->setCurrentIndex(index);
}

QString CompositeComboBox::currentText() const {
    return m_editor->currentText();
}

void CompositeComboBox::setCurrentText(const QString& text) {
    m_editor->setCurrentText(text);
}

bool CompositeComboBox::isEditable() const {
    return m_editor->isEditable();
}

void CompositeComboBox::setEditable(bool editable) {
    m_editor->setEditable(editable);
}

bool CompositeComboBox::popupOnEdit() const {
    return m_editor->popupOnEdit();
}

void CompositeComboBox::setPopupOnEdit(bool enabled) {
    m_editor->setPopupOnEdit(enabled);
}

bool CompositeComboBox::arrowVisible() const {
    return m_editor->arrowVisible();
}

void CompositeComboBox::setArrowVisible(bool visible) {
    m_editor->setArrowVisible(visible);
}

bool CompositeComboBox::iconHint() const {
    return m_editor->iconHint();
}

void CompositeComboBox::setIconHint(bool enabled) {
    m_editor->setIconHint(enabled);
}

bool CompositeComboBox::itemIconHint() const {
    return m_editor->itemIconHint();
}

void CompositeComboBox::setItemIconHint(bool enabled) {
    m_editor->setItemIconHint(enabled);
}

bool CompositeComboBox::arrowIconHint() const {
    return m_editor->arrowIconHint();
}

void CompositeComboBox::setArrowIconHint(bool enabled) {
    m_editor->setArrowIconHint(enabled);
}

int CompositeComboBox::contentPadding() const {
    return m_editor->contentPadding();
}

void CompositeComboBox::setContentPadding(int padding) {
    m_editor->setContentPadding(padding);
    const int inset = m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

ScrollBarStyle CompositeComboBox::popupScrollBarStyle() const {
    return m_editor->popupScrollBarStyle();
}

void CompositeComboBox::setPopupScrollBarStyle(const ScrollBarStyle& style) {
    m_editor->setPopupScrollBarStyle(style);
}

QColor CompositeComboBox::popupScrollBarHandleNormal() const {
    return popupScrollBarStyle().handleNormal;
}

void CompositeComboBox::setPopupScrollBarHandleNormal(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleNormal = value;
    setPopupScrollBarStyle(style);
}

QColor CompositeComboBox::popupScrollBarHandleHover() const {
    return popupScrollBarStyle().handleHover;
}

void CompositeComboBox::setPopupScrollBarHandleHover(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleHover = value;
    setPopupScrollBarStyle(style);
}

QColor CompositeComboBox::popupScrollBarHandlePressed() const {
    return popupScrollBarStyle().handlePressed;
}

void CompositeComboBox::setPopupScrollBarHandlePressed(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handlePressed = value;
    setPopupScrollBarStyle(style);
}

QColor CompositeComboBox::popupScrollBarHandleDisabled() const {
    return popupScrollBarStyle().handleDisabled;
}

void CompositeComboBox::setPopupScrollBarHandleDisabled(const QColor& value) {
    auto style = popupScrollBarStyle();
    style.handleDisabled = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarExtent() const {
    return popupScrollBarStyle().extent;
}

void CompositeComboBox::setPopupScrollBarExtent(int value) {
    auto style = popupScrollBarStyle();
    style.extent = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarHandleThickness() const {
    return popupScrollBarStyle().handleThickness;
}

void CompositeComboBox::setPopupScrollBarHandleThickness(int value) {
    auto style = popupScrollBarStyle();
    style.handleThickness = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarMinimumHandleLength() const {
    return popupScrollBarStyle().minimumHandleLength;
}

void CompositeComboBox::setPopupScrollBarMinimumHandleLength(int value) {
    auto style = popupScrollBarStyle();
    style.minimumHandleLength = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarCornerRadius() const {
    return popupScrollBarStyle().cornerRadius;
}

void CompositeComboBox::setPopupScrollBarCornerRadius(int value) {
    auto style = popupScrollBarStyle();
    style.cornerRadius = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarEndInset() const {
    return popupScrollBarStyle().endInset;
}

void CompositeComboBox::setPopupScrollBarEndInset(int value) {
    auto style = popupScrollBarStyle();
    style.endInset = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarAnimationDuration() const {
    return popupScrollBarStyle().animationDuration;
}

void CompositeComboBox::setPopupScrollBarAnimationDuration(int value) {
    auto style = popupScrollBarStyle();
    style.animationDuration = qMax(0, value);
    setPopupScrollBarStyle(style);
}

bool CompositeComboBox::popupScrollBarAutoHideEnabled() const {
    return popupScrollBarStyle().autoHideEnabled;
}

void CompositeComboBox::setPopupScrollBarAutoHideEnabled(bool value) {
    auto style = popupScrollBarStyle();
    style.autoHideEnabled = value;
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarAutoHideDelay() const {
    return popupScrollBarStyle().autoHideDelay;
}

void CompositeComboBox::setPopupScrollBarAutoHideDelay(int value) {
    auto style = popupScrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setPopupScrollBarStyle(style);
}

int CompositeComboBox::popupScrollBarAutoHideAnimationDuration() const {
    return popupScrollBarStyle().autoHideAnimationDuration;
}

void CompositeComboBox::setPopupScrollBarAutoHideAnimationDuration(int value) {
    auto style = popupScrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setPopupScrollBarStyle(style);
}

double CompositeComboBox::popupScrollBarIdleOpacity() const {
    return popupScrollBarStyle().idleOpacity;
}

void CompositeComboBox::setPopupScrollBarIdleOpacity(double value) {
    auto style = popupScrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setPopupScrollBarStyle(style);
}

QString CompositeComboBox::popupScrollBarStyleSheet() const {
    return m_editor->popupScrollBarStyleSheet();
}

void CompositeComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    m_editor->setPopupScrollBarStyleSheet(styleSheet);
}

QSize CompositeComboBox::sizeHint() const {
    QSize hint = CompositeInputBase::sizeHint();
    hint.setHeight(qMax(36, hint.height()));
    return hint;
}

} // namespace animatedwidgets

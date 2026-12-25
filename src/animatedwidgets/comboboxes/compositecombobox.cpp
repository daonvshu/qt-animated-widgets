#include "animatedwidgets/comboboxes/compositecombobox.h"

#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/effects/surfaceeffects.h"

#include <QPointer>

namespace animatedwidgets {

struct CompositeComboBox::Private {
    ComboBox* m_editor = nullptr;
    QPointer<PopupMenu> m_activePopup;
};

CompositeComboBox::CompositeComboBox(QWidget* parent)
    : CompositeInputBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setHorizontalFrameInset(1);

    d->m_editor = new ComboBox(this);
    d->m_editor->setBorderVisible(false);
    d->m_editor->setBackgroundNormal(Qt::transparent);
    d->m_editor->setBackgroundHover(Qt::transparent);
    d->m_editor->setBackgroundFocus(Qt::transparent);
    d->m_editor->setBackgroundError(Qt::transparent);
    d->m_editor->setBackgroundDisabled(Qt::transparent);
    d->m_editor->setAnimationDuration(0);
    setEditorWidget(d->m_editor);
    setContentPadding(d->m_editor->contentPadding());

    connect(d->m_editor, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CompositeComboBox::currentIndexChanged);
    connect(d->m_editor, &QComboBox::currentTextChanged, this, &CompositeComboBox::currentTextChanged);
    connect(d->m_editor, &ComboBox::popupAboutToShow, this, [this](PopupMenu* popup) {
        d->m_activePopup = popup;
        if (popup) {
            popup->effects()->setGlassBackdropOwner(this);
            if (effects()->isGlassEnabled())
                popup->setInheritedGlassBase(effects()->glassStyle());
        }
        emit popupAboutToShow(popup);
    });
    connect(d->m_editor, &ComboBox::hasErrorChanged, this, &CompositeInputBase::setHasError);
    connect(this, &CompositeInputBase::hasErrorChanged, d->m_editor, &ComboBox::setHasError);
}

CompositeComboBox::~CompositeComboBox() = default;

ComboBox* CompositeComboBox::editor() const {
    return d->m_editor;
}

int CompositeComboBox::currentIndex() const {
    return d->m_editor->currentIndex();
}

void CompositeComboBox::setCurrentIndex(int index) {
    d->m_editor->setCurrentIndex(index);
}

QString CompositeComboBox::currentText() const {
    return d->m_editor->currentText();
}

void CompositeComboBox::setCurrentText(const QString& text) {
    d->m_editor->setCurrentText(text);
}

bool CompositeComboBox::isEditable() const {
    return d->m_editor->isEditable();
}

void CompositeComboBox::setEditable(bool editable) {
    d->m_editor->setEditable(editable);
}

bool CompositeComboBox::popupOnEdit() const {
    return d->m_editor->popupOnEdit();
}

void CompositeComboBox::setPopupOnEdit(bool enabled) {
    d->m_editor->setPopupOnEdit(enabled);
}

bool CompositeComboBox::fitPopupItems() const {
    return d->m_editor->fitPopupItems();
}

void CompositeComboBox::setFitPopupItems(bool enabled) {
    d->m_editor->setFitPopupItems(enabled);
}

bool CompositeComboBox::arrowVisible() const {
    return d->m_editor->arrowVisible();
}

void CompositeComboBox::setArrowVisible(bool visible) {
    d->m_editor->setArrowVisible(visible);
}

bool CompositeComboBox::iconHint() const {
    return d->m_editor->iconHint();
}

void CompositeComboBox::setIconHint(bool enabled) {
    d->m_editor->setIconHint(enabled);
}

bool CompositeComboBox::itemIconHint() const {
    return d->m_editor->itemIconHint();
}

void CompositeComboBox::setItemIconHint(bool enabled) {
    d->m_editor->setItemIconHint(enabled);
}

bool CompositeComboBox::arrowIconHint() const {
    return d->m_editor->arrowIconHint();
}

void CompositeComboBox::setArrowIconHint(bool enabled) {
    d->m_editor->setArrowIconHint(enabled);
}

int CompositeComboBox::contentPadding() const {
    return d->m_editor->contentPadding();
}

void CompositeComboBox::setContentPadding(int padding) {
    d->m_editor->setContentPadding(padding);
    const int inset = d->m_editor->contentPadding();
    setSlotMargins(QMargins(inset, 0, inset, 0), QMargins(inset, 0, inset, 0));
    updateGeometry();
}

DefaultPopupMenuStyle CompositeComboBox::popupStyle() const {
    return d->m_editor->popupStyle();
}

void CompositeComboBox::setPopupStyle(const DefaultPopupMenuStyle& style) {
    d->m_editor->setPopupStyle(style);
}

DefaultPopupMenuListStyle CompositeComboBox::popupListStyle() const {
    return d->m_editor->popupListStyle();
}

void CompositeComboBox::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    d->m_editor->setPopupListStyle(style);
}

ScrollBarStyle CompositeComboBox::popupScrollBarStyle() const {
    return d->m_editor->popupScrollBarStyle();
}

void CompositeComboBox::setPopupScrollBarStyle(const ScrollBarStyle& style) {
    d->m_editor->setPopupScrollBarStyle(style);
}

QString CompositeComboBox::popupScrollBarStyleSheet() const {
    return d->m_editor->popupScrollBarStyleSheet();
}

void CompositeComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    d->m_editor->setPopupScrollBarStyleSheet(styleSheet);
}

void CompositeComboBox::onGlassChanged() {
    if (d->m_activePopup)
        d->m_activePopup->setInheritedGlassBase(effects()->glassStyle());
}

} // namespace animatedwidgets

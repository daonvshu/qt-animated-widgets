#pragma once

#include "animatedwidgets/style/inputstyles.h"

namespace animatedwidgets {

template <typename Derived>
class ComboBoxStyleBase : public InputStyleBase<Derived> {
public:
    Derived& setIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::iconHint(), enabled);
        return this->self();
    }

    Derived&& setIconHint(bool enabled) && {
        setIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::iconHint());
        return this->self();
    }

    Derived&& setIconHint(InheritTag) && {
        setIconHint(Inherit);
        return std::move(this->self());
    }

    Derived& setItemIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::itemIconHint(), enabled);
        return this->self();
    }

    Derived&& setItemIconHint(bool enabled) && {
        setItemIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setItemIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::itemIconHint());
        return this->self();
    }

    Derived&& setItemIconHint(InheritTag) && {
        setItemIconHint(Inherit);
        return std::move(this->self());
    }

    Derived& setArrowIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::arrowIconHint(), enabled);
        return this->self();
    }

    Derived&& setArrowIconHint(bool enabled) && {
        setArrowIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setArrowIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::arrowIconHint());
        return this->self();
    }

    Derived&& setArrowIconHint(InheritTag) && {
        setArrowIconHint(Inherit);
        return std::move(this->self());
    }

protected:
    ComboBoxStyleBase(const QString& widgetType, const QString& role = {})
        : InputStyleBase<Derived>(widgetType, role)
    {
    }
};

template <typename Derived>
class SearchableComboBoxStyleBase : public ComboBoxStyleBase<Derived> {
public:
    Derived& setHighlightEnabled(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::highlightEnabled(), enabled);
        return this->self();
    }

    Derived&& setHighlightEnabled(bool enabled) && {
        setHighlightEnabled(enabled);
        return std::move(this->self());
    }

    Derived& setHighlightEnabled(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::highlightEnabled());
        return this->self();
    }

    Derived&& setHighlightEnabled(InheritTag) && {
        setHighlightEnabled(Inherit);
        return std::move(this->self());
    }

    Derived& setHighlightColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::highlightColor(), color);
        return this->self();
    }

    Derived&& setHighlightColor(const QColor& color) && {
        setHighlightColor(color);
        return std::move(this->self());
    }

    Derived& setHighlightColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::highlightColor());
        return this->self();
    }

    Derived&& setHighlightColor(InheritTag) && {
        setHighlightColor(Inherit);
        return std::move(this->self());
    }

    Derived& setHighlightBold(bool bold) & {
        this->storage().setProperty(StylePropertyNames::highlightBold(), bold);
        return this->self();
    }

    Derived&& setHighlightBold(bool bold) && {
        setHighlightBold(bold);
        return std::move(this->self());
    }

    Derived& setHighlightBold(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::highlightBold());
        return this->self();
    }

    Derived&& setHighlightBold(InheritTag) && {
        setHighlightBold(Inherit);
        return std::move(this->self());
    }

protected:
    SearchableComboBoxStyleBase(const QString& widgetType, const QString& role = {})
        : ComboBoxStyleBase<Derived>(widgetType, role)
    {
    }
};

class ComboBoxStyle : public ComboBoxStyleBase<ComboBoxStyle> {
public:
    explicit ComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class SearchComboBoxStyle : public SearchableComboBoxStyleBase<SearchComboBoxStyle> {
public:
    explicit SearchComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CreatableComboBoxStyle : public SearchableComboBoxStyleBase<CreatableComboBoxStyle> {
public:
    explicit CreatableComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();

    CreatableComboBoxStyle& setCreateButtonContentColor(const QColor& color) &;
    CreatableComboBoxStyle&& setCreateButtonContentColor(const QColor& color) &&;
    CreatableComboBoxStyle& setCreateButtonContentColor(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonContentColor(InheritTag) &&;

    CreatableComboBoxStyle& setCreateButtonHoverContentColor(const QColor& color) &;
    CreatableComboBoxStyle&& setCreateButtonHoverContentColor(const QColor& color) &&;
    CreatableComboBoxStyle& setCreateButtonHoverContentColor(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonHoverContentColor(InheritTag) &&;

    CreatableComboBoxStyle& setCreateButtonPressedContentColor(const QColor& color) &;
    CreatableComboBoxStyle&& setCreateButtonPressedContentColor(const QColor& color) &&;
    CreatableComboBoxStyle& setCreateButtonPressedContentColor(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonPressedContentColor(InheritTag) &&;

    CreatableComboBoxStyle& setCreateButtonHoverBackground(const QColor& color) &;
    CreatableComboBoxStyle&& setCreateButtonHoverBackground(const QColor& color) &&;
    CreatableComboBoxStyle& setCreateButtonHoverBackground(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonHoverBackground(InheritTag) &&;

    CreatableComboBoxStyle& setCreateButtonPressedBackground(const QColor& color) &;
    CreatableComboBoxStyle&& setCreateButtonPressedBackground(const QColor& color) &&;
    CreatableComboBoxStyle& setCreateButtonPressedBackground(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonPressedBackground(InheritTag) &&;

    CreatableComboBoxStyle& setCreateButtonCornerRadius(int radius) &;
    CreatableComboBoxStyle&& setCreateButtonCornerRadius(int radius) &&;
    CreatableComboBoxStyle& setCreateButtonCornerRadius(InheritTag) &;
    CreatableComboBoxStyle&& setCreateButtonCornerRadius(InheritTag) &&;
};

class TreeComboBoxStyle : public SearchableComboBoxStyleBase<TreeComboBoxStyle> {
public:
    explicit TreeComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CascaderComboBoxStyle : public ComboBoxStyleBase<CascaderComboBoxStyle> {
public:
    explicit CascaderComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class MultiSelectComboBoxStyle : public CompositeInputStyleBase<MultiSelectComboBoxStyle> {
public:
    explicit MultiSelectComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();

    MultiSelectComboBoxStyle& setTagBackgroundColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setTagBackgroundColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setTagBackgroundColor(const SurfaceFill& fill) &;
    MultiSelectComboBoxStyle&& setTagBackgroundColor(const SurfaceFill& fill) &&;
    MultiSelectComboBoxStyle& setTagBackgroundColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagBackgroundColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setTagBorderColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setTagBorderColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setTagBorderColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagBorderColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setTagTextColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setTagTextColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setTagTextColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagTextColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setTagCornerRadius(int radius) &;
    MultiSelectComboBoxStyle&& setTagCornerRadius(int radius) &&;
    MultiSelectComboBoxStyle& setTagCornerRadius(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagCornerRadius(InheritTag) &&;

    MultiSelectComboBoxStyle& setTagBorderWidth(int width) &;
    MultiSelectComboBoxStyle&& setTagBorderWidth(int width) &&;
    MultiSelectComboBoxStyle& setTagBorderWidth(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagBorderWidth(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearButtonColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setClearButtonColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setClearButtonColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearButtonColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearButtonHoverColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setClearButtonHoverColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setClearButtonHoverColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearButtonHoverColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearButtonPressedColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setClearButtonPressedColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setClearButtonPressedColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearButtonPressedColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearButtonHoverBackground(const QColor& color) &;
    MultiSelectComboBoxStyle&& setClearButtonHoverBackground(const QColor& color) &&;
    MultiSelectComboBoxStyle& setClearButtonHoverBackground(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearButtonHoverBackground(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearButtonPressedBackground(const QColor& color) &;
    MultiSelectComboBoxStyle&& setClearButtonPressedBackground(const QColor& color) &&;
    MultiSelectComboBoxStyle& setClearButtonPressedBackground(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearButtonPressedBackground(InheritTag) &&;

    MultiSelectComboBoxStyle& setArrowColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setArrowColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setArrowColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setArrowColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setArrowHoverColor(const QColor& color) &;
    MultiSelectComboBoxStyle&& setArrowHoverColor(const QColor& color) &&;
    MultiSelectComboBoxStyle& setArrowHoverColor(InheritTag) &;
    MultiSelectComboBoxStyle&& setArrowHoverColor(InheritTag) &&;

    MultiSelectComboBoxStyle& setArrowHoverBackground(const QColor& color) &;
    MultiSelectComboBoxStyle&& setArrowHoverBackground(const QColor& color) &&;
    MultiSelectComboBoxStyle& setArrowHoverBackground(InheritTag) &;
    MultiSelectComboBoxStyle&& setArrowHoverBackground(InheritTag) &&;

    MultiSelectComboBoxStyle& setIconHint(bool enabled) &;
    MultiSelectComboBoxStyle&& setIconHint(bool enabled) &&;
    MultiSelectComboBoxStyle& setIconHint(InheritTag) &;
    MultiSelectComboBoxStyle&& setIconHint(InheritTag) &&;

    MultiSelectComboBoxStyle& setTagIconHint(bool enabled) &;
    MultiSelectComboBoxStyle&& setTagIconHint(bool enabled) &&;
    MultiSelectComboBoxStyle& setTagIconHint(InheritTag) &;
    MultiSelectComboBoxStyle&& setTagIconHint(InheritTag) &&;

    MultiSelectComboBoxStyle& setClearIconHint(bool enabled) &;
    MultiSelectComboBoxStyle&& setClearIconHint(bool enabled) &&;
    MultiSelectComboBoxStyle& setClearIconHint(InheritTag) &;
    MultiSelectComboBoxStyle&& setClearIconHint(InheritTag) &&;

    MultiSelectComboBoxStyle& setArrowIconHint(bool enabled) &;
    MultiSelectComboBoxStyle&& setArrowIconHint(bool enabled) &&;
    MultiSelectComboBoxStyle& setArrowIconHint(InheritTag) &;
    MultiSelectComboBoxStyle&& setArrowIconHint(InheritTag) &&;

    MultiSelectComboBoxStyle& setPopupIconHint(bool enabled) &;
    MultiSelectComboBoxStyle&& setPopupIconHint(bool enabled) &&;
    MultiSelectComboBoxStyle& setPopupIconHint(InheritTag) &;
    MultiSelectComboBoxStyle&& setPopupIconHint(InheritTag) &&;
};

class CompositeComboBoxStyle : public CompositeInputStyleBase<CompositeComboBoxStyle> {
public:
    explicit CompositeComboBoxStyle(const QString& role = {});
    static QString staticWidgetType();

    CompositeComboBoxStyle& setIconHint(bool enabled) &;
    CompositeComboBoxStyle&& setIconHint(bool enabled) &&;
    CompositeComboBoxStyle& setIconHint(InheritTag) &;
    CompositeComboBoxStyle&& setIconHint(InheritTag) &&;

    CompositeComboBoxStyle& setItemIconHint(bool enabled) &;
    CompositeComboBoxStyle&& setItemIconHint(bool enabled) &&;
    CompositeComboBoxStyle& setItemIconHint(InheritTag) &;
    CompositeComboBoxStyle&& setItemIconHint(InheritTag) &&;

    CompositeComboBoxStyle& setArrowIconHint(bool enabled) &;
    CompositeComboBoxStyle&& setArrowIconHint(bool enabled) &&;
    CompositeComboBoxStyle& setArrowIconHint(InheritTag) &;
    CompositeComboBoxStyle&& setArrowIconHint(InheritTag) &&;
};

} // namespace animatedwidgets

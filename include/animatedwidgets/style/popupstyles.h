#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

class PopupStateProxy : public StateStyleProxy<PopupStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<PopupStateProxy, WidgetStyleData>;

    PopupStateProxy(WidgetStyleData& storage, StateSet states);

    PopupStateProxy(const PopupStateProxy&) = delete;
    PopupStateProxy(PopupStateProxy&&) = delete;
    PopupStateProxy& operator=(const PopupStateProxy&) = delete;
    PopupStateProxy& operator=(PopupStateProxy&&) = delete;

    PopupStateProxy hover() const;
    PopupStateProxy selected() const;
    PopupStateProxy disabled() const;

    PopupStateProxy& setBackgroundColor(const QColor& color) &;
    PopupStateProxy setBackgroundColor(const QColor& color) &&;
    PopupStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    PopupStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    PopupStateProxy& setBackgroundColor(InheritTag) &;
    PopupStateProxy setBackgroundColor(InheritTag) &&;

    PopupStateProxy& setBorderColor(const QColor& color) &;
    PopupStateProxy setBorderColor(const QColor& color) &&;
    PopupStateProxy& setBorderColor(InheritTag) &;
    PopupStateProxy setBorderColor(InheritTag) &&;

    PopupStateProxy& setBorderWidth(qreal width) &;
    PopupStateProxy setBorderWidth(qreal width) &&;
    PopupStateProxy& setBorderWidth(InheritTag) &;
    PopupStateProxy setBorderWidth(InheritTag) &&;

    PopupStateProxy& setTextColor(const QColor& color) &;
    PopupStateProxy setTextColor(const QColor& color) &&;
    PopupStateProxy& setTextColor(InheritTag) &;
    PopupStateProxy setTextColor(InheritTag) &&;
};

template <typename Derived>
class PopupStyleBase : public SurfaceWidgetStyleBase<Derived> {
public:
    PopupStateProxy hover() & {
        return PopupStateProxy(this->storage(), StateSet(StyleState::Hover));
    }

    PopupStateProxy hover() && = delete;

    PopupStateProxy selected() & {
        return PopupStateProxy(this->storage(), StateSet(StyleState::Selected));
    }

    PopupStateProxy selected() && = delete;

    PopupStateProxy disabled() & {
        return PopupStateProxy(this->storage(), StateSet(StyleState::Disabled));
    }

    PopupStateProxy disabled() && = delete;

    Derived& setBackgroundColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
        return this->self();
    }

    Derived&& setBackgroundColor(const QColor& color) && {
        setBackgroundColor(color);
        return std::move(this->self());
    }

    Derived& setBackgroundColor(const SurfaceFill& fill) & {
        this->storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        return this->self();
    }

    Derived&& setBackgroundColor(const SurfaceFill& fill) && {
        setBackgroundColor(fill);
        return std::move(this->self());
    }

    Derived& setBackgroundColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::backgroundColor());
        return this->self();
    }

    Derived&& setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return std::move(this->self());
    }

    Derived& setBorderColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::borderColor(), color);
        return this->self();
    }

    Derived&& setBorderColor(const QColor& color) && {
        setBorderColor(color);
        return std::move(this->self());
    }

    Derived& setBorderColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::borderColor());
        return this->self();
    }

    Derived&& setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return std::move(this->self());
    }

    Derived& setBorderWidth(qreal width) & {
        this->storage().setProperty(StylePropertyNames::borderWidth(), width);
        return this->self();
    }

    Derived&& setBorderWidth(qreal width) && {
        setBorderWidth(width);
        return std::move(this->self());
    }

    Derived& setBorderWidth(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::borderWidth());
        return this->self();
    }

    Derived&& setBorderWidth(InheritTag) && {
        setBorderWidth(Inherit);
        return std::move(this->self());
    }

    Derived& setCornerRadius(int radius) & {
        this->storage().setProperty(StylePropertyNames::cornerRadius(), radius);
        return this->self();
    }

    Derived&& setCornerRadius(int radius) && {
        setCornerRadius(radius);
        return std::move(this->self());
    }

    Derived& setCornerRadius(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::cornerRadius());
        return this->self();
    }

    Derived&& setCornerRadius(InheritTag) && {
        setCornerRadius(Inherit);
        return std::move(this->self());
    }

protected:
    PopupStyleBase(const QString& widgetType, const QString& role = {})
        : SurfaceWidgetStyleBase<Derived>(widgetType, role)
    {
    }
};

template <typename Derived>
class PopupMenuStyleBase : public PopupStyleBase<Derived> {
public:
    Derived& setTextColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::textColor(), color);
        return this->self();
    }

    Derived&& setTextColor(const QColor& color) && {
        setTextColor(color);
        return std::move(this->self());
    }

    Derived& setTextColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::textColor());
        return this->self();
    }

    Derived&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(this->self());
    }

    Derived& setListBackgroundColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::listBackgroundColor(), color);
        return this->self();
    }

    Derived&& setListBackgroundColor(const QColor& color) && {
        setListBackgroundColor(color);
        return std::move(this->self());
    }

    Derived& setListBackgroundColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::listBackgroundColor());
        return this->self();
    }

    Derived&& setListBackgroundColor(InheritTag) && {
        setListBackgroundColor(Inherit);
        return std::move(this->self());
    }

    Derived& setItemBackgroundColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::itemBackgroundColor(), color);
        return this->self();
    }

    Derived&& setItemBackgroundColor(const QColor& color) && {
        setItemBackgroundColor(color);
        return std::move(this->self());
    }

    Derived& setItemBackgroundColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::itemBackgroundColor());
        return this->self();
    }

    Derived&& setItemBackgroundColor(InheritTag) && {
        setItemBackgroundColor(Inherit);
        return std::move(this->self());
    }

    Derived& setItemSelectedBold(bool bold) & {
        this->storage().setProperty(StylePropertyNames::itemSelectedBold(), bold);
        return this->self();
    }

    Derived&& setItemSelectedBold(bool bold) && {
        setItemSelectedBold(bold);
        return std::move(this->self());
    }

    Derived& setItemSelectedBold(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::itemSelectedBold());
        return this->self();
    }

    Derived&& setItemSelectedBold(InheritTag) && {
        setItemSelectedBold(Inherit);
        return std::move(this->self());
    }

    Derived& setSeparatorColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::separatorColor(), color);
        return this->self();
    }

    Derived&& setSeparatorColor(const QColor& color) && {
        setSeparatorColor(color);
        return std::move(this->self());
    }

    Derived& setSeparatorColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::separatorColor());
        return this->self();
    }

    Derived&& setSeparatorColor(InheritTag) && {
        setSeparatorColor(Inherit);
        return std::move(this->self());
    }

    Derived& setGroupTitleColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::groupTitleColor(), color);
        return this->self();
    }

    Derived&& setGroupTitleColor(const QColor& color) && {
        setGroupTitleColor(color);
        return std::move(this->self());
    }

    Derived& setGroupTitleColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::groupTitleColor());
        return this->self();
    }

    Derived&& setGroupTitleColor(InheritTag) && {
        setGroupTitleColor(Inherit);
        return std::move(this->self());
    }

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

protected:
    PopupMenuStyleBase(const QString& widgetType, const QString& role = {})
        : PopupStyleBase<Derived>(widgetType, role)
    {
    }
};

template <typename Derived>
class SearchablePopupMenuStyleBase : public PopupMenuStyleBase<Derived> {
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
    SearchablePopupMenuStyleBase(const QString& widgetType, const QString& role = {})
        : PopupMenuStyleBase<Derived>(widgetType, role)
    {
    }
};

class PopupStyle : public PopupStyleBase<PopupStyle> {
public:
    explicit PopupStyle(const QString& role = {});
    static QString staticWidgetType();
};

class PopupMenuStyle : public PopupMenuStyleBase<PopupMenuStyle> {
public:
    explicit PopupMenuStyle(const QString& role = {});
    static QString staticWidgetType();
};

class SearchPopupMenuStyle : public SearchablePopupMenuStyleBase<SearchPopupMenuStyle> {
public:
    explicit SearchPopupMenuStyle(const QString& role = {});
    static QString staticWidgetType();
};

class TreePopupMenuStyle : public SearchablePopupMenuStyleBase<TreePopupMenuStyle> {
public:
    explicit TreePopupMenuStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CascaderPopupMenuStyle : public PopupMenuStyleBase<CascaderPopupMenuStyle> {
public:
    explicit CascaderPopupMenuStyle(const QString& role = {});
    static QString staticWidgetType();
};

} // namespace animatedwidgets

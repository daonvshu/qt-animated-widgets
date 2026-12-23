#pragma once

#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/style/effectspec.h"
#include "animatedwidgets/style/patchvalue.h"

#include <QColor>
#include <QPointF>
#include <QString>

namespace animatedwidgets {

// Strongly-typed Widgets-side builders that normalize effect enums/flags into pure-data EffectSpec.
class SheenSpecBuilder {
public:
    SheenSpecBuilder()
        : m_spec(EffectSpec::patch(SheenEffect::staticEffectId()))
    {
    }

    SheenSpecBuilder& enabled(bool value) {
        m_spec.setEnabled(value);
        return *this;
    }

    SheenSpecBuilder& zOrder(int order) {
        m_spec.setZOrder(order);
        return *this;
    }

    SheenSpecBuilder& trigger(SheenEffect::Trigger value) {
        m_spec.setProperty(QStringLiteral("trigger"), triggerName(value));
        return *this;
    }

    SheenSpecBuilder& color(const QColor& value) {
        m_spec.setProperty(QStringLiteral("color"), value);
        return *this;
    }

    SheenSpecBuilder& color(TokenId token) {
        m_spec.setTokenProperty(QStringLiteral("color"), TokenRef::of(token));
        return *this;
    }

    SheenSpecBuilder& color(const TokenRef& token) {
        m_spec.setTokenProperty(QStringLiteral("color"), token);
        return *this;
    }

    SheenSpecBuilder& angle(qreal degrees) {
        m_spec.setProperty(QStringLiteral("angle"), degrees);
        return *this;
    }

    SheenSpecBuilder& width(qreal normalizedWidth) {
        m_spec.setProperty(QStringLiteral("width"), normalizedWidth);
        return *this;
    }

    SheenSpecBuilder& duration(int milliseconds) {
        m_spec.setProperty(QStringLiteral("duration"), milliseconds);
        return *this;
    }

    SheenSpecBuilder& interval(int milliseconds) {
        m_spec.setProperty(QStringLiteral("interval"), milliseconds);
        return *this;
    }

    EffectSpec build() const {
        EffectSpec spec = m_spec;
        spec.operation = EffectOperation::Add;
        if (!spec.enabled.has_value())
            spec.enabled = true;
        return spec;
    }

    EffectSpec buildPatch() const {
        EffectSpec patched = m_spec;
        patched.operation = EffectOperation::Patch;
        return patched;
    }

private:
    static QString triggerName(SheenEffect::Trigger value) {
        switch (value) {
            case SheenEffect::Trigger::Manual:
                return QStringLiteral("Manual");
            case SheenEffect::Trigger::Loop:
                return QStringLiteral("Loop");
            case SheenEffect::Trigger::OnHover:
                break;
        }
        return QStringLiteral("OnHover");
    }

    EffectSpec m_spec;
};

class SpotlightSpecBuilder {
public:
    SpotlightSpecBuilder()
        : m_spec(EffectSpec::patch(SpotlightEffect::staticEffectId()))
    {
    }

    SpotlightSpecBuilder& enabled(bool value) {
        m_spec.setEnabled(value);
        return *this;
    }

    SpotlightSpecBuilder& zOrder(int order) {
        m_spec.setZOrder(order);
        return *this;
    }

    SpotlightSpecBuilder& color(const QColor& value) {
        m_spec.setProperty(QStringLiteral("color"), value);
        return *this;
    }

    SpotlightSpecBuilder& color(TokenId token) {
        m_spec.setTokenProperty(QStringLiteral("color"), TokenRef::of(token));
        return *this;
    }

    SpotlightSpecBuilder& color(const TokenRef& token) {
        m_spec.setTokenProperty(QStringLiteral("color"), token);
        return *this;
    }

    SpotlightSpecBuilder& radius(qreal value) {
        m_spec.setProperty(QStringLiteral("radius"), value);
        return *this;
    }

    SpotlightSpecBuilder& borderHighlight(bool enabled) {
        m_spec.setProperty(QStringLiteral("borderHighlight"), enabled);
        return *this;
    }

    SpotlightSpecBuilder& borderColor(const QColor& value) {
        m_spec.setProperty(QStringLiteral("borderColor"), value);
        return *this;
    }

    SpotlightSpecBuilder& borderColor(TokenId token) {
        m_spec.setTokenProperty(QStringLiteral("borderColor"), TokenRef::of(token));
        return *this;
    }

    SpotlightSpecBuilder& borderColor(const TokenRef& token) {
        m_spec.setTokenProperty(QStringLiteral("borderColor"), token);
        return *this;
    }

    SpotlightSpecBuilder& fadeDuration(int milliseconds) {
        m_spec.setProperty(QStringLiteral("fadeDuration"), milliseconds);
        return *this;
    }

    EffectSpec build() const {
        EffectSpec spec = m_spec;
        spec.operation = EffectOperation::Add;
        if (!spec.enabled.has_value())
            spec.enabled = true;
        return spec;
    }

    EffectSpec buildPatch() const {
        EffectSpec patched = m_spec;
        patched.operation = EffectOperation::Patch;
        return patched;
    }

private:
    EffectSpec m_spec;
};

class DropShadowSpecBuilder {
public:
    DropShadowSpecBuilder()
        : m_spec(EffectSpec::patch(DropShadowEffect::staticEffectId()))
    {
    }

    DropShadowSpecBuilder& enabled(bool value) {
        m_spec.setEnabled(value);
        return *this;
    }

    DropShadowSpecBuilder& zOrder(int order) {
        m_spec.setZOrder(order);
        return *this;
    }

    DropShadowSpecBuilder& color(const QColor& value) {
        m_spec.setProperty(QStringLiteral("color"), value);
        return *this;
    }

    DropShadowSpecBuilder& color(TokenId token) {
        m_spec.setTokenProperty(QStringLiteral("color"), TokenRef::of(token));
        return *this;
    }

    DropShadowSpecBuilder& color(const TokenRef& token) {
        m_spec.setTokenProperty(QStringLiteral("color"), token);
        return *this;
    }

    DropShadowSpecBuilder& blurRadius(qreal value) {
        m_spec.setProperty(QStringLiteral("blurRadius"), value);
        return *this;
    }

    DropShadowSpecBuilder& offset(const QPointF& value) {
        m_spec.setProperty(QStringLiteral("offset"), value);
        return *this;
    }

    DropShadowSpecBuilder& edges(Qt::Edges value) {
        m_spec.setProperty(QStringLiteral("edges"), int(value));
        return *this;
    }

    EffectSpec build() const {
        EffectSpec spec = m_spec;
        spec.operation = EffectOperation::Add;
        if (!spec.enabled.has_value())
            spec.enabled = true;
        return spec;
    }

    EffectSpec buildPatch() const {
        EffectSpec patched = m_spec;
        patched.operation = EffectOperation::Patch;
        return patched;
    }

private:
    EffectSpec m_spec;
};

} // namespace animatedwidgets

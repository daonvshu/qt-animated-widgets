#include "animatedwidgets/style/themepatch.h"

namespace animatedwidgets {

StyleRulePatch& ThemePatch::rule(const StyleSelector& selector) {
    if (!selector.isValid()) {
        const QString key = selector.toString();
        for (auto& entry : m_invalidRules) {
            if (entry.first == key)
                return entry.second;
        }
        m_invalidRules.append({key, StyleRulePatch{}});
        return m_invalidRules.last().second;
    }

    return m_rules[selector];
}

StyleRulePatch& ThemePatch::rule(const QString& selectorText) {
    bool ok = false;
    const StyleSelector selector = StyleSelector::parse(selectorText, &ok);
    if (!ok) {
        for (auto& entry : m_invalidRules) {
            if (entry.first == selectorText)
                return entry.second;
        }
        m_invalidRules.append({selectorText, StyleRulePatch{}});
        return m_invalidRules.last().second;
    }

    return m_rules[selector];
}

const StyleRulePatch* ThemePatch::findRule(const StyleSelector& selector) const {
    const auto it = m_rules.constFind(selector);
    return it == m_rules.cend() ? nullptr : &it.value();
}

const StyleRulePatch* ThemePatch::findRule(const QString& selectorText) const {
    bool ok = false;
    const StyleSelector selector = StyleSelector::parse(selectorText, &ok);
    return ok ? findRule(selector) : nullptr;
}

bool ThemePatch::contains(const StyleSelector& selector) const {
    return m_rules.contains(selector);
}

const QMap<StyleSelector, StyleRulePatch>& ThemePatch::rules() const {
    return m_rules;
}

QVector<QString> ThemePatch::invalidSelectors() const {
    QVector<QString> result;
    result.reserve(m_invalidRules.size());
    for (const auto& entry : m_invalidRules)
        result.append(entry.first);
    return result;
}

bool ThemePatch::hasInvalidSelectors() const {
    return !m_invalidRules.isEmpty();
}

bool ThemePatch::isEmpty() const {
    return m_rules.isEmpty() && m_invalidRules.isEmpty();
}

void ThemePatch::clear() {
    m_rules.clear();
    m_invalidRules.clear();
}

void ThemePatch::mergeFrom(const ThemePatch& other) {
    if (this == &other)
        return;

    for (auto it = other.m_rules.cbegin(); it != other.m_rules.cend(); ++it)
        m_rules[it.key()].mergeFrom(it.value());

    for (const auto& entry : other.m_invalidRules) {
        bool merged = false;
        for (auto& existing : m_invalidRules) {
            if (existing.first == entry.first) {
                existing.second.mergeFrom(entry.second);
                merged = true;
                break;
            }
        }
        if (!merged)
            m_invalidRules.append(entry);
    }
}

ThemePatch ThemePatch::detachedCopy() const {
    ThemePatch copy;
    for (auto it = m_rules.cbegin(); it != m_rules.cend(); ++it)
        copy.m_rules.insert(it.key(), it.value().detachedCopy());

    copy.m_invalidRules.reserve(m_invalidRules.size());
    for (const auto& entry : m_invalidRules)
        copy.m_invalidRules.append({entry.first, entry.second.detachedCopy()});

    return copy;
}

bool ThemePatch::operator==(const ThemePatch& other) const {
    return m_rules == other.m_rules && m_invalidRules == other.m_invalidRules;
}

bool ThemePatch::operator!=(const ThemePatch& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets

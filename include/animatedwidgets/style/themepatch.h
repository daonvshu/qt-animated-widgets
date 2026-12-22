#pragma once

#include "animatedwidgets/style/stylerule.h"

#include <QMap>
#include <QPair>
#include <QString>
#include <QVector>

namespace animatedwidgets {

// Collection of selector-keyed StyleRulePatch entries used by Themes and Scopes.
class ThemePatch {
public:
    StyleRulePatch& rule(const StyleSelector& selector);
    StyleRulePatch& rule(const QString& selectorText);

    const StyleRulePatch* findRule(const StyleSelector& selector) const;
    const StyleRulePatch* findRule(const QString& selectorText) const;
    bool contains(const StyleSelector& selector) const;

    const QMap<StyleSelector, StyleRulePatch>& rules() const;
    QVector<QString> invalidSelectors() const;
    bool hasInvalidSelectors() const;

    bool isEmpty() const;
    void clear();
    void mergeFrom(const ThemePatch& other);
    ThemePatch detachedCopy() const;

    bool operator==(const ThemePatch& other) const;
    bool operator!=(const ThemePatch& other) const;

private:
    QMap<StyleSelector, StyleRulePatch> m_rules;
    QVector<QPair<QString, StyleRulePatch>> m_invalidRules;
};

} // namespace animatedwidgets

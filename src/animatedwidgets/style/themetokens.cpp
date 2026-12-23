#include "animatedwidgets/style/themetokens.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/resolvedstyle.h"

#include <QtGlobal>

namespace animatedwidgets {

namespace {

class ThemeTokensDetail {
public:
    static bool fuzzyEqual(qreal a, qreal b) {
        return qFuzzyCompare(a + 1.0, b + 1.0);
    }

    static QString builtInTokenName(TokenId id) {
        switch (id) {
            case TokenId::Canvas: return QStringLiteral("canvas");
            case TokenId::Surface: return QStringLiteral("surface");
            case TokenId::SurfaceRaised: return QStringLiteral("surfaceRaised");
            case TokenId::SurfaceHover: return QStringLiteral("surfaceHover");
            case TokenId::SurfacePressed: return QStringLiteral("surfacePressed");
            case TokenId::Accent: return QStringLiteral("accent");
            case TokenId::AccentHover: return QStringLiteral("accentHover");
            case TokenId::AccentPressed: return QStringLiteral("accentPressed");
            case TokenId::TextPrimary: return QStringLiteral("textPrimary");
            case TokenId::TextSecondary: return QStringLiteral("textSecondary");
            case TokenId::TextDisabled: return QStringLiteral("textDisabled");
            case TokenId::Border: return QStringLiteral("border");
            case TokenId::BorderHover: return QStringLiteral("borderHover");
            case TokenId::FocusRing: return QStringLiteral("focusRing");
            case TokenId::Success: return QStringLiteral("success");
            case TokenId::Warning: return QStringLiteral("warning");
            case TokenId::Error: return QStringLiteral("error");
            case TokenId::ShadowColor: return QStringLiteral("shadowColor");
            case TokenId::ShadowRadius: return QStringLiteral("shadowRadius");
            case TokenId::ShadowOffset: return QStringLiteral("shadowOffset");
            case TokenId::GlassTint: return QStringLiteral("glassTint");
            case TokenId::GlassBlurRadius: return QStringLiteral("glassBlurRadius");
            case TokenId::GlassDownsampleRatio: return QStringLiteral("glassDownsampleRatio");
            case TokenId::GlassSaturation: return QStringLiteral("glassSaturation");
            case TokenId::GlassBrightness: return QStringLiteral("glassBrightness");
            case TokenId::GlassHueDegrees: return QStringLiteral("glassHueDegrees");
            case TokenId::GlassEdgeHighlightColor: return QStringLiteral("glassEdgeHighlightColor");
            case TokenId::CornerRadius: return QStringLiteral("cornerRadius");
            case TokenId::BorderWidth: return QStringLiteral("borderWidth");
            case TokenId::AnimationDuration: return QStringLiteral("animationDuration");
        }
        return {};
    }
};

} // namespace

ThemeTokens ThemeTokens::light() {
    return {};
}

ThemeTokens ThemeTokens::dark() {
    ThemeTokens tokens;
    tokens.canvas = QColor(QStringLiteral("#0f172a"));
    tokens.surface = QColor(QStringLiteral("#1e293b"));
    tokens.surfaceRaised = QColor(QStringLiteral("#263244"));
    tokens.surfaceHover = QColor(QStringLiteral("#334155"));
    tokens.surfacePressed = QColor(QStringLiteral("#475569"));
    tokens.accent = QColor(QStringLiteral("#3b82f6"));
    tokens.accentHover = QColor(QStringLiteral("#60a5fa"));
    tokens.accentPressed = QColor(QStringLiteral("#2563eb"));
    tokens.textPrimary = QColor(QStringLiteral("#f1f5f9"));
    tokens.textSecondary = QColor(QStringLiteral("#94a3b8"));
    tokens.textDisabled = QColor(QStringLiteral("#64748b"));
    tokens.border = QColor(QStringLiteral("#334155"));
    tokens.borderHover = QColor(QStringLiteral("#475569"));
    tokens.focusRing = QColor(96, 165, 250, 96);
    tokens.success = QColor(QStringLiteral("#4ade80"));
    tokens.warning = QColor(QStringLiteral("#fbbf24"));
    tokens.error = QColor(QStringLiteral("#f87171"));
    tokens.shadowColor = QColor(2, 6, 23, 128);
    tokens.shadowRadius = 18;
    tokens.glassTint = QColor(15, 23, 42, 88);
    tokens.glassEdgeHighlightColor = QColor(255, 255, 255, 52);
    return tokens;
}

QString ThemeTokens::tokenName(const TokenRef& ref) {
    if (ref.isBuiltIn())
        return ThemeTokensDetail::builtInTokenName(*ref.builtIn);
    return ref.customKey;
}

void ThemeTokens::setCustom(const QString& key, const QVariant& value) {
    if (!key.isEmpty())
        customTokens.insert(key, value);
}

bool ThemeTokens::hasToken(const TokenRef& ref) const {
    if (ref.isBuiltIn())
        return true;
    return ref.isCustom() && customTokens.contains(ref.customKey);
}

QVariant ThemeTokens::lookup(const TokenRef& ref, bool* found) const {
    if (ref.isBuiltIn()) {
        if (found)
            *found = true;
        switch (*ref.builtIn) {
            case TokenId::Canvas: return canvas;
            case TokenId::Surface: return surface;
            case TokenId::SurfaceRaised: return surfaceRaised;
            case TokenId::SurfaceHover: return surfaceHover;
            case TokenId::SurfacePressed: return surfacePressed;
            case TokenId::Accent: return accent;
            case TokenId::AccentHover: return accentHover;
            case TokenId::AccentPressed: return accentPressed;
            case TokenId::TextPrimary: return textPrimary;
            case TokenId::TextSecondary: return textSecondary;
            case TokenId::TextDisabled: return textDisabled;
            case TokenId::Border: return border;
            case TokenId::BorderHover: return borderHover;
            case TokenId::FocusRing: return focusRing;
            case TokenId::Success: return success;
            case TokenId::Warning: return warning;
            case TokenId::Error: return error;
            case TokenId::ShadowColor: return shadowColor;
            case TokenId::ShadowRadius: return shadowRadius;
            case TokenId::ShadowOffset: return shadowOffset;
            case TokenId::GlassTint: return glassTint;
            case TokenId::GlassBlurRadius: return glassBlurRadius;
            case TokenId::GlassDownsampleRatio: return glassDownsampleRatio;
            case TokenId::GlassSaturation: return glassSaturation;
            case TokenId::GlassBrightness: return glassBrightness;
            case TokenId::GlassHueDegrees: return glassHueDegrees;
            case TokenId::GlassEdgeHighlightColor: return glassEdgeHighlightColor;
            case TokenId::CornerRadius: return cornerRadius;
            case TokenId::BorderWidth: return borderWidth;
            case TokenId::AnimationDuration: return animationDuration;
        }
    }

    if (ref.isCustom()) {
        const auto it = customTokens.constFind(ref.customKey);
        if (it != customTokens.constEnd()) {
            if (found)
                *found = true;
            return it.value();
        }
    }

    if (found)
        *found = false;
    return {};
}

ThemeTokens ThemeTokens::detachedCopy() const {
    ThemeTokens copy = *this;
    QHash<QString, QVariant> independentCustom;
    independentCustom.reserve(customTokens.size());
    for (auto it = customTokens.cbegin(); it != customTokens.cend(); ++it)
        independentCustom.insert(it.key(), StyleSnapshotUtils::detachedValue(it.value()));
    copy.customTokens = std::move(independentCustom);
    return copy;
}

bool ThemeTokens::operator==(const ThemeTokens& other) const {
    return canvas == other.canvas && surface == other.surface && surfaceRaised == other.surfaceRaised
        && surfaceHover == other.surfaceHover && surfacePressed == other.surfacePressed
        && accent == other.accent && accentHover == other.accentHover && accentPressed == other.accentPressed
        && textPrimary == other.textPrimary && textSecondary == other.textSecondary && textDisabled == other.textDisabled
        && border == other.border && borderHover == other.borderHover && focusRing == other.focusRing
        && success == other.success && warning == other.warning && error == other.error
        && shadowColor == other.shadowColor && shadowRadius == other.shadowRadius && shadowOffset == other.shadowOffset
        && glassTint == other.glassTint
        && ThemeTokensDetail::fuzzyEqual(glassBlurRadius, other.glassBlurRadius)
        && ThemeTokensDetail::fuzzyEqual(glassDownsampleRatio, other.glassDownsampleRatio)
        && ThemeTokensDetail::fuzzyEqual(glassSaturation, other.glassSaturation)
        && ThemeTokensDetail::fuzzyEqual(glassBrightness, other.glassBrightness)
        && ThemeTokensDetail::fuzzyEqual(glassHueDegrees, other.glassHueDegrees)
        && glassEdgeHighlightColor == other.glassEdgeHighlightColor
        && cornerRadius == other.cornerRadius
        && ThemeTokensDetail::fuzzyEqual(borderWidth, other.borderWidth)
        && animationDuration == other.animationDuration && easingCurve == other.easingCurve
        && customTokens.size() == other.customTokens.size() && [&] {
               for (auto it = customTokens.cbegin(); it != customTokens.cend(); ++it) {
                   const auto otherIt = other.customTokens.constFind(it.key());
                   if (otherIt == other.customTokens.cend()
                       || !ResolvedStyle::variantsEqual(it.value(), otherIt.value())) {
                       return false;
                   }
               }
               return true;
           }();
}

bool ThemeTokens::operator!=(const ThemeTokens& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets

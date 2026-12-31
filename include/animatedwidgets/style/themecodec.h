#pragma once

#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themecodeccontext.h"

#include <QJsonObject>

namespace animatedwidgets {

class ThemeCodec final {
public:
    static constexpr int currentSchemaVersion = 2;

    static QJsonObject themeToJsonObject(const Theme& theme,
                                         const ThemeCodecContext& context = ThemeCodecContext::builtIn(),
                                         ThemeLoadError* error = nullptr);
    static Theme themeFromJsonObject(const QJsonObject& object,
                                     const ThemeCodecContext& context = ThemeCodecContext::builtIn(),
                                     ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);
};

} // namespace animatedwidgets

#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/style/themetokens.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVector>

namespace animatedwidgets {

// Pure-data lossless JSON serializer and validator for Theme and ThemePatch objects.
class ThemeCodec final {
public:
    static constexpr int currentSchemaVersion = 1;

    static QJsonObject themeToJsonObject(const Theme& theme,
                                         QVector<StyleValidationError>* errors = nullptr);
    static QByteArray themeToJson(const Theme& theme,
                                  QJsonDocument::JsonFormat format = QJsonDocument::Indented,
                                  QVector<StyleValidationError>* errors = nullptr);

    static ThemePtr themeFromJsonObject(const QJsonObject& object,
                                        const EffectSchemaTable* effectSchemas = nullptr,
                                        QVector<StyleValidationError>* errors = nullptr);
    static ThemePtr themeFromJson(const QByteArray& json,
                                  const EffectSchemaTable* effectSchemas = nullptr,
                                  QVector<StyleValidationError>* errors = nullptr);

    static QJsonObject patchToJsonObject(const ThemePatch& patch,
                                         QVector<StyleValidationError>* errors = nullptr);
    static QByteArray patchToJson(const ThemePatch& patch,
                                  QJsonDocument::JsonFormat format = QJsonDocument::Indented,
                                  QVector<StyleValidationError>* errors = nullptr);

    static ThemePatch patchFromJsonObject(const QJsonObject& object,
                                          const EffectSchemaTable* effectSchemas = nullptr,
                                          const ThemeTokens* tokens = nullptr,
                                          bool* ok = nullptr,
                                          QVector<StyleValidationError>* errors = nullptr);
    static ThemePatch patchFromJson(const QByteArray& json,
                                    const EffectSchemaTable* effectSchemas = nullptr,
                                    const ThemeTokens* tokens = nullptr,
                                    bool* ok = nullptr,
                                    QVector<StyleValidationError>* errors = nullptr);
};

} // namespace animatedwidgets

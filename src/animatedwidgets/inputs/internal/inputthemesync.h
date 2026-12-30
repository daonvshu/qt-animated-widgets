#pragma once

#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QColor>

namespace animatedwidgets {

class ValueTransition;

// Mutable state references shared by single-line inputs, multiline inputs, and ComboBox.
struct InputThemeStateRefs {
    InputSurfaceFillState& backgroundFill;
    ValueTransition& borderTransition;
    QColor& normalBorderColor;
    QColor& hoverBorderColor;
    QColor& focusBorderColor;
    QColor& errorBorderColor;
    QColor& disabledBorderColor;
    QColor& textColor;
    QColor& disabledTextColor;
    int& borderWidth;
    int& cornerRadius;
    int& animationDuration;
};

struct InputThemeDefaultsInput {
    const InputSurfaceFillState* backgroundFill = nullptr;
    QColor normalBorderColor;
    QColor hoverBorderColor;
    QColor focusBorderColor;
    QColor errorBorderColor;
    QColor disabledBorderColor;
    QColor textColor;
    QColor disabledTextColor;
    int borderWidth = 1;
    int cornerRadius = 6;
    int animationDuration = 300;
    const SurfacePipeline* pipeline = nullptr;
};

// Shared V2 theme mapping helper for single-line inputs, multiline inputs, and ComboBox.
class InputThemeSync final {
public:
    static WidgetThemeSpec buildWidgetSpec(const QStringList& typeChain);
    static ThemeWidgetDefaults captureDefaults(const InputThemeDefaultsInput& input);

    static void applySurfaceFields(const ThemeApplyContext& context,
                                   InputThemeStateRefs& state,
                                   ThemeApplyChanges& changes);
};

} // namespace animatedwidgets

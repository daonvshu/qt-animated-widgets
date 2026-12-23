#pragma once

namespace animatedwidgets {

// Governs how a Theme's nativeStyleSheet() interacts with an existing Qt styleSheet().
enum class NativeStyleSheetPolicy {
    Preserve,
    Replace,
    Append
};

} // namespace animatedwidgets

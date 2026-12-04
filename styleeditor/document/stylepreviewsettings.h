#pragma once

#include <QSize>

enum class StylePreviewLayoutMode {
    Fixed = 0,
    Layout = 1
};

struct StylePreviewSettings {
    QSize size;
    bool widthAuto = false;
    bool heightAuto = false;
    QSize maxSize;
    bool maxWidthAuto = true;
    bool maxHeightAuto = true;
};

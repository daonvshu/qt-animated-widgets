# Optional smooth scrolling

CMake searches for `SmoothScrollbar` in config mode through the normal
`CMAKE_PREFIX_PATH` and `SmoothScrollbar_DIR` search paths. When the exported
`SmoothScrollbar::SmoothScrollbar` target is available, AnimatedWidgets links it
and enables smooth scrolling automatically. Without the package, native scrolling
remains available; the dependency is not downloaded automatically.

Use a package built for the same Qt version, architecture and build configuration
as AnimatedWidgets. CMake reports whether the integration is enabled. Installed
AnimatedWidgets packages built with this integration also resolve SmoothScrollbar
through `find_dependency()`.

The following scroll areas install an area-owned `sscroll::SmoothScrollController`:

- PopupMenu views, including replacement views and nested menus. This covers the
  ComboBox, SearchComboBox, MultiSelectComboBox and SearchPopupMenu result lists.
- TextEdit and TextBrowser, which use pixel-based scroll offsets.
- MultiSelectComboBox's horizontal tag viewport.

Installation is idempotent through `SmoothScrolling::install()`. The controller
handles its own teardown; widgets do not need to uninstall it before destruction.
The controller uses a 300 ms OutCubic wheel transition and the library's default input policies:
native touchpad pixel scrolling, horizontal scrolling when only that axis is
available, Ctrl+wheel preservation, and propagation at scroll boundaries. Existing
scrollbar styles are unchanged. Item views continue to scroll per pixel.

Applications can configure the controller without exposing the optional library
in widget headers, when they link SmoothScrollbar themselves:

```cpp
#include <smoothscroll/smoothscrollcontroller.h>

auto* controller = area->findChild<sscroll::SmoothScrollController*>(
    QString(), Qt::FindDirectChildrenOnly);
if (controller) {
    auto settings = controller->settings();
    settings.animationDuration = 200;
    controller->setSettings(settings);
}
```

For a popup, use its `popupAboutToShow` signal and `popup->view()` as the area.
For TextEdit and TextBrowser, the widget itself is the area. PlainTextEdit and
CompositePlainTextEdit use Qt's native line-based scrolling. Disabling or changing
settings on one controller affects only that scroll area.

## Scrollbar appearance

Multiline widgets, popup lists and cascader columns, and calendar time lists
use the shared scrollbar appearance. Popup menus, including ComboBox dropdowns,
accept overrides through `setScrollBarStyleSheet()` or `setPopupScrollBarStyleSheet()`
on the ComboBox. Pass an empty stylesheet to restore the default appearance.

Use `ScrollBar::installOn()` to install the shared appearance on a Qt scroll
area, before attaching its scrolling controller or connecting to its
scrollbars.

Use `OverlayScrollBar::installOn()` when a `QAbstractScrollArea` should display
floating scrollbars without shrinking its viewport. It hides the area's native
scrollbar chrome, mirrors range/value/drag state bidirectionally (compatible
with `SmoothScrolling` and `QPlainTextEdit`), avoids headers by aligning to the
viewport, and keeps vertical/horizontal corners separated. Popup menus and
cascader columns use `OverlayScrollBar` automatically so item margins remain
symmetric.

Use `setScrollBarStyle()` to configure the scrollbars of multiline widgets,
popup menus, or calendar time selectors. Use `setPopupScrollBarStyle()` on
ComboBox widgets or `SearchLineEdit` to configure their dropdown scrollbars.
Child menus and cascader columns inherit the popup settings. A standalone
`animatedwidgets::ScrollBar` also accepts individual property
setters. The same properties can be set in a Qt stylesheet on the scroll area,
the scrollbar itself, an ancestor widget, or the application:

```css
animatedwidgets--ScrollBar {
    qproperty-handleNormal: #50bcc7d8;
    qproperty-handleHover: #80bcc7d8;
    qproperty-handlePressed: #a8bcc7d8;
    qproperty-handleDisabled: #40bcc7d8;
    qproperty-handleThickness: 6;
    qproperty-animationDuration: 300;
}
```

To set the properties on an owning widget with embedded scrollbars, use the
`scrollBar` prefix. For dropdown popups on ComboBox widgets or `SearchLineEdit`,
configure `popupScrollBarStyle()` / `setPopupScrollBarStyle()` directly.

```css
animatedwidgets--TextEdit {
    qproperty-scrollBarHandleNormal: #507a8494;
    qproperty-scrollBarAutoHideEnabled: true;
    qproperty-scrollBarIdleOpacity: 0.2;
}
```

Use `extent`, `handleThickness`, `minimumHandleLength`, `cornerRadius` and
`endInset` for geometry. In multiline widgets, the frame may increase the end
inset to accommodate its rounded corners. The native vertical bar in
`PlainTextEdit` uses the horizontal bar's appearance properties.

Rules applied directly with `ScrollBar::setStyleSheet()` are appended to the
generated rules. Use the appearance properties for layout-aware customization in
multiline widgets so the scrollbars can adjust to their parent frame.

Handle color transitions take 300 ms by default. Set `animationDuration` to
`0` for immediate color changes.

Auto-hide is disabled by default. Enable it with `autoHideEnabled`. Scrolling,
hovering over the scrollbar, or dragging fades the handle in. It fades out
after `autoHideDelay` (1000 ms by default), allowing an active fade-in to
finish first. Both fades use `autoHideAnimationDuration` (800 ms by default).
Set it to `0` for immediate visibility changes. The scrollbar keeps its layout
space during the fade. Set `idleOpacity` between `0.0` and `1.0` to control
how much of the handle color's opacity remains when idle. The default `0.0`
makes the handle fully transparent. A value of `0.2` retains 20% of its
configured opacity. The properties can also be set in a stylesheet.

```css
animatedwidgets--ScrollBar {
    qproperty-autoHideEnabled: true;
    qproperty-idleOpacity: 0.2;
    qproperty-autoHideDelay: 1000;
    qproperty-autoHideAnimationDuration: 800;
}
```

A direct `::handle` stylesheet rule delegates handle painting and visibility
to Qt.

Define the properties changed by the theme in both the light and dark
stylesheets so each switch sets their new values.

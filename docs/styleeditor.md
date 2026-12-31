# Style editor

The optional `animatedwidgets-styleeditor` application edits the public QWidget
widget properties and generates C++ setter code. It uses a card-based UI
with a live preview, grouped property rows, state preview controls and a code
copy action.

The editor uses AnimatedWidgets buttons, line edits, combo boxes and a plain
text editor, with switches for boolean properties. Fixed controls are declared
in the window and page `.ui` files. Theme colors are resource files under
`resources/styles/light` and `resources/styles/dark`, with matching CSS filenames
for buttons, inputs, labels, surfaces, views, scrollbars and the shared color
palette. `resources/styles/comm` holds reusable structure such as scrollbar
metrics and transparent native input backgrounds. Each theme also supplies
matching branch icons for the property tree. Each declaration occupies its own
line. `StyleThemeUtils` concatenates
the common files first, followed by the selected theme, and `StyleThemeManager`
loads the result on the main window. Page and dialog `.ui` styles retain local
layout, typography and shape settings without fixed theme colors.

Use **Theme manager** in the sidebar to choose Light or Dark. The selection is
remembered separately from documents. `StyleThemeScope` exposes color properties
for custom-painted trees and popup style objects that cannot consume QSS directly;
their colors are defined in each theme's `palette.css`. Newly created rows,
dialogs and editor dropdown menus receive the current theme automatically.
The preview runs in a separate process with its own QApplication and widget tree.
The worker links the built-in preview catalog and loads extensions from the same
application plugin directory as the editor. Each process attaches its own
`StyleEditorThemePlugin` registrations to its own `ThemeContext`. Plugin-provided
widget IDs, property codecs, effects and renderers must match across processes.

## Project themes

In **Theme manager**, import a version 2 theme or enter JSON and choose
**Apply to previews**. A role can specialize a widget family or a concrete type.
For example, create a Filled Button and enter `primary` in **Theme / Style role**.

```json
{
  "version": 2,
  "name": "Ocean",
  "accentColor": "#0284c7",
  "widgets": {
    "FilledButton": {
      "roles": {
        "primary": {
          "cornerRadius": 12,
          "states": { "hover": { "backgroundColor": "#0369a1" } },
          "effects": [{ "type": "sheen", "duration": 900 }]
        }
      }
    }
  }
}
```

The project stores the applied theme in `theme`. Unapplied text is stored in
`themeDraft` and can be resumed after reopening the document. Validation errors
leave the applied theme intact. **Use editor theme** clears both fields and
follows the Light or Dark workspace selection. An explicit project theme stays
active when the editor appearance changes. The canvas background remains a
separate preview setting.

Use **Style sources** in the code panel to inspect the effective values for the
preview state, matching roles and states, derived colors and instance overrides.
Reset a property to its default to let the theme supply its value again.

**Export project** saves the active theme as standalone JSON and provides the
C++ setup for an existing `widget`. The style editor's C++ and mixed code views
include the same setup plus the selected widget's explicit edits. Register any
custom types in the target application's theme context before loading the theme.
The gallery's **Import theme** action registers JSON by name and selects it.
Qt Designer exposes the inherited `styleRole` property on the widget wrappers.
Set this property in a form and apply the theme to the form's scope at runtime.

The application links AnimatedWidgets; the plugin API target remains
independent of the widget library.

Designer forms use short namespaced widget names such as `aw::FilledButton`.
Widget headers provide the `aw` namespace alias; stylesheet type selectors
retain the public meta-object namespace, such as `animatedwidgets--FilledButton`.

The application separates its implementation by responsibility:

- `StyleEditorWindow` owns the document session, the document lifecycle, the
  automatic save timer and the recent document list, and coordinates sidebar
  navigation.
- `navigation/StyleWorkspaceRouter` installs QRouter on the workspace stack,
  registers page meta-types and reuses pages with `pushOrMove2Top`.
- `pages/StyleEditorPage` owns the editor layout, selection and property editing.
- `pages/WorkspacePage` defines the page document contract: `loadDocument`,
  `collectDocument` and `contentChanged`.
- `pages/ThemeManagerPage` edits the project theme and selects the workspace appearance.
- `pages/ExportProjectPage` exports the active theme and its C++ setup.
- The remaining workspace pages currently display their purpose and reserved status;
  they share the `WorkspaceSectionPage` presentation layout.
- `document/StyleDocumentSession` manages serializable content, file persistence
  and document metadata as a child of the main window.
- `settings/StyleEditorSettings` stores the recent document list and the last
  opened document path in `QSettings`, using the same organization and
  application names as the theme selection.
- `document/StyleEditorSession` manages editable property data and cached code
  as a child of the editor page; it has no file APIs or preview QWidget instances.
- `preview/StylePreviewClient` starts and supervises the isolated worker and owns
  the local server. `StylePreviewChannel` frames socket messages, and
  `StylePreviewProtocol` serializes property metadata without executable callbacks.
- `preview/StylePreviewWorker` creates widgets, applies properties and preview
  states, resolves icons and generates code using plugin callbacks. Its canvas
  is embedded by `StylePreviewPanel` as a native foreign window.
- `dialogs/StylePopupDialog` inherits `BasePopupDlg` and supplies animated,
  window-modal dialogs. `StyleMessagePopup` handles messages and confirmations.
  Their layouts and appearance are declared in their `.ui` files. File and
  directory selection uses `QFileDialog`, including document open/save and
  resource browsing.
- `plugins/StylePluginRegistry` loads plugins and resolves widget types.
- `panels/StylePropertyInspector` builds and manages the property rows.
- Property categories are collapsible tree nodes. `StylePropertyRow` puts the
  name, a compact editor and a reset icon on one line. Color values use a swatch;
  hover shows their ARGB value, and unset colors show `Auto`.
  Plugin-defined enable conditions disable the entire row, including its reset
  button, without discarding its value. Conditions are refreshed on edits,
  document restoration, widget changes and resets.
- `dialogs/ColorPickerDialog` inherits `BasePopupDlg` through `StylePopupDialog`.
  Its Designer form contains saturation/value and hue pickers, sixteen preset
  colors, a HEX/RGB/HSV input-format combo box and an alpha slider (0-255) with
  an editable value and dropdown arrow on the right. The arrow opens a
  `PopupMenu` to choose decimal (0-255), integer percentage (0-100) or two-digit
  hexadecimal display with a `0x` prefix. Manual edits update the slider and color;
  percentage inputs accept an optional `%`, and hexadecimal inputs accept an optional
  `0x` prefix. Changing the format preserves the alpha value. The combo box
  switches the numeric input page; edits synchronize the other color representations
  and pickers. Apply updates the property after
  the close animation; Cancel leaves it unchanged, and Auto restores color
  derivation. The picker widgets live under `widgets/colors/`.
  The eyedropper beside the value inputs captures each screen and opens temporary
  overlays with a pixel magnifier and HEX preview. Click to sample RGB while
  retaining the current alpha, or press Escape or right-click to cancel. Picking
  updates the dialog; Apply still confirms the property change. Captures remain
  in memory and are released when the overlays close. Coordinate conversion uses
  each screen's geometry and capture dimensions to support display scaling.
  Unset colors are stored as JSON `null`, separately from fully transparent
  colors, and the built-in plugin exports them as `QColor()`.
- `panels/StyleWidgetTreeModel` groups document styles by plugin category;
  `StyleWidgetTreeAdapter` binds recycled `StyleWidgetTreeRow` widgets and their
  add/edit buttons to stable document item IDs.
- `utils/` contains static helpers for JSON persistence, property editors,
  preview states and C++ code generation.

The editor is a standalone executable. Its implementation classes, including
its built-in plugin implementation, use the global namespace and are not
exported as an application library. Public plugin API types retain the
`animatedwidgets::styleeditor` namespace.

The optional editor requires the QRouter and VirtualItemViews CMake packages.
Add the matching Qt version's installed package prefixes to `CMAKE_PREFIX_PATH`.
The editor imports them using `find_package(QRouter REQUIRED CONFIG)` and
`find_package(VirtualItemViews REQUIRED CONFIG)`, linking `qrouter` and
`VirtualItemViews::VirtualItemViews`. Widget libraries and the plugin API remain
independent of these dependencies.

The main window keeps its sidebar and document toolbar while QRouter switches
the lower workspace. The editor page remains alive when another section is
selected, preserving document contents, property values and the current preview.
Page layouts and local shape styles are declared in their `.ui` files; shared
theme colors are loaded from resources. Future pages derive from `WorkspacePage`,
provide a `Q_INVOKABLE` constructor taking `const QVariant&` and `QWidget*`, and
are registered in `StyleWorkspaceRouter` before navigation.

After an edit, a page emits `contentChanged`. The main window immediately asks
that page to collect its content into the window-owned document and updates the
modified state. Pages replace only the content they own, preserving other pages'
data. Reserved pages collect nothing, so committing content retains existing
widget styles.

The editor works with a document backed by one JSON file. Changes to a document
that has a file are written back automatically after a short delay; there is no
save action. A document without a file is temporary and stays in memory: New
writes the temporary content to the chosen file, while Open and Close ask
whether to save, discard or keep editing. New from a document that already has a
file starts a fresh empty document at the chosen path. Open lists the recent
documents, most recently used first, above an entry for the file dialog, and a
JSON file dropped on the window opens the same way. The last opened document is
restored at startup; when it no longer exists, the editor starts with a
temporary document. New and Open reload all existing pages; pages created later
load the current document when first visited. The sidebar path label shows the
current file, and the status label reports whether changes are saved.

Dialog results are delivered asynchronously after the popup close animation.
File selection supports typed paths, directory navigation, JSON filtering and
overwrite confirmation without native dialogs or nested blocking event loops.
The left panel uses a VirtualItemViews tree. Its root nodes show all main types
from the loaded plugins' `category` fields, including categories without styles.
Click a root's plus button to open `StyleWidgetItemPopup`, choose a subtype in
that category, and name the new style. Each child is an independent widget
instance with its own preview and property values; its edit button reopens the
same dialog to change the subtype or name. The dialog inherits `BasePopupDlg`
through `StylePopupDialog`, and uses a Designer form for its layout and theme.

Renaming retains all properties. Changing subtype keeps the item's ID and
copies properties with matching names and property types; enum values must
also exist in the new subtype. Other properties use the new subtype's defaults.
Cancelling leaves the document unchanged. Search matches categories, style
names and subtypes. Missing plugin types appear under `Unavailable widgets`
and retain their saved data until explicitly replaced with an available type.

Saved documents use a small, versioned JSON format:

```json
{
  "version": 1,
  "name": "Button Theme",
  "items": [
    {
      "id": "filledbutton-example",
      "name": "Primary Button",
      "widgetType": "filledbutton",
      "properties": {
        "cornerRadius": 8,
        "backgroundNormal": "#ff3478f6"
      }
    }
  ]
}
```

Property callbacks and code-generation functions are supplied by the plugin;
only their current values are persisted in JSON. If a document references a
widget type that is not provided by a loaded plugin, its data is retained without
an editable preview. Unknown property values are also preserved on save.

The editor looks for style editor plugins in the following directory. Qt filters
library filenames for the current platform, including DLLs on Windows and shared
objects on Linux.

```text
<editor directory>/plugins/styleeditor/
```

Each built-in category is a separate CMake MODULE target and a separate DLL on
Windows. Building `animatedwidgets-styleeditor` also builds all categories through
the `animatedwidgetsstyleeditorplugins` dependency target. Launch the editor from
its output directory.

| Category | Independent target | Widget types |
| --- | --- | --- |
| Buttons | `animatedwidgetsstyleeditorbuttons` | Filled, outline, bordered and hover buttons, with text or icon |
| Selections | `animatedwidgetsstyleeditorselections` | CheckBox, RadioButton |
| Switches | `animatedwidgetsstyleeditorswitches` | Switch |
| Progress bars | `animatedwidgetsstyleeditorprogressbars` | ProgressBar |
| Sliders | `animatedwidgetsstyleeditorsliders` | Slider |
| Inputs | `animatedwidgetsstyleeditorinputs` | LineEdit, IconLineEdit, PasswordLineEdit, PlainTextEdit, SpinBox, DoubleSpinBox and four composite variants |
| Combo boxes | `animatedwidgetsstyleeditorcomboboxes` | ComboBox, SearchComboBox, CreatableComboBox, TreeComboBox, CascaderComboBox, MultiSelectComboBox, CompositeComboBox |
| Tags | `animatedwidgetsstyleeditortags` | TagWidget |
| Calendars | `animatedwidgetsstyleeditorcalendars` | Date, month, year and time selectors; date, date/time, date range, month and year popups |
| Popups | `animatedwidgetsstyleeditorpopups` | PopupMenu, SearchPopupMenu, TreePopupMenu, CascaderPopupMenu |

DLL output names follow `animatedwidgets-styleeditor-<category>`. For example,
build only the inputs plugin with
`cmake --build <BUILD_DIRECTORY> --target animatedwidgetsstyleeditorinputs`.
Each category has its own directory, CMakeLists, metadata, registration class and
property definitions under `plugins/styleeditor/`. The `utils/` directory shares
property and preview helpers at compile time; it does not combine plugin DLLs.

Display order is independent of DLL filenames. `StyleWidgetTypeOptions` and
`StyleEditorWidgetType` expose `double categoryOrder` and `double order`, both
defaulting to `1000.0`. Smaller values appear first; fractional values such as
`150.5` insert external categories between existing ones. Built-in categories
use Buttons 100, Selections 200, Switches 300, Inputs 400, Combo boxes 500,
Sliders 600, Progress bars 700, Tags 800, Calendars 900 and Popups 1000.
Built-in types within each category use steps of 100 in their declared order.

When multiple plugins contribute to one category, its smallest `categoryOrder`
determines the position of the whole category. Equal category orders fall back
to category names; equal type orders within a category fall back to type IDs.
Non-finite order values use the default. The registry applies these rules after
loading all plugins, so both the category tree and the add-style type selector
share the same order. Existing document styles retain their document order,
and unavailable widget types remain in the final group. Display order is plugin
metadata and is not stored in style documents or generated widget code.

Property definitions include the supported state colors, geometry, animation
settings and resource-backed icons. Composite controls also expose editor-owned
properties with an `editor.` prefix. Their generated statements address
`widget->editor()`; shared frame settings remain on the outer control.
CalendarStyle and the default popup body/list styles are edited through member
bindings. Applying one member preserves the others, and code generation reads,
updates and reapplies the corresponding style object. Font settings include
family, pixel size, bold and italic; margins expose four independent edges.

Preview choices, tree models and selection icons are demonstration fixtures.
Models, application callbacks, composite slot widgets and these sample resources
are not exported as application data. Choose application-owned icon resources
when exporting a selection control. Popup previews are embedded in the preview
canvas; generated code constructs the original popup class.

External plugins only need the lightweight
`AnimatedWidgets::StyleEditorApi` target. They can describe their own QWidget
types without linking the complete AnimatedWidgets library. A plugin that uses
AnimatedWidgets controls for its preview can additionally link
`AnimatedWidgets::AnimatedWidgets`.

The public API is under `animatedwidgets/styleeditor/api`:

- `StyleEditorPlugin` identifies a plugin and returns widget descriptors.
- `StyleEditorWidgetType` creates a widget, describes its editable properties and
  supplies display order metadata and an optional `suggestedSize` for the editor.
- `StyleProperty` declares the editor type, default value, apply callback and C++
  code expression, plus optional `enabledWhen` conditions. An optional
  `codeStatement` callback replaces the generated setter statement for style
  objects, nested editors and other non-property APIs.
- `StylePropertyCondition` matches a controlling property's name and expected
  value. Multiple conditions must all match; no conditions means always enabled.
- `StyleWidgetTypeBuilder` registers a QWidget type, its property definitions and
  an optional suggested size. Creation returns an unmodified widget; default
  values come from another fresh instance of the same type.
- `StyleWidgetTypeOptions` supplies named registration fields: ID, display name,
  category, floating-point category/type order, optional C++ type name, suggested
  size and property definition callback.
- `StylePropertyBuilder` groups properties and binds ordinary `Q_PROPERTY`
  declarations. Text, color, bool, int, float, double, QSize and QKeySequence types are inferred;
  enums, flag combinations and QIcon/QPixmap resource paths have explicit methods.
  `object()` and `defaults()` provide targets for custom member bindings.
- `StylePropertyOptions` describes a property with named fields for its name,
  label, description, binding and enable conditions. Optional enum options or
  scope and current/default icon resources configure explicit bindings.
- `StylePropertyGroup` contains a category name and its property options.
  `StylePropertyBuilder::addGroups` registers all groups before resolving their
  enable conditions, so controllers can appear later in the same batch.
- `StyleEnumOption` maps a stable option name to its numeric value and C++
  expression. Use explicit options for combinations such as alignment flags.
- `StyleCodeExpressions`, under `styleeditor/utils`, formats escaped text,
  colors, floating-point values and icon paths for custom bindings.

The builder API is header-only and remains part of the lightweight
`AnimatedWidgets::StyleEditorApi` target. Existing plugins can still return
`StyleEditorWidgetType` and `StyleProperty` directly. Property descriptors now carry
enable conditions, custom code statements and dedicated icon, size and shortcut
editors. Widget descriptors also carry display order values, so the plugin IID
is version 6.0. Rebuild external plugins
against this API. Existing document property keys are unchanged.

Define property groups in named functions rather than mixing registration,
preview layout and serialization in one callback:

```cpp
#include "animatedwidgets/styleeditor/api/stylewidgettypebuilder.h"

namespace se = animatedwidgets::styleeditor;

class CustomerStyleProperties {
public:
    static void define(se::StylePropertyBuilder& builder) {
        builder.addGroups({content(), shape()});
    }

private:
    static se::StylePropertyGroup content() {
        se::StylePropertyOptions text;
        text.name = QStringLiteral("text");
        text.label = QStringLiteral("Text");
        text.description = QStringLiteral("Widget label text.");

        se::StylePropertyGroup group;
        group.name = QStringLiteral("Content");
        group.properties = {text};
        return group;
    }

    static se::StylePropertyGroup shape() {
        se::StylePropertyOptions radius;
        radius.name = QStringLiteral("cornerRadius");
        radius.label = QStringLiteral("Radius");

        se::StylePropertyGroup group;
        group.name = QStringLiteral("Shape");
        group.properties = {radius};
        return group;
    }
};

// Inside the plugin's widgetTypes() implementation:
se::StyleWidgetTypeOptions options;
options.id = QStringLiteral("customerwidget");
options.name = QStringLiteral("Customer Widget");
options.category = QStringLiteral("Custom");
options.categoryOrder = 150.5;
options.order = 100.25;
options.suggestedSize = QSize(150, 42);
options.defineProperties = &CustomerStyleProperties::define;

return {se::StyleWidgetTypeBuilder::create<CustomerWidget>(options)};
```

`CustomerWidget` must provide the declared readable/writable properties and a
constructor accepting a QWidget parent. The registered C++ type name is read
from its meta-object; the optional `options.typeName` field overrides it for
classes without their own `Q_OBJECT` declaration. Plugins create widgets without
setting preview text, minimum/fixed sizes or background colors.
Generated setters are omitted when the current value equals its known default.

`panels/StylePreviewPanel` owns the preview layout and settings. Its Designer
form provides width and height inputs (1-4096 pixels), a background color swatch
and independent Auto switches for width and height, plus Reset preview. An Auto
dimension uses the preview widget's size hint and size policy so a widget's own
layout can determine that dimension; a fixed dimension uses the entered pixel
value. Widgets remain centered inside a scrollable canvas at the chosen dimensions.
Without a custom size, the editor uses the plugin's suggested size, then the
widget's size hint. Background defaults to the main window's theme
color; Auto in the color picker restores that default. The preview background is
shared by all styles in the current document and stored in the root `preview`
JSON object. Older documents use the first valid item preview background as the
shared color. Custom sizes are stored per document item in its optional `preview`
object. Auto dimensions are stored as `widthAuto` and `heightAuto`; their fixed
pixel values are omitted while Auto is enabled. These editor settings are excluded
from generated widget setter code.

The first preview starts a persistent worker using the editor executable's
internal `--style-preview` mode. The editor owns a user-scoped QLocalServer;
the worker connects with QLocalSocket and a per-launch handshake token. Messages
are versioned JSON with a length prefix and a 16 MiB limit. Increasing request
revisions prevent stale responses from replacing a newer selection or edit.
The worker loads the same plugin directory, while the editor uses plugin type
registrations without constructing preview widgets. Plugin factories, property
callbacks and code expressions execute in the worker. Property metadata, including
defaults and enable conditions, travels back as data.

Only changed properties are applied to an existing preview, preserving running
animations when the canvas background or size changes. Switching items, changing native style sheets or resetting a regular
property recreates the preview to release previous setter overrides. The embedded canvas uses QWindow::fromWinId and
QWidget::createWindowContainer; native embedding requires platform support and
is intended for the Windows editor. The attach message supplies the native host
handle and viewport dimensions so the worker establishes its Qt window parent
and initial geometry before showing the canvas. Container resize events send
viewport-only messages without reapplying widget properties. The container stays
hidden until the first preview is ready. Startup or connection failures show a
Reload preview action. Worker crashes preserve document data; reloading rebuilds
the selected preview from the latest snapshot. The editor detaches the native
window before shutdown, and the worker exits when its local connection closes.
Qt Network is required only by the editor and its IPC tests.

Use `enumeration(name, label, scope)` for a `Q_ENUM` property. The scope is its
fully qualified C++ enum type. For flag combinations or a curated option list,
pass a `QList<StyleEnumOption>` instead; each option supplies its stored name,
numeric value and complete code expression. These names are persisted in JSON,
so keep them stable across plugin versions.

Use `alignment(name, label)` for a Qt alignment property. The editor presents
separate horizontal (Left, Center, Right) and vertical (Top, Center, Bottom)
choices on two stacked rows and combines them internally. JSON keeps the original property key and
combined value; generated code uses a single setter such as
`setContentAlignment(Qt::AlignLeft | Qt::AlignTop)`. Existing saved alignment
values remain compatible, and the centered default still omits the setter.

`icon(name, label, resource, defaultResource)` edits a `QIcon` property through
a resource picker. Use the QRC dropdown to select a `.qrc` file from any directory.
Its first entry opens `QFileDialog`; subsequent
entries switch between previously selected QRC files without adding duplicates.
History entries show full paths to distinguish files with the same name.
The searchable virtual tree groups icons by resource prefixes and alias directories.
Rows display icon previews and names; selection displays the complete reference.
Clear icon restores an empty icon. No manual icon-path entry is required.
QRC images use `:/prefix/alias`, including QRC aliases. The editor resolves images
from all remembered QRC files for preview, with the active QRC taking precedence
when resource references overlap. Switching QRC files preserves other icon previews.
Include the QRC files in the consuming application's build so generated `:/`
references are available at runtime.

Resource settings are shared by document items and saved in an optional
`resources` object. The first QRC's directory becomes the automatic path base,
stored relative to the JSON file in `projectDirectory` for compatibility with
existing documents. The active source and `qrcFiles` history are relative to that
base, including parent-directory references; files on other drives retain absolute
paths. No project selection is required. Temporary documents also support resource
selection. Moving the directory tree together with its JSON and resources
preserves these relative references. Changing the resource source refreshes
preview resolution for all icon properties.

Supply the current and default paths when either is nonempty;
QIcon does not retain a recoverable source path. Both paths default to empty.
QSize properties use separate width and height inputs and generate `QSize(w, h)`.
Shortcuts use portable Qt key-sequence text and generate a `QKeySequence` setter.
Button plugins expose text, icon, icon size, enabled, checkable/checked, shortcut,
auto-repeat settings, auto-default/default and tooltip properties. Checked is
editable only when checkable is enabled; repeat timing requires auto-repeat.
The Content group's Tint icon switch controls `iconHint`: it defaults to false,
preserving original icon colors regardless of the content color. Enable it to
apply content colors to the icon; Animate content controls state transitions
independently. Icon-only variants disable content color and animation controls
until Tint icon is enabled. JSON stores the switch and generated C++ emits
`setIconHint(true)` only when it differs from the default.
For nonstandard properties, construct a `StyleProperty` with custom callbacks
and pass it to `builder.add(property)`. Callback safety for such custom bindings
is the plugin's responsibility; automatic bindings guard the target with QPointer.

Builder methods return false for missing, read-only, unsupported or duplicate
properties and invalid enum options. `errors()` exposes definition diagnostics;
the type builder reports them when building the property list.

Structured groups use `Binding::Automatic` by default. Set `binding` to `Icon`,
`Enumeration` or `Alignment` for explicit bindings; enum bindings use `enumScope`
or `enumOptions`. Define conditions on the affected property itself:

```cpp
se::StylePropertyOptions hover;
hover.name = QStringLiteral("contentHover");
hover.label = QStringLiteral("Hover");
hover.enabledWhen = {{QStringLiteral("animateContentColor"), true}};
```

Register the target and controller in the same `addGroups` batch, or register the
controller beforehand. Batches preserve property order and the builder's current
group. If any binding or enable condition is invalid, the entire batch is rejected
without changing previously registered properties; diagnostics remain in `errors()`.
The original individual registration methods remain available.

Declare enable conditions after registering both properties:

```cpp
builder.enabledWhen(QStringLiteral("contentHover"), QStringLiteral("animateContentColor"));
builder.enabledWhen(QStringLiteral("contentPressed"), QStringLiteral("animateContentColor"), true);
```

The expected value defaults to `true`; other values can be booleans, numbers
or enum option names. Repeated calls with different controlling properties add
conditions that must all match. Missing properties, self-dependencies, invalid
expected values and duplicate controllers are rejected with a builder error.
Plugins returning descriptors directly can fill `StyleProperty::enabledWhen`.
Conditions use current property values and do not recursively follow dependencies;
an unknown controller disables the target. Condition metadata belongs to the plugin,
while saved JSON and generated setters retain disabled properties' configured values.

The built-in button plugin is divided into `ButtonStylePlugin` for registration
and suggested sizes, and `ButtonStyleProperties` for explicit per-type property
groups. Its helpers return structured groups, keeping descriptions, binding kinds
and enable conditions together. Each button type lists the
groups it supports, including the four state backgrounds supported by hover
buttons; no background-normal or border properties are declared for those types.
Hover, pressed, disabled and checked content colors require `Animate content`.
The normal content color remains editable because buttons use it even when
content animation is disabled.

An external plugin follows the normal Qt plugin pattern:

```cpp
class CustomerPlugin : public QObject, public animatedwidgets::styleeditor::StyleEditorPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID)
    Q_INTERFACES(animatedwidgets::styleeditor::StyleEditorPlugin)
};
```

Keep plugin output compatible with the Qt major version used by the editor. The
editor keeps loaded plugin instances alive for the lifetime of the window and
ignores files that do not implement the API interface.

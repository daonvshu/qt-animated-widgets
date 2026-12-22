# Code Style and Organization

- Follow the repository's `.clang-format` for general C++ formatting. Keep the existing style in files you edit; avoid unrelated reformatting.
- Put a constructor definition's opening brace on its own line after the initializer list. Keep the opening brace of ordinary function definitions on the signature line. Apply the constructor exception manually after formatting.
- Leave a blank line between function definitions. Within longer functions, separate distinct steps with blank lines, such as widget creation, configuration, signal connections, and state updates.
- Group related declarations and member variables with blank lines. Keep getter/setter pairs together, and separate different property groups, layout objects, transitions, colors, and flags where that improves readability. Avoid both dense uninterrupted blocks and gratuitous blank lines.
- Use lowercase, concatenated source filenames without underscores. Place public headers under `include/animatedwidgets/<responsibility>/` and implementation files under the matching group in `src/animatedwidgets/`. Keep group-specific helpers in the source group’s `internal/` directory and shared helpers in the source `utils/` directory.
- Put shared state management and layout behavior in a base class only when they are genuinely common. Put reusable drawing or calculation helpers in utility classes with static methods; do not add free global helper functions. Keep each concrete widget's implementation explicit about the properties and behavior it actually supports.
- Follow nearby comment conventions. Add comments only where they clarify non-obvious behavior, and keep code, comments, and commit messages free of conversational language.
- Keep Qt 5 and Qt 6 compatibility when changing public widgets, examples, or Designer plugins.

# Structure and Complexity Guidelines

Treat the thresholds below as review triggers rather than rigid limits; relax them for declarative property tables, lookup tables, or cohesive math routines when splitting would hurt clarity.

- Prefer keeping ordinary functions under ~40 lines; when a complex function exceeds ~80 lines, split distinct responsibilities into focused helpers.
- Prefer keeping function parameter lists to 5 or fewer parameters; at 6 or more parameters, introduce a cohesive parameter or context struct.
- Avoid consecutive unnamed `bool` parameters in call sites; prefer structs with named fields or explicit enums.
- Keep nesting depth shallow (prefer 3 levels or fewer) using early returns and extracted helpers.
- Keep `switch` statements for Qt event dispatch, simple enum conversions, and single-entry algorithm dispatch. Refactor repeated `switch` blocks over the same enum or parallel member variables into table-driven data structures, static strategies, or per-type helpers; extract large `case` bodies into dedicated methods.
- Separate parsing/encoding (codecs), layout/geometry calculation, rendering, and widget interaction state cleanly.
- Use RAII guards for temporary state restoration (such as painter state or reentrancy dispatch depth), and avoid unnecessary allocations or duplicate work on paint hot paths.

# Lifetime and Reentrancy

- Prefer explicit ownership and callback contracts. Before adding a self-guard or reentrancy flag, identify the call that can destroy the object or invalidate state and the subsequent access that needs protection.
- Use `QPointer` for non-owning QObject references that may outlive their targets. For asynchronous callbacks, prefer a QObject context that cancels delivery on destruction. Guard other borrowed objects as needed.
- Direct signal handlers and nested event loops can destroy objects synchronously. When a supported callback can do so, check liveness before the next access, including RAII cleanup. Avoid repeating checks across helper calls that cannot invalidate the object.
- Keep new layout, theme customization, and renderer or effect factory callbacks focused on computing values or constructing objects. Keep widget-tree mutations, theme changes, and nested event loops outside these callbacks. Preserve existing callback guarantees until explicitly revised.
- Review theme-system lifetimes and reentrancy across all modules once all stages are complete. During each stage, address concrete risks in the affected paths and defer speculative hardening to that review.

# Layered Painting

- Apply these rules to new or migrated layered controls, starting with the `AnimatedButtonBase` family.
- Each widget owns its `SurfacePipeline`, animation state, and rendering caches. Reuse the inherited pipeline when a base class already owns one. Capture current visual values once per frame in `initPaintOption()` and pass runtime resources separately by reference.
- Share `initLayoutOption()` between measurement and painting. Resolve renderer insets from stable layout inputs before adding current bounds, interaction state, animated colors, or rotation. Call `updateGeometry()` when a property can change those insets.
- The widget family's `StylePainter` owns the drawing sequence. Compute geometry once and share it across all layers. Call `SurfacePipeline::paintBeforeContent()` with the renderer's background and border callbacks, draw the content, call `paintAfterContent()`, then draw the topmost business overlay.
- `SurfacePipeline` manages glass and dispatches `VisualEffect` instances in stage order. Register independent animated or interactive effects with the pipeline.
- Give each `Renderer` element a default implementation that can be extended or replaced independently. Overriding one element must preserve every other stage. Keep pipeline dispatch out of element callbacks and drawing helpers.
- Use the painter supplied to each callback. Apply the appropriate clip and isolate painter state with an RAII guard around each overridable drawing operation.
- For buttons, fill the surface path directly and stroke its centerline. Avoid clipping and filling the same antialiased path twice. Intersect icon and text clips with the incoming clip. Preserve the incoming clip for overlays and let the renderer opt into clipping to the surface outline.
- Prefer `QSharedPointer<const Renderer>` for shared renderers. Hold a strong reference for the entire frame and keep per-widget mutable state in the widget or its effects.

# Commit Messages

- Format commit subjects in Conventional Commits style: `<type>(<scope>): <summary>`.
- Use lowercase `<type>` (`feat`, `fix`, `refactor`, `perf`, `test`, `docs`, `build`, `chore`) and lowercase `<scope>` matching the touched module or area (e.g. `buttons`, `inputs`, `comboboxes`, `shadow`, `glass`, `effects`, `style`, `styleeditor`, `widgets`). Join multiple scopes with commas and no spaces (e.g. `refactor(progressbars,sliders): ...`).
- Write `<summary>` in concise imperative English starting with a lowercase verb (e.g. `add`, `fix`, `migrate`, `extract`, `remove`), with no trailing period and no conversational language.
- When a commit needs extra context, leave a blank line after the subject and add a brief body explaining the key behavioral or structural changes.

# Dependency Policy

- This repository is a general-purpose widget library, not a business application. The `mimir-kb` skill and its dependency baseline and selection requirements do not apply to work in this repository.

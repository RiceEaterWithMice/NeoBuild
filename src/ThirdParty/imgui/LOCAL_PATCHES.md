# Local Dear ImGui changes

The bundled Dear ImGui source is based on the upstream version recorded by `IMGUI_VERSION` in `imgui.h`.

## Gradient widgets

The project adapts the gradient-button example from [Dear ImGui issue #4722](https://github.com/ocornut/imgui/issues/4722) to the bundled widget internals.

- `ImGui::ColoredButtonV1` is the explicit two-color button used by the editor mode and tool toolbar.
- The regular `Button` and `SmallButton` widget path now uses the same vertical gradient treatment.
- `ArrowButton`, `ImageButton`, `Checkbox` and `RadioButton` use gradient frames for their button-like surfaces. The tile browser deliberately uses a separate transparent image hit target instead.
- `Selectable` menu/list rows, tree headers/collapsing sections and regular tab items also use the gradient treatment when hovered or selected.
- Tile thumbnails intentionally do not use `ImageButton`: the editor draws the image directly and only adds an outline to the selected tile, so there is no filled button surface behind the art.

The colors still come from the normal ImGui widget state colors, so disabled/idle/hovered/active/selected states retain their role. This is an example-derived local widget extension, not a patch for 3D rendering or a change to Dear ImGui's core renderer.

Do not replace the vendored Dear ImGui files without reapplying or deliberately retiring these extensions.

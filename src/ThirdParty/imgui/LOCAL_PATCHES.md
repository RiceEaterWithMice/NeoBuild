# Local Dear ImGui changes

The bundled Dear ImGui source is based on the upstream version recorded by `IMGUI_VERSION` in `imgui.h`.

## Gradient button example

The project adds `ImGui::ColoredButtonV1` to `imgui.h` and `imgui_widgets.cpp`. The implementation adapts the gradient-button example from [Dear ImGui issue #4722](https://github.com/ocornut/imgui/issues/4722) to the bundled widget internals.

It supports the editor toolbar's two-color vertical gradient, text color, rounded frame, hover brightening and normal ImGui item/navigation behavior. This is an example-derived local widget extension; it is not a patch for 3D rendering or a change to Dear ImGui's core renderer.

Do not replace the vendored Dear ImGui files without reapplying or deliberately retiring this extension.

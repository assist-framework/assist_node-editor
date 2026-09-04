# Maintaining the vendored dependency

The `imgui-node-editor` subdirectory contains third-party source code. Keep local Assist-specific changes in `src` and in the module CMake file whenever possible. This makes upstream updates easier to review and prevents application terminology from leaking into the generic canvas.

When updating the dependency, verify API compatibility with the node, pin, link, style, and context drawing code in `assist_node-editor`. Also check the local ImGui wrapper: it exists to avoid conflicting definitions while providing math functions expected by the upstream implementation.

Run a full editor build and exercise selection, linking, nested contexts, zooming, and persistence after an update. Compiler-warning suppression in this module applies to vendored implementation details and should not hide warnings in Assist-owned code.

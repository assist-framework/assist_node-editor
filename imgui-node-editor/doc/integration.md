# Role in Assist

The upstream canvas provides node placement, links, selection, navigation, and low-level drawing behavior. A small local wrapper connects it to the ImGui version used by Assist, supplies the required math helpers, and exposes the concise `ed` namespace alias used by the visual plugin.

Applications normally consume this library indirectly through `assist_node-editor`. Assist nodes, contexts, pins, task state, menus, and persistence are implemented in the higher-level modules and should not be added to this compatibility layer.

CMake builds only the upstream canvas implementation required by the library. The upstream example applications are kept as reference material but are not part of the Assist runtime.

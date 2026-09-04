# Assist Node Editor

Assist Node Editor is the visual workspace for building, inspecting, and organizing Assist processing graphs. It presents runtime nodes as an editable diagram while keeping the graph model, scheduling rules, and data ownership in the core libraries.

The repository is split into focused modules:

- `assist_node-editor` provides the editor, node and pin drawing, contexts, groups, navigation, tags, and style tools.
- `assist_ast_node-editor` saves and restores visual state through the Assist AST system.
- `assist_pylib_node-editor` exposes selected editor actions to Python.
- `assist_blockgen` turns a configured group into reusable C++ block code.
- `imgui-node-editor` integrates the vendored node-canvas dependency with Assist ImGui.

Start with the [repository overview](doc/architecture.md), then use the README of the module relevant to your application.

The editor is intentionally a view over a live Assist graph. Nodes, sockets, connections, contexts, and scheduler behavior remain meaningful without the editor; the visual layer makes those concepts easier to compose and understand.

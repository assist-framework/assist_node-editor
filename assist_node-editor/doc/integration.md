# Integration and build model

Assist Node Editor is an Assist plugin and a graphical client of the live runtime graph. It is intended to be built and loaded as part of the wider Assist workspace.

## Dependencies

The module declares three required dependencies:

- `assist_core`, which owns the workflow model;
- `assist_imgui`, which provides application windows, widgets, and ImGui integration;
- the ASSIST-owned ImGui canvas backend (`node-editor.h/.cpp`), which supplies the interactive graph canvas without a third-party node-editor dependency.

The source currently requests C++17. When built in a workspace whose foundational modules require a newer standard, the complete build should use a compatible common compiler configuration.

## Plugin activation

The CMake target is declared as an Assist plugin. The Assist build orchestration activates it when its required targets are available, places its shared library in the generated runtime layout, and creates the metadata used for discovery.

Loading the plugin registers the visual handlers for core node and pin types. Specialized plugins can register more specific handlers, allowing their components to reuse the editor while providing custom presentation where needed.

## Factory-based rendering

The editor does not hard-code the complete Assist ecosystem. Factories choose visual representations from runtime types:

- node factories select task, data, group, block, or generic node views;
- pin factories select data, signal, list, parameter, interface, proxy, and multiplexed pin views;
- widget and tab factories provide richer editors for particular data or component types.

This architecture lets a newly loaded plugin participate in the editor without modifying the canvas itself.

## View persistence

Visual state is stored through Assist parameters and internal data, including node positions, dimensions, expansion state, tags, and viewport location. AST-facing modules can serialize this state alongside—or separately from—the workflow model.

Keeping model and view persistence separate is important: automated tools may need the workflow without its desktop layout, while different users may want distinct layouts for the same behavior.

## Extending the editor

A new Assist component normally receives the generic node and pin presentation automatically. Add a specialized visual handler only when it materially improves interaction—for example, a dedicated data widget, a domain-specific inspector, or a custom block layout.

Extensions should preserve the editor's core principles: typed connections, explicit execution flow, hierarchical contexts, useful descriptions, and a clear boundary between runtime behavior and visual presentation.


# assist_node-editor

ASSIST node editor plugins and GUI tooling.

The graph canvas is implemented directly by `assist_node-editor` on top of Dear
ImGui.  The previous vendored `imgui-node-editor` dependency is no longer built
or linked.  ASSIST keeps the persistent graph/layout model; the canvas backend
is responsible only for deterministic drawing and interaction.

The unified `NodeView` exposes two projection checkboxes:

- neither checked: historical merged Data + Signals view;
- Data only: full-screen Data projection;
- Signals only: full-screen Signals/task projection;
- both checked: independent split Data / Signals canvases.

See `doc/architecture.md` for the render passes and geometry contract.

# Node editor architecture

`assist_node-editor` now owns its canvas directly on top of Dear ImGui.
There is no runtime or build dependency on the former `imgui-node-editor`
third-party library.

The persistent model remains ASSIST-owned (`BaseNodeGui`, `FrameNode`, frame
pins/links, persistent positions and sizes). The canvas backend in
`assist_node-editor/src/node-editor.{h,cpp}` is deliberately thin: it renders
that resolved frame and keeps only transient interaction state (hover,
selection, drag/resize, pan and connection gestures).

Rendering is ordered in four passes/channels:

1. background/grid and links,
2. node/group backgrounds,
3. node contents/widgets,
4. pins and overlays.

Node, pin and link geometry can be queried after rendering through
`GetNodeBounds`, `GetPinBounds`, `GetPinPivot` and `GetLinkEndpoints`. This is
used by the regression tests to verify the actual ImGui result rather than only
pre-render layout estimates.

The `ax::NodeEditor` namespace is retained only as a source-compatibility
facade while the ASSIST GUI classes are migrated. Its implementation is local
to this plugin and does not include or link the third-party editor.

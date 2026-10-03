# ASSIST-owned node canvas

`assist_node-editor` no longer depends on `imgui-node-editor`. The persistent
model remains the ASSIST graph (`FrameNode`, model node IDs, saved positions and
sizes). The canvas is a thin Dear ImGui rendering/interaction layer and never
becomes a second source of truth.

## Render passes

Each editor frame is rendered in a deterministic order:

1. canvas background and links,
2. node/group backgrounds,
3. ordinary node content,
4. pins and interaction overlays.

The node rectangle is an explicit two-dimensional extent. A pin is measured as
its own relation after ImGui rendered its widget; it cannot implicitly enlarge
the node on the next frame. Public inspection helpers expose the resulting
post-render geometry (`GetNodeBounds`, `GetPinBounds`, `GetPinPivot`,
`GetLinkEndpoints`, `GetRenderEvents`).

## Interaction

Hit-testing happens after all geometry is known. Pins have priority over node
bodies; overlapping nodes are resolved by Z; links are hit-tested against the
same cubic Bezier that is drawn. Dragging and resizing update transient canvas
state, while `NodeView` translates those actions back to the persistent ASSIST
objects exactly as before.

## Projections

Two checkboxes select four presentation modes without creating a second GUI:

- neither checked: historical merged Data + Signals view;
- Data only: full-width Data projection;
- Signals only: full-width Signals projection;
- Data + Signals: two independent canvases side by side.

Merged/Data/Signals positions remain independent persistent positions. The
split panes are undecorated clipping/input regions; the historical menu is the
only visible control panel.

## Geometry regression artifacts

`assist.node_editor.canvas_relations` validates geometry over repeated frames
and writes `node_canvas_relations.svg` plus `node_canvas_relations.json` into its
CTest binary directory. The snapshot contains the exact rectangles/pivots/link
endpoints queried after ImGui rendering. It makes one-pixel drift or pin/node
sizing regressions inspectable rather than merely producing a boolean failure.

# Frame scene architecture

The node editor separates saved GUI state from rendering.

## Rendering pipeline

One editor frame is produced in five ordered phases:

1. `EditorFrameGraph::build(context)` clears the previous transient scene and
   traverses the model. It resolves `BaseNodeGui` and `NodePinGui` objects once,
   creates one `FrameNode`/`FramePin` record per GUI object, and asks each GUI's
   `buildFrame` method to configure that record.
2. Pin records are finalized. Task inputs and outputs are associated with their
   task row, and nodes prepare their ordered data/task/header lists.
3. `collectLinks()` resolves links only after every pin exists. It also marks
   connected sockets as forced-visible for the whole frame. This ordering is
   important: visibility must not depend on whether a link happened to be
   visited before or after its pin.
4. The selected projection (`Mixed`, `DataFlow` or `TaskFlow`) draws its
   `FrameNode` records, then its `FrameLink` records. Duplicate editor IDs are
   rejected by the registration guards because submitting an ID twice in one
   canvas frame can freeze the interactive canvas backend.
5. Measured position and size are written back only where they represent
   persistent user state. The complete `EditorFrameGraph` is discarded and
   rebuilt on the next frame.

No model factory lookup should occur during phases 4 and 5. Rendering uses the
pointers and classifications already stored in the transient records.

## Lifetime and ownership

`BaseNodeGui` and `NodePinGui` are persistent objects stored in Assist internal
data. They own stable editor IDs and serialized state such as position, size,
expansion and explicit pin visibility. They do not render the node canvas.

`EditorFrameGraph` rebuilds a transient scene at the beginning of each editor
frame. During this build, every GUI configures a `FrameNode` or `FramePin`.
Factories and model traversal happen here, before rendering. Links are then
collected once and connected sockets are marked visible for the complete frame.

`FrameNode`, `FramePin` and `FrameLink` are the only canvas renderers. They may
write measured geometry back to persistent GUI state, but they never own model
state and must not outlive the current frame.

The non-owning pointers in a frame record are valid because model objects and
their GUI objects outlive one draw call. `ownedChildren` and `ownedPins` are
only used for presentation-only records created by a plugin; they still have
frame lifetime.

## Responsibilities

The boundary between persistent GUI state and transient rendering is strict:

- `NodeGui` stores stable IDs, saved position/size, expansion, selected layout
  policy and other serializable choices. Its `buildFrame` method describes the
  presentation but contains no ImGui calls.
- `NodePinGui` and sockets store stable IDs and explicit visibility. Their
  `buildFrame` methods select a `FramePinLayout` and provide resolved sockets.
- `FrameNode` owns all node drawing, section ordering, tree drawing, resize
  feedback, context backgrounds and layout-specific presentation.
- `FramePin` owns labels, icons, pin scopes, tooltips and contextual menus.
- `FrameLink` owns link submission to the ASSIST canvas backend.
- `EditorFrameGraph` owns traversal, deduplication, lookup indexes, link
  collection and projection filtering.

Persistent objects may parameterize rendering; they must not become renderers
again. Conversely, a frame record must not become a second source of saved
state.

`FrameNode` receives behavior through resolved options and narrow callbacks:
`contextCanvas`, `expandable`, `expanded`, `setExpanded`, `resolveColor`,
`fitChildren`, resize callbacks and `translatePersistent`. The renderer tests
these options; it never discovers a `NodeGui` subtype with `dynamic_cast`.
Names and class suffixes likewise travel through `title` and `subtitle`.

## One FrameNode, several layouts

`FrameNodeLayout` selects data interpreted by the single `FrameNode::draw`
implementation:

- `Standard`: regular nodes and contexts using saved canvas positions.
- `TreeRoot`: root of a continuously arranged tree, currently used by SOFA.
- `TreeBranch`: expandable tree node, optionally represented by a detached
  placeholder while its real node is drawn at its saved standalone position.
- `TreeLeaf`: a leaf such as a SOFA object.

There is intentionally no renderer subclass. A plugin configures `title`,
`subtitle`, IDs, pins, external sockets and owned child `FrameNode` records in
its `buildFrame` method. All ImGui calls remain in the frame classes.

### SOFA tree sizing

The SOFA tree uses a column layout. Before drawing, `FrameNode` measures the
intrinsic content width of the root and every attached descendant. The shared
column width includes the deepest indentation required by the widest item.
Each child is positioned at `root X + indentation`, and that indentation is
subtracted from its internal width. Consequently all attached nodes have the
same right edge while their hierarchy remains visible on the left.

The surrounding rectangle is computed separately from the actual node bounds.
Measured post-ImGui canvas sizes may be used for this decoration, but must not
be fed back into the shared layout width: node-editor padding would otherwise
be accumulated again every frame and cause unbounded growth.

Detached branches do not contribute to the attached tree column. Their
placeholder remains in the tree and the detached node uses its persistent
canvas position.

## Coordinate systems

There are three relevant coordinate spaces:

- persistent node positions and `ed::GetNodePosition()` are canvas coordinates;
- ordinary ImGui cursor positions are local to the current window/node;
- `ImGui::GetCursorScreenPos()` and mouse positions are screen coordinates.

Node backgrounds and SOFA hierarchy decorations are submitted in the same
canvas draw channel as node-editor geometry and use the canvas values returned
by `ed::GetNodePosition()`. Do not apply `CanvasToScreen` to those values a
second time. Tooltips and independent overlay windows are screen-space UI and
may require conversion.

Width constraints must be anchored to the node-local cursor origin. Drawing a
right-side pin can leave the cursor displaced; creating a width-defining
`Dummy` from that displaced cursor adds the offset to the node width.

Section separators are bounded draw-list lines. `ImGui::Separator()` must not
be used inside a node canvas because it expands to the host window width and
can make nodes enormous, move pins, and distort links.

## Visibility rules

A socket is visible when it is explicitly enabled by persistent GUI state or
forced visible for the current frame because it is connected outside its
owner. Forced visibility is frame-epoch based so the result is independent of
draw order.

The label and socket of a `FramePin` must use the same visibility predicate.
Never iterate a raw pin list and call `FramePin::draw` without filtering it:
the label could otherwise appear while `drawSocket` correctly hides its
socket. Exported context pins additionally respect projection and multiplex
membership.

## Layout policies

Contexts persist a `layout_policy` value and expose it through
`ContextNodeGui::getLayoutPolicy` / `setLayoutPolicy`:

- `Stored`: never change saved positions automatically.
- `InitializeMissing`: preserve loaded positions and place only nodes whose
  `position_initialized` flag is false. This is the default for contexts.
- `Continuous`: recompute the layout every frame. SOFA tree frames use this
  policy and place their children below their parent.

For compatibility with older saved files, a non-zero saved position counts as
initialized even when the new flag is absent. Before automatic placement,
`UpdateLayout` estimates zero sizes from the node title and visible socket rows;
therefore first-time layout does not depend on a previous draw call.

When only part of a connected component is uninitialized, the first initialized
node anchors the generated component. Existing positions are restored exactly;
only missing positions are committed to the persistent GUI objects.

## Extension checklist

To add a new visual node type:

1. Keep persistent parameters and stable IDs in its GUI object.
2. Implement `buildFrame(FrameNode&)` using only scene configuration methods.
3. Select a `FrameNodeLayout` and `FrameLayoutPolicy`.
4. Add pins with `FrameNode::addPin`, children with `FrameNode::addChild`, then
   call `finalizePins` after task inputs and outputs have been captured.
5. Never call ImGui or the interactive canvas backend from `buildFrame`.
6. Give every frame node, pin and link a unique stable editor ID. Do not draw
   the same ID in two records or projections on the same canvas frame.
7. Keep canvas and screen coordinates explicit at decoration boundaries.
8. If drawing reports geometry back to `NodeGui`, verify that the value excludes
   renderer-added padding and therefore reaches a fixed point across frames.

Minimal configuration example:

```cpp
void MyNodeGui::buildFrame(FrameNode& frame) const {
    frame.layout = FrameNodeLayout::Standard;
    frame.layoutPolicy = FrameLayoutPolicy::InitializeMissing;
    frame.title = m_node->getName();
    frame.subtitle = m_node->getClassName();

    for (auto* value : m_node->getConnectable())
        frame.addPin(value);
    frame.finalizePins();
}
```

This method describes what will be drawn. The centralized `FrameNode::draw`
implementation decides how it is drawn.

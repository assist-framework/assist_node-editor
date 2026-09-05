# Frame scene architecture

The node editor separates saved GUI state from rendering.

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
5. Never call ImGui or imgui-node-editor from `buildFrame`.

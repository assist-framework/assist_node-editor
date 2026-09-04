# Visual persistence

The AST integration saves presentation state separately from the behavior of the graph. This includes editor parameters, tag colors, per-node GUI parameters, context contents, and optionally the visible region of a node view.

During loading, the editor first refreshes its layout from the root context. Saved GUI entries are then matched to existing nodes by name and delegated to the appropriate AST loader. Group and context views repeat this process for their children.

This name-based approach keeps saved files readable and stable, but node names are part of the persistence contract. Renaming or removing a node means its previous visual entry can no longer be applied. Unsupported properties are ignored with a descriptive diagnostic, which helps older and newer saved layouts coexist.

Viewport saving is optional. Applications can preserve the last working area when continuity matters, or leave it disabled when every session should choose its own framing.

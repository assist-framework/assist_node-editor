# Assist Node Editor

Assist Node Editor provides the visual canvas used to inspect and edit ASSIST component, data and execution graphs.

## Modules

- **`assist_node-editor`** implements graph layout, drawing and interaction.
- **`assist_ast_node-editor`** connects the canvas to persistent graph structures.
- **`assist_pylib_node-editor`** exposes node-editor integration to Python.

The graph model remains owned by Assist Core and AST; the editor is a projection used for authoring and debugging.

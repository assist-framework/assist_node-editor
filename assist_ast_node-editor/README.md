# Assist AST Node Editor

This plugin preserves the visual state of an Assist node graph in the same AST-based format used by the wider Assist ecosystem. It lets an application reopen a graph with familiar node positions, editor settings, tag colors, nested layouts, and viewport state.

The plugin does not create the processing graph. Nodes and contexts must already exist when the visual state is restored; saved entries are matched to live nodes by name.

- [How visual persistence works](doc/persistence.md)
- [Application integration](doc/integration.md)

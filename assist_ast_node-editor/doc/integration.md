# Application integration

Link or load this plugin alongside `assist_ast` and `assist_node-editor`. Its registration hooks add serializers for the node editor, node views, base node GUIs, and context GUIs to the existing AST factories.

Restore the processing model before restoring the editor state. The loader expects the root context and its named nodes to be available, and their graphical representations must have been created. If either condition is missing, the plugin reports which visual state could not be restored instead of creating an incomplete model.

When saving, treat the resulting AST as application state rather than as the definition of node behavior. The visual document complements the graph configuration; it does not replace component registration, connections, or scheduler setup.

# Runtime requirements

Load this plugin only when the Python runtime, Assist Python bindings, and node editor are active. A requested node must exist in the root context and must already have a graphical representation.

If a name does not match a node, or if the editor has not created the corresponding GUI yet, the module returns a Python error explaining which condition is missing. Scripts that run during startup should therefore wait until the graph and editor layout have both been initialized.

The binding intentionally exposes a small surface. Graph construction, data connections, and scheduler control belong to their respective Assist APIs; this plugin focuses on visual automation.

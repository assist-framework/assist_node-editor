# Python API

The `pylib_node_editor` module provides `get_gui(node)`. The argument may be a node name or an Assist node object. The function returns the graphical object associated with that live node.

The returned object currently exposes two convenience actions:

- `set_position(x, y)` moves the node to canvas coordinates.
- `open_popup()` opens the node configuration popup when that GUI provides one.

These calls manipulate the current editor session. They do not create nodes and do not replace normal graph or AST APIs.

```python
gui = pylib_node_editor.get_gui("camera")
gui.set_position(120.0, 80.0)
gui.open_popup()
```

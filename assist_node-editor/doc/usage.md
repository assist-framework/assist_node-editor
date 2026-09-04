# Using the node editor

The editor is designed around direct manipulation of a live workflow.

## Create a component

Open the canvas background menu to display **Add Component**. The catalogue is built from the component types registered by loaded Assist plugins. Use the search field to filter by class, template, or namespace, then select an entry to create it at the cursor position.

If the cursor is inside an expanded context, the new component can be placed into that context. The component is initialized after creation and immediately becomes part of the live graph.

## Configure a node

Open a node's context menu to choose which parameters and pins are visible. Data nodes can display an inline value editor when a compatible widget is registered. Double-clicking a node can open the more complete view supplied for that component or data type.

Descriptions and tooltips are part of the workflow experience. Hover nodes, pins, and tasks to inspect types, validity information, requirements, execution counts, and component help.

## Create a connection

Drag from one pin to another. A green preview indicates that the connection is accepted; releasing creates it. A red preview indicates rejection, and its tooltip explains the incompatible direction, type, context path, or connection policy.

The editor validates both possible directions, so users do not need to memorize which endpoint must be dragged first. The underlying Assist model remains responsible for the final compatibility decision.

## Delete and reorganize

Links and nodes can be selected and deleted through the canvas interaction. Removing a visual node removes the corresponding component from its Assist context; connection cleanup follows the runtime ownership rules.

Use groups to organize related nodes. Dragging nodes into an expanded group changes their parent context. Blocks can be converted into editable groups when their internal structure needs to be adapted.

## Navigate a large workflow

The Navigation panel provides several ways to move through a graph:

- **Fit all nodes** frames the current canvas content;
- **Fit selection** focuses the selected nodes;
- **Automatic layout** arranges the current context;
- **Search components** filters the navigation tree;
- context tabs and the context path move between nested levels.

External pins can be shown when inspecting a context, making connections across its boundary visible without flattening the graph.

## Select and tag nodes

The Selection panel summarizes the current selection. Tags add a lightweight visual classification that is independent of component type. Create a named color, apply it to the selected nodes, or remove tags from the selection.

Tags are useful for highlighting functional stages, hardware ownership, execution domains, or any project-specific grouping that should remain visible across contexts.

## Adjust appearance

The Style panel controls node colors, borders, rounding, pin appearance, link strength, flow animation, scrolling, and group presentation. These settings affect readability only; they do not change workflow execution.

Enable diagnostics when investigating connection behavior or runtime state. Diagnostic displays are intentionally optional so the normal editing view remains focused on the workflow.


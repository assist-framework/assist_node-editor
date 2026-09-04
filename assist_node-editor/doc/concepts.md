# Visual concepts

Assist Node Editor is a view of the live Assist model. Its visual vocabulary closely follows the concepts defined by Assist Core.

## Nodes are components

Each node represents an Assist component. The node header shows its name, while its body can expose parameters, data pins, signal pins, tasks, and custom widgets. Different colors distinguish task nodes, data nodes, groups, and blocks.

Hovering a node reveals its runtime class, template, namespace, and component description. This information helps users identify a component without exposing implementation details during normal editing.

## Pins describe capabilities

Pins are typed endpoints rather than arbitrary connection points. Their role and direction communicate what a component can receive or publish:

- parameter pins expose configurable values;
- data inputs consume values from another component;
- data outputs publish values;
- bidirectional data pins can participate in both directions;
- signal outputs emit events;
- task inputs react to events or data changes;
- list pins connect one endpoint to several compatible data sources or destinations.

Pin tooltips show the underlying type, validity, help text, and useful runtime details. This allows a user to understand why two endpoints can—or cannot—be connected.

## Links make dependencies explicit

Dragging between compatible pins proposes a connection. The editor asks both endpoints whether the relationship is valid and displays the returned explanation when it is rejected.

Data links and signal links may look similar, but they express different intentions. A data link answers “where does this value come from?” A signal link answers “what causes this task to run?” A clear workflow often needs both.

## The canvas is hierarchical

Groups and blocks can contain child nodes. When expanded, a context displays its internal workflow directly on the canvas. When collapsed, it behaves as a compact node with an external interface.

The editor stores position and size for every visual node. Moving, resizing, grouping, or applying automatic layout changes presentation without changing the algorithms implemented by the components.

## Visual state complements model state

Node positions, sizes, tags, viewport location, and visibility choices belong to the view. Component parameters, connections, and hierarchy belong to the model. Keeping this distinction allows the same workflow to be presented differently without changing its behavior.


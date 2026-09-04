# Contexts and public interfaces

Contexts are how Assist Node Editor keeps large workflows understandable. They provide hierarchy while preserving explicit connections between levels.

## Groups and blocks

A **group** is an editable container. It is useful while organizing a workflow, experimenting with structure, or exposing pins dynamically.

A **block** is a reusable composition with a more deliberate boundary. Users interact with its public pins without needing to depend on every internal component. A block can be converted into an editable group when its internal graph must be changed.

Both can be expanded to reveal their child nodes or collapsed to present a compact interface.

## Exported pins

An internal pin is not automatically part of its parent's interface. The **Expose pins** menu lets users select which internal endpoints should appear on the context boundary.

An exported pin has two visual roles:

- an internal endpoint connected to the component inside the context;
- an external endpoint used by components outside the context.

The editor draws these interface pins before the child task nodes, keeping the context boundary visually distinct from its internal processing graph. Hovering an exported pin can reveal the components connected outside the current context.

Stable exported names are valuable. They form the public vocabulary of a group or block and allow its internal layout to evolve without forcing callers to reconnect to implementation details.

## Multiplexed interfaces

A multiplexed interface combines several compatible endpoints behind one named context-level pin. The editor can create multiplexers for:

- data inputs;
- data outputs;
- signal inputs;
- signal outputs.

After creating the interface, compatible exported pins can be assigned to it through their pin menus. Multiplexing is useful when several internal components share the same external role, but it should not hide meaningful differences between unrelated data or event paths.

## Working inside a context

Expanding a context displays child nodes relative to the context's position. The context can resize itself around those children, while a resize handle still allows manual adjustment. Child nodes are drawn above their containing group so they remain interactive and readable.

Context tabs and breadcrumb-style navigation provide another way to focus on one level. This is often preferable when a deeply nested workflow becomes crowded on the full canvas.

## Interface design guidelines

- Expose only endpoints that callers genuinely need.
- Use names that describe purpose rather than internal implementation.
- Keep data flow and signal flow distinct.
- Use multiplexing for compatible endpoints with a shared role.
- Prefer blocks once an internal composition and its public contract have stabilized.


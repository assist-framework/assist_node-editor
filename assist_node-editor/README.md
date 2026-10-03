# Assist Node Editor

Assist Node Editor is the visual workspace for building and understanding Assist workflows. It turns the runtime graph provided by Assist Core into an interactive canvas where users can create components, configure parameters, connect data and events, organize subgraphs, and inspect execution state.

The editor is not a separate workflow engine. Every visual node, pin, and link represents an object or connection in the live Assist graph. Changes made on the canvas therefore change the running model, while the AST and serialization plugins decide how that model is stored.

## What the editor provides

- A searchable component catalogue for creating registered Assist nodes.
- Typed pins and immediate feedback when a connection is not valid.
- Dedicated visual styles for tasks, data, groups, and reusable blocks.
- Expandable contexts that show nested workflows without losing their hierarchy.
- Exported and multiplexed pins for designing clear public interfaces.
- Navigation, selection, automatic layout, tags, and appearance controls.
- Inline parameter widgets and detailed diagnostic tooltips.
- Persistent view information such as node position, size, tags, and viewport location.

## Documentation

- [Visual concepts](doc/concepts.md) explains how the editor represents an Assist graph.
- [Using the node editor](doc/usage.md) presents the main user workflow and interactions.
- [Contexts and public interfaces](doc/contexts.md) covers groups, blocks, exported pins, and multiplexing.
- [Integration and build model](doc/integration.md) explains where the editor fits in the Assist ecosystem.

## Design philosophy

The editor aims to make both **data flow** and **execution flow** visible. Data connections show where values come from; signal connections show when work is triggered. Keeping those two concerns explicit makes complex interactive, simulation, and control workflows easier to inspect and evolve.

Hierarchy is equally important. A large graph should not become a single flat diagram. Contexts let users work at several levels of detail, while blocks expose only the connections that form a meaningful public interface.

## Relationship to other Assist modules

Assist Node Editor depends on:

- **Assist Core** for nodes, data, tasks, connections, contexts, and factories;
- **Assist ImGui** for the surrounding graphical interface and widgets;
- **ASSIST ImGui canvas** (`src/node-editor.{h,cpp}`) for deterministic nodes, pins, links, selection, navigation and post-render geometry inspection.

Optional Assist plugins extend the component catalogue, provide specialized data widgets, or add persistence formats. The editor discovers those capabilities through the same factory system used by the rest of Assist.

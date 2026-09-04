# Repository overview

## A visual layer over Assist

Assist separates the processing model from its presentation. `assist_core` owns nodes, contexts, connectable values, tasks, and scheduling. This repository observes that model and builds an interactive node canvas around it. Editing a connection or opening a node configuration therefore acts on the same objects used by the application, rather than on a separate diagram format.

## How the modules fit together

`imgui-node-editor` supplies the low-level canvas and interaction primitives. `assist_node-editor` translates Assist concepts into nodes, pins, links, nested contexts, and editor tools. The AST module persists presentation choices, the Python module offers scripting access to GUI objects, and Block Generator converts a useful group into source code that can become a normal reusable component.

This division keeps optional capabilities independent. An application may use the main editor without Python or code generation, and can add AST persistence only when saved layouts are required.

## Contexts and scheduling

A context is both a model boundary and a visual level. Opening a context shows the tasks and nodes it owns, while exported pins form its public interface. Exported pins are drawn before the contained tasks so task nodes remain visually prominent and easy to interact with.

The scheduler still decides when tasks run. The editor exposes graph structure and status, but it does not replace execution policy. This distinction is important when diagnosing a graph: a valid visual connection describes data flow, while scheduler configuration describes execution flow.

## Build philosophy

The root CMake file assembles the canvas dependency first and then registers each Assist plugin. Individual modules declare only the Assist libraries they need. This makes the feature set composable and keeps the third-party canvas behind a small integration layer.

The code currently relies on C++17 or C++20 depending on the module, shared-library plugin loading, constructor-based registration, and platform-specific compiler attributes. These choices should be reviewed when targeting a new toolchain, particularly Windows.

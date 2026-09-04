# Generating a block

Open the Block Generator custom window and choose a source group from the root context. Give the generated class a C++ name and namespace, then add any application-specific include directives.

The preview is generated from the group's nodes, internal connections, exported inputs and outputs, and multiplexed interfaces. You can edit the preview directly. Once edited, automatic regeneration stops so your changes are preserved; **Regenerate from group** discards that manual divergence and rebuilds the preview from the current group.

Treat the result as reviewed source code, not as a blind export. Choose stable names, verify includes and namespaces, compile the result, and test that its public pins express the intent of the original group.

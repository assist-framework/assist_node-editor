# The node canvas is implemented directly by assist_node-editor on top of Dear ImGui.
# No third-party node-editor target is built or linked anymore.
add_assist_plugin(assist_node-editor)
add_assist_plugin(assist_pylib_node-editor)
add_assist_plugin(assist_ast_node-editor)
add_assist_plugin(assist_blockgen)

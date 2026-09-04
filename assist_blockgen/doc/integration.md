# Metadata and integration

Block Generator relies on the C++ parser metadata produced for compiled Assist sources. At startup it reads `compiled_sources.txt`, discovers each source directory's `.cpp_parser.json`, and builds the type catalog displayed beside the code preview.

If `compiled_sources.txt` is unavailable, component metadata cannot be loaded and code generation may lack the information needed to resolve types, members, and headers. Ensure the application's file repository can locate that file and that parser metadata is refreshed after component declarations change.

The plugin depends on the core model, the node editor, ImGui, the text editor, and the C++ interface/parser support. It is a development tool and can be omitted from deployments that never generate source code.

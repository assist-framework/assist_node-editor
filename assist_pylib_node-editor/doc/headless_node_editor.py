"""Render a complete hidden Assist ImGui application to BMP."""
import argparse
import importlib.util
import os
import libassist_pylib as assist


def load_scene(path):
    import pylib_core
    if not path:
        graph = pylib_core.get_context()
        graph.clear()
        graph.create_node("RTScheduler", "scheduler")
        graph.create_node("PyExecuteFunction", "python_task", function="pass")
        graph.initialize()
        return graph

    path = os.path.abspath(path)
    spec = importlib.util.spec_from_file_location("assist_screenshot_scene", path)
    if not spec or not spec.loader:
        raise RuntimeError(f"Cannot load scene: {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    result = module.build_scene()
    return result[0] if isinstance(result, tuple) else result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scene", default=os.environ.get("ASSIST_SCREENSHOT_SCENE", ""))
    parser.add_argument("--output", default=os.environ.get("ASSIST_SCREENSHOT_OUTPUT", "node-editor.bmp"))
    parser.add_argument("--focus", default=os.environ.get("ASSIST_SCREENSHOT_FOCUS", "python_task"))
    args = parser.parse_args()

    for plugin in ("assist_glfw", "assist_node-editor", "assist_pylib_imgui",
                   "assist_pylib_glfw", "assist_pylib_node_editor"):
        assist.load_plugin(plugin)

    import pylib_glfw
    import pylib_imgui
    import pylib_node_editor

    graph = load_scene(args.scene)
    window = pylib_glfw.create_headless_window()

    overview = pylib_imgui.create_gui("NodeView", name="Overview")
    detail = pylib_imgui.create_gui("NodeView", name="Documentation")
    window.add_custom_gui(overview)
    window.add_custom_gui(detail)
    window.select_tab("Documentation")

    if args.focus:
        node = graph.get_node(args.focus)
        if node is None:
            raise RuntimeError(f"Unknown focus node: {args.focus}")
        detail.select_node(node)
        pylib_node_editor.get_gui(node).set_position(320, 180)
    detail.fit_all()

    for _ in range(3):
        pylib_glfw.render(window)
    pylib_glfw.save_bmp(window, args.output)


if __name__ == "__main__":
    main()

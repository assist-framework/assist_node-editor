#include <assist/visual/NodeEditor.h>
#include <assist/pylib/module/AssistPythonModule.h>
#include <assist/pylib/module/AssistPythonTypes.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/gui/NodeView.h>

namespace assist::pylib::binding {

int bind_node_view = AssistPython::RegisterPyBinding()
.add<assist::visual::NodeView>("fit_all", "Fit all visible nodes on the next application frame.",
[] (PyObject* self, PyObject*, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    view->fitAll(); return AssistPython::returnNone();
})
.add<assist::visual::NodeView>("select_node", "Select a node in this NodeView.",
[] (PyObject* self, PyObject* args, PyObject*) -> PyObject* {
    auto parsed = AssistPython::parseArguments<assist::core::BaseNode>(args);
    if (!parsed->isValid()) return AssistPython::returnError(parsed->error());
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    view->selectNode(assist::visual::NodeEditor::toGui(parsed->get<0>()));
    return AssistPython::returnNone();
})
.add<assist::visual::NodeView>("enable_frame_diagnostics", "Enable or disable lightweight per-frame rendering statistics.",
[] (PyObject* self, PyObject* args, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    int enabled = 0;
    if (!PyArg_ParseTuple(args, "p", &enabled)) return nullptr;
    view->enableFrameDiagnostics(enabled != 0);
    return AssistPython::returnNone();
})
.add<assist::visual::NodeView>("navigate_to_bounds", "Fit the editor camera to a canvas rectangle (xmin, ymin, xmax, ymax).",
[] (PyObject* self, PyObject* args, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    double x0, y0, x1, y1;
    if (!PyArg_ParseTuple(args, "dddd", &x0, &y0, &x1, &y1)) return nullptr;
    if (!(x1 > x0 && y1 > y0)) return AssistPython::returnError("Expected positive canvas bounds");
    view->navigateToCanvasBounds(ImRect(ImVec2(static_cast<float>(x0), static_cast<float>(y0)),
                                        ImVec2(static_cast<float>(x1), static_cast<float>(y1))));
    return AssistPython::returnNone();
})
.add<assist::visual::NodeView>("frame_render_stats", "Return statistics from the last rendered frame, with accepted links distinct from submitted links.",
[] (PyObject* self, PyObject*, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    const auto s = view->frameRenderStats();
    return Py_BuildValue("{s:K,s:K,s:K,s:K,s:K,s:K,s:K,s:K,s:K,s:K,s:K,s:d,s:K,s:K,s:K,s:K}",
        "frame", static_cast<unsigned long long>(s.frame),
        "model_links", static_cast<unsigned long long>(s.modelLinks),
        "submitted_nodes", static_cast<unsigned long long>(s.submittedNodes),
        "submitted_pins", static_cast<unsigned long long>(s.submittedPins),
        "submitted_links", static_cast<unsigned long long>(s.submittedLinks),
        "active_model_links", static_cast<unsigned long long>(s.activeModelLinks),
        "culled_root_nodes", static_cast<unsigned long long>(s.culledRootNodes),
        "selected_objects", static_cast<unsigned long long>(s.selectedObjects),
        "accepted_links", static_cast<unsigned long long>(s.acceptedLinks),
        "one_endpoint_outside", static_cast<unsigned long long>(s.oneEndpointOutside),
        "both_endpoints_outside", static_cast<unsigned long long>(s.bothEndpointsOutside),
        "zoom", static_cast<double>(s.zoom),
        "sofa_proxy_model_links", static_cast<unsigned long long>(s.sofaProxyModelLinks),
        "sofa_proxy_accepted_links", static_cast<unsigned long long>(s.sofaProxyAcceptedLinks),
        "sofa_boundary_model_links", static_cast<unsigned long long>(s.sofaBoundaryModelLinks),
        "sofa_boundary_accepted_links", static_cast<unsigned long long>(s.sofaBoundaryAcceptedLinks));
})
.add<assist::visual::NodeView>("canvas_view_bounds", "Return current viewport bounds in canvas coordinates (xmin, ymin, xmax, ymax).",
[] (PyObject* self, PyObject*, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    const auto b = view->canvasViewBounds();
    return Py_BuildValue("(dddd)", static_cast<double>(b[0]), static_cast<double>(b[1]),
                                   static_cast<double>(b[2]), static_cast<double>(b[3]));
})
.add<assist::visual::NodeView>("accepted_link_ids", "Return sorted link identities accepted by the backend in the last diagnostic frame.",
[] (PyObject* self, PyObject*, PyObject*) -> PyObject* {
    auto* view = AssistPython::reinterpret_self<assist::visual::NodeView>(self);
    if (!view) return AssistPython::returnError("NodeView is null");
    const auto stats = view->frameRenderStats();
    PyObject* list = PyList_New(static_cast<Py_ssize_t>(stats.acceptedLinkIds.size()));
    if (!list) return nullptr;
    for (std::size_t i = 0; i < stats.acceptedLinkIds.size(); ++i) {
        PyObject* id = PyLong_FromUnsignedLongLong(static_cast<unsigned long long>(stats.acceptedLinkIds[i]));
        if (!id) { Py_DECREF(list); return nullptr; }
        PyList_SET_ITEM(list, static_cast<Py_ssize_t>(i), id);
    }
    return list;
});

//int bind_mw = AssistPython::RegisterPyBinding()
//.add<assist::visual::NodeEditor>("get_gui", "Get gui node view",
//[] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {


//    return AssistPython::makePy((unsigned) mw->getId());
//})
//;
}

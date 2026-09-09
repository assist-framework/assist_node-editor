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
});

//int bind_mw = AssistPython::RegisterPyBinding()
//.add<assist::visual::NodeEditor>("get_gui", "Get gui node view",
//[] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {


//    return AssistPython::makePy((unsigned) mw->getId());
//})
//;
}

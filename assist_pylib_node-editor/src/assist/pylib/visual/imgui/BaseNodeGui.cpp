#include <assist/visual/NodeEditor.h>
#include <assist/pylib/module/AssistPythonModule.h>
#include <assist/pylib/module/AssistPythonTypes.h>
#include <assist/pylib/AssistPython.h>

namespace assist::pylib::binding {

int bind_ngui = AssistPython::RegisterPyBinding()
.add<assist::visual::BaseNodeGui>("set_position", "Move the node to the given x and y coordinates in the node editor.",
[] (PyObject * self, PyObject * args,PyObject * kwds) -> PyObject * {
    assist::visual::BaseNodeGui * gui = AssistPython::reinterpret_self<assist::visual::BaseNodeGui>(self);

    auto pargs = AssistPython::parseArguments<double,double>(args);
    if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

    std::string cid;
    AssistPython::getFromKwd(cid,"context",kwds);

    gui->setPosition(*pargs->get<0>(),*pargs->get<1>());

    return AssistPython::returnNone();
})
.add<assist::visual::BaseNodeGui>("open_popup", "Open the node's configuration popup, when the node provides one.",
[] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    assist::visual::BaseNodeGui * gui = AssistPython::reinterpret_self<assist::visual::BaseNodeGui>(self);

    gui->doubleClickAction(NULL);

    return AssistPython::returnNone();
})
;
}

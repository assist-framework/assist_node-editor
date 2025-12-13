#include <assist/visual/NodeEditor.h>
#include <assist/pylib/module/AssistPythonModule.h>
#include <assist/pylib/module/AssistPythonTypes.h>
#include <assist/pylib/AssistPython.h>

namespace assist::pylib::binding {

int bind_ngui = AssistPython::RegisterCommand()
.add<assist::visual::BaseNodeGui>("set_position", "Set position in nodeview",
[] (PyObject * self, PyObject * args,PyObject * kwds) -> PyObject * {
    assist::visual::BaseNodeGui * gui = AssistPython::reinterpret_self<assist::visual::BaseNodeGui>(self);

    auto pargs = AssistPython::parseArguments<double,double>(args);
    if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

    std::string cid;
    AssistPython::getFromKwd(cid,"context",kwds);

    gui->setPosition(cid,*pargs->get<0>(),*pargs->get<1>());

    return AssistPython::returnNone();
})
.add<assist::visual::BaseNodeGui>("open_popup", "Set position in nodeview",
[] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    assist::visual::BaseNodeGui * gui = AssistPython::reinterpret_self<assist::visual::BaseNodeGui>(self);

    gui->doubleClickAction(NULL);

    return AssistPython::returnNone();
})
;
}

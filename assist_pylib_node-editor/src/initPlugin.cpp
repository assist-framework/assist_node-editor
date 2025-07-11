#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/NodeView.h>

namespace assist::pylib::imgui {

PyObject * get_nv(PyObject */*self*/, PyObject * args) {
    auto pargs = AssistPython::parseArguments<core::BaseNode*>(args);
    if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

    core::BaseNode* node = *pargs->get<0>();
    if (node == NULL) {
        AssistPython::returnError("Node provided is not correct");
    }

    auto gui = node->internalData().get<visual::BaseNodeGui>();
    if (gui == NULL) AssistPython::returnError("Node gui is not yet created ! cannot return object");

    return AssistPython::makePyPtr(gui.get());
}

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {"get",  get_nv, METH_VARARGS, "Open a gui"},
        {NULL, NULL, 0, NULL}        /* Sentinel */
    };

    static struct PyModuleDef libassist_pylib_imgui_Module = {
        PyModuleDef_HEAD_INIT,
        "pylib_node_editor",   /* name of module */
        NULL, /* module documentation, may be NULL */
        -1,       /* size of per-interpreter state of the module,
                     or -1 if the module keeps state in global variables. */
        module_commands,
        NULL,
        NULL,
        NULL,
        NULL
    };

    return &libassist_pylib_imgui_Module;
}

PyMODINIT_FUNC PyInit_libassist_pylib_node_editor(void) {
    static PyObject* m_assistObject = NULL;
    if (m_assistObject == NULL) m_assistObject = PyModule_Create(getModule());
    return m_assistObject;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AssistPythonModule::make_module_available(PyInit_libassist_pylib_node_editor());
}

}

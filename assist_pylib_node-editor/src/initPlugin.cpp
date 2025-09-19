#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/NodeView.h>

namespace assist::pylib::imgui {

PyObject * get_gui(PyObject */*self*/, PyObject * args) {

    core::BaseNode::SPtr node = NULL;

    auto pargs_name = AssistPython::parseArguments<std::string>(args);
    if (pargs_name->isValid()) {
        std::string name = *pargs_name->get<0>();
        node = core::Context::getRootContext()->getNode(name);
    } else {
        PyErr_Clear();  // ← Très important ici pour effacer l’erreur de parseArguments<std::string>
        auto pargs_ptr = AssistPython::parseArguments<core::BaseNode>(args);
        if (!pargs_ptr->isValid()) return AssistPython::returnError(pargs_ptr->error());

        core::BaseNode * node_ptr = pargs_ptr->get<0>();

        node = core::Context::getRootContext()->getNode(node_ptr);
    }

    if (node == NULL) {
        return AssistPython::returnError("Cannot find the node provided as argument");
    }

    auto gui = visual::NodeEditor::toGui((node).get());

    if (gui == NULL) {
        return AssistPython::returnError("Node gui is not yet created ! cannot return object");
    }

    return AssistPython::makePyPtr(gui.get());
}

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {"get_gui",  get_gui, METH_VARARGS, "Get BaseGui object (object in node view editor)"},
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

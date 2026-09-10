#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/gui/NodeView.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/window/MainWindow.h>

namespace assist::pylib::imgui {

static visual::NodeView* s_viewer = nullptr;

static PyObject* create_viewer(PyObject*, PyObject* args) {
    auto parsed = AssistPython::parseArguments<visual::MainWindow>(args);
    if (!parsed->isValid()) return AssistPython::returnError(parsed->error());
    auto* gui = core::RootContext::getRootContext()->internalData().get_or_create<visual::CustomGuiContainer>();
    s_viewer = dynamic_cast<visual::NodeView*>(gui->createCustomGUI("NodeView"));
    if (!s_viewer) return AssistPython::returnError("Cannot create NodeView");
    s_viewer->setWindowId(parsed->get<0>()->getId());
    return AssistPython::returnNone();
}

static PyObject* fit_all(PyObject*, PyObject*) {
    if (!s_viewer) return AssistPython::returnError("Create a NodeView first");
    s_viewer->fitAll(); return AssistPython::returnNone();
}

static PyObject* select_node(PyObject*, PyObject* args) {
    auto parsed = AssistPython::parseArguments<std::string>(args);
    if (!parsed->isValid()) return AssistPython::returnError(parsed->error());
    if (!s_viewer) return AssistPython::returnError("Create a NodeView first");
    auto* node = core::RootContext::getRootContext()->getNode(*parsed->get<0>());
    s_viewer->selectNode(visual::NodeEditor::toGui(node));
    return AssistPython::returnNone();
}

PyObject * get_gui(PyObject */*self*/, PyObject * args) {

    core::BaseNode * node = NULL;

    auto pargs_name = AssistPython::parseArguments<std::string>(args);
    if (pargs_name->isValid()) {
        std::string name = *pargs_name->get<0>();
        node = core::RootContext::getRootContext()->getNode(name);
    } else {
        PyErr_Clear();  // ← Très important ici pour effacer l’erreur de parseArguments<std::string>
        auto pargs_ptr = AssistPython::parseArguments<core::BaseNode>(args);
        if (!pargs_ptr->isValid()) return AssistPython::returnError(pargs_ptr->error());

        node = pargs_ptr->get<0>();
    }

    if (node == NULL) {
        return AssistPython::returnError("Cannot find a node matching the supplied name or object.");
    }

    auto gui = visual::NodeEditor::toGui(node);

    if (gui == NULL) {
        return AssistPython::returnError("The node exists, but its graphical representation has not been created yet.");
    }

    return AssistPython::makePyPtr(gui);
}

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {"get_gui",  get_gui, METH_VARARGS, "Return the node-editor GUI object for a node name or node object."},
        {"create_viewer", create_viewer, METH_VARARGS, "Attach a node viewer to a window."},
        {"fit_all", fit_all, METH_NOARGS, "Fit the node viewer to its content."},
        {"select_node", select_node, METH_VARARGS, "Select a node by name."},
        {NULL, NULL, 0, NULL}        /* Sentinel */
    };

    static struct PyModuleDef libassist_pylib_imgui_Module = {
        PyModuleDef_HEAD_INIT,
        "pylib_node_editor",   /* name of module */
        "Python access to Assist node-editor GUI objects.",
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

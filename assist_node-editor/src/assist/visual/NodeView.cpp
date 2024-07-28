#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
//#include <assist/visual/ContextInspector.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/ActionMenuNodeFactory.h>

namespace assist::visual {

class MenuWidget : public ActionMenuNodeDrawer {
public:

    bool accept(core::BaseNode::SPtr ) override { return true; }

    BaseWidget::SPtr draw_tree(core::BaseNode::SPtr node) override {
        auto node_gui = node->internalData().get<BaseNodeGui>();
        if (node_gui == NULL) return NULL;

        if (node->internalData().get<BaseWidget>() != NULL) {
            if (ImGui::BeginMenu("Widget")) {
                bool show_gui = node->internalData().has<HideWidget>();
                if (ImGui::Checkbox("Hide Widget",&show_gui)) {
                    if (show_gui) node->internalData().get_or_create<HideWidget>();
                    else node->internalData().clear<HideWidget>();
                }

                ImGui::EndMenu();
            }
        }

        return NULL;
    }
};

int menuwidget=ActionMenuFactory::ActionMenuCreator()
.add_menu_node<MenuWidget>();

int NodeViewINT = CustomGUIFactory::RegisterClass().add<NodeView>("NodeView");

int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>("NodeView");

}

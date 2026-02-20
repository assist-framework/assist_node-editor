#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void NodeTaskGui::drawTreeMenu(NodeView * /*fw*/) {
    auto node = getTask();
    if (!node) return;

    TreeViewFactory::invoke(node);
}

const char * NodeTaskGui::getName() {
    return m_node->getName();
}

void NodeTaskGui::deleteNode() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return;

    core::Context::getRootContext()->delNode(n);
}

void NodeTaskGui::menuAction(NodeView * /*fw*/) {
    auto node = m_node;
    if (!node) return;

    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",node->getName());
        ImGui::Separator();

        std::vector<core::BaseConnectable*> connectable;
        connectable.insert(connectable.end(), node->getLinks().begin(), node->getLinks().end());
        connectable.insert(connectable.end(), node->getDataOuts().begin(), node->getDataOuts().end());

        for (unsigned i=0;i<node->getTasks().size();i++) {
            connectable.insert(connectable.end(),
                               node->getTasks()[i]->getOutputSignals().begin(),
                               node->getTasks()[i]->getOutputSignals().end());
        }
        

        if(ImGui::TreeNodeEx("Pins",ImGuiTreeNodeFlags_DefaultOpen)) {
            for(core::BaseConnectable * link : connectable) {
                auto pin = NodeEditor::toPinGui(link);

                ImGui::PushID(pin);
                // if(pin->is_forced_visible)
                    // ImGui::BeginDisabled();

                bool b = pin->isVisible();
                if (ImGui::Checkbox(link->getName(), &b)) {
                    pin->setVisible(b);
                }

                // if(pin->is_forced_visible) {
                    // ImGui::EndDisabled();
                // }
                ImGui::PopID();
            }

            for(core::BaseLocalTask * task : node->getTasks()) {
                if(ImGui::TreeNode(task->getName())) {
                    for(core::BaseTaskInput* input : task->get_inputs()) {
                        if(core::TaskInput_BaseConnectable* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input)) {
                            auto * pin = NodeEditor::toPinGui<SignalInPin>(connectable);
                            // if(pin->is_forced_visible)
                            //     ImGui::BeginDisabled();

                            ImGui::PushID(connectable);
                            bool b = pin->isVisible();
                            if (ImGui::Checkbox(connectable->getName(), &b)) {
                                pin->setVisible(b);
                            }

                            // if(pin->is_forced_visible) {
                            //     ImGui::EndDisabled();
                            // }
                            ImGui::PopID();
                        }
                    }
                    ImGui::TreePop();
                }
            }
            ImGui::TreePop();
        }

        // if (ImGui::TreeNode("Params")) {
        //     // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        //     //     ImGui::Checkbox()
        //     // }
        //     // ActionMenuFactory::draw_as_tree(m_node.lock());
        //     ImGui::TreePop();
        // }



        ImGui::EndPopup();
    }
    // visual::ActionMenuFactory::draw(m_node);
}

void NodeTaskGui::doubleClickAction(NodeView * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    if (mw) {
        mw->addPopupWidget([this]() {
            if (!core::Context::getRootContext()->getNode(m_node)) return false;
            else visual::TabViewFactory::invoke(m_node);
            return true;
        },m_node->getName());
    }
}

void NodeTaskGui::get_links(std::vector<LinkGui*> & links) {
    auto node = m_node;
    if (!node) return;
    
    for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
        core::BaseDataOut * link = *it;
        
        auto data_link = NodeEditor::toPinGui(link);
        if(!data_link) continue;
        data_link->get_links(links);
    }

    for (auto it=node->getLinks().cbegin();it!=node->getLinks().cend();it++) {
        core::BaseLink * link = *it;
        auto data_link = NodeEditor::toPinGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

    // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
    //     core::BaseSignalIn * link = *it;
    //     SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
    //     data_link->update_links();
    // }




    for (auto it=node->getTasks().cbegin();it!=node->getTasks().cend();it++) {
        auto * link = *it;
        auto data_link = NodeEditor::toPinGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

}

Vec4f NodeTaskGui::getColor(NodeView * fw) {
    //     NodeActionGui * actiongui = gui.AsPointer<NodeActionGui>();
    //     if (!actiongui) return Vec4f(0,0,0,255);

    //     BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
    //     if (!nodegui) return Vec4f(0,0,0,255);

        if (!getTag().empty()) {
            auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
            auto it = node_editor->getTagColors().find(getTag());
            if (it!=node_editor->getTagColors().cend()) return it->second;
        }

    //     if (dynamic_cast<DataNodeGui*>(nodegui)) return m_data_color;
    //     else if (dynamic_cast<NodeTaskGui*>(nodegui))
    return fw->get_task_color();
    //     else if (dynamic_cast<GroupNodeGui*>(nodegui)) return m_group_color;

    // return Vec4f(0,0,0,255);
}

}

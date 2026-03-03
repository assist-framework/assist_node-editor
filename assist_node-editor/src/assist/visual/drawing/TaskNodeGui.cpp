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

const char * NodeTaskGui::getName() const {
    return m_node->getName();
}

void NodeTaskGui::deleteNode() {
    m_node->setContainerContext(NULL);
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
        

        if(ImGui::TreeNodeEx("Params",ImGuiTreeNodeFlags_DefaultOpen)) {
            for(core::BaseParams * p : node->getParams()) {
                auto pin = NodeEditor::toPinGui(p->getConnectable());
                if (!pin) continue;
                ImGui::PushID(p);
                bool b = pin->isVisible();
                if (ImGui::Checkbox(p->getName(), &b)) {
                    pin->setVisible(b);
                }
                ImGui::PopID();
            }
            ImGui::TreePop();
        }

        if(ImGui::TreeNodeEx("Pins",ImGuiTreeNodeFlags_DefaultOpen)) {
            for(core::BaseConnectable * link : connectable) {
                auto pin = NodeEditor::toPinGui(link);
                if (!pin) continue;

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
    auto n_wptr = m_node->getWptr();

    if (mw) {
        mw->addPopupWidget([n_wptr]() {
            auto node = n_wptr.lock();
            if (!node) return false;
            visual::TabViewFactory::invoke(node.get());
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
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return fw->get_task_color();
}

}

#include <assist/core/model/Base.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void NodeTaskGui::drawTreeMenu(BaseNodeViewer * /*fw*/) {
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

void NodeTaskGui::menuAction(BaseNodeViewer * /*fw*/) {
    ImGui::Text("%s",m_node->getName());
    ImGui::Separator();

    std::vector<core::BaseConnectable*> connectables;
    std::map<std::string, NodePinGui*> sorted_pins;

    auto sort_pins = [](std::vector<core::BaseConnectable*> const& connectables, std::map<std::string, NodePinGui*> & sorted_pins) {
        for(auto * link : connectables) {
            auto pin = NodeEditor::toPinGui(link);
            if (!pin) continue;

            auto [_, emplaced] = sorted_pins.try_emplace(link->getName(), pin);
            if(!emplaced)
                std::cerr << "[menuAction] Pin " << link->getName() << " already exists, not added to pin list.\n";
        }
    };

    auto draw_checkboxes = [](std::map<std::string, NodePinGui*> const& pins) {
        for(auto [name, pin] : pins) {
            ImGui::PushID(pin);
            // if(pin->is_forced_visible)
            //     ImGui::BeginDisabled();

            bool b = pin->isVisible();
            if (ImGui::Checkbox(name.c_str(), &b)) 
                pin->setVisible(b);

            // if(pin->is_forced_visible)
                // ImGui::EndDisabled();
            
            ImGui::PopID();
        }
    };
    
    

    // Parameters
    // draw_checkboxes(sorted_pins);
    if(ImGui::TreeNodeEx("Parameters", ImGuiTreeNodeFlags_DefaultOpen)) {
        connectables.clear();
        connectables.insert(connectables.end(), m_node->getConnectableParams().begin(), m_node->getConnectableParams().end());
        sort_pins(connectables, sorted_pins);
        draw_checkboxes(sorted_pins);

        ImGui::TreePop();
    }

    if(ImGui::TreeNodeEx("Pins",ImGuiTreeNodeFlags_DefaultOpen)) {
    // Datas and Links
        connectables.clear();
        connectables.insert(connectables.end(), m_node->getLinks().begin(), m_node->getLinks().end());
        connectables.insert(connectables.end(), m_node->getDataIn().begin(), m_node->getDataIn().end());
        connectables.insert(connectables.end(), m_node->getDataOut().begin(), m_node->getDataOut().end());
        
        sorted_pins.clear();
        sort_pins(connectables, sorted_pins);
        draw_checkboxes(sorted_pins);

    // Tasks
        for(core::BaseLocalTask * task : m_node->getTasks()) {
            if(ImGui::TreeNode(task->getName())) {
                connectables.clear();
                for (auto input : task->get_inputs()) {
                    if(core::TaskInput_BaseConnectable* c = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                        connectables.push_back(c);
                }
                connectables.insert(connectables.end(), task->getOutputSignals().begin(), task->getOutputSignals().end());
                
                sorted_pins.clear();
                sort_pins(connectables, sorted_pins);
                draw_checkboxes(sorted_pins);

                ImGui::TreePop();
            }
        }
        ImGui::TreePop();
    }
}

void NodeTaskGui::doubleClickAction(BaseNodeViewer * /*fw*/) {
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

void NodeTaskGui::get_links(std::unordered_set<LinkGui*> & links) {
    auto node = m_node;
    if (!node) return;
    
    // for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
    //     core::BaseDataOut * link = *it;
        
    //     auto data_link = NodeEditor::toPinGui(link);
    //     if(!data_link) continue;
    //     data_link->get_links(links);
    // }

    for (auto param : m_node->getParams()) {
        auto data_param = NodeEditor::toPinGui(param->toConnectable());
        if(!data_param) continue;
        data_param->get_links(links);
    }

    for (auto link : node->getLinks()) {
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

Vec4f NodeTaskGui::getColor(BaseNodeViewer * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return fw->get_task_color();
}

}

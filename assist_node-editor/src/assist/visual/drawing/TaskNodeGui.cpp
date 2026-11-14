#include <assist/core/model/Base.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/inspector/InspectorTabs.h>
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

    std::vector<core::BaseConnectable*> connectable;
    // Assist Iterable<T> dereferences to T*, but its declared iterator
    // value_type is not a pointer. STL range-insert rejects it on libc++.
    for (auto* link : m_node->getLinks()) connectable.push_back(link);
    for (auto* data : m_node->getDataIn()) connectable.push_back(data);
    for (auto* data : m_node->getDataOut()) connectable.push_back(data);

    for (unsigned i=0;i<m_node->getTasks().size();i++) {
        for (auto c : m_node->getTasks()[i]->getOutputSignals()) {
            connectable.push_back(c);
        }
    }


    if(ImGui::TreeNodeEx("Parameters", ImGuiTreeNodeFlags_DefaultOpen)) {
        for(core::BaseParams * p : m_node->getParams()) {
            auto pin = NodeEditor::toPinGui(p->toConnectable());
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

        for(core::BaseLocalTask * task : m_node->getTasks()) {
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
}

void NodeTaskGui::doubleClickAction(BaseNodeViewer * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    auto n_wptr = m_node->getWptr();

    if (mw) {
        mw->addPopupWidget([n_wptr]() {
            auto node = n_wptr.lock();
            if (!node) return false;
            visual::draw_inspector_tabs({node.get(), "node-editor", NodeEditor::toGui(node.get()), {}, {}, {}, {}});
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

    return categoryColor(m_node, typeid(core::TaskNode), fw->get_task_color());
}

}

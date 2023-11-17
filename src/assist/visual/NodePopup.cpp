#include <assist/visual/NodePopup.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

#define HOVER_TIME 1000

class NodeView;

NodePopup::NodePopup(NodeView *) {}

void MenuNodePopup::draw() {
    if (m_selected_element)
        m_selected_element->clear();

    ImGui::BeginTabBar("##TABBAR");
    MenuNodeFactory::draw_as_tabs(getNode(),this);
    ImGui::EndTabBar();

    if (m_selected_element && m_selected_element->need_redraw()) {
        m_selected_element->draw(ImGui::GetContentRegionAvail().x,
                                 ImGui::GetContentRegionAvail().y);
    } else {
        m_selected_element = NULL;
    }
}

void NodePopup::draw(NodeView *) {
    showPopup();
    mouseDoubleClick();

    if (ed::GetHoveredPin()) showPinInsights();
    else showTaskInsights();
}

void NodePopup::showPopup() {
    std::vector<unsigned> toErase;

    for (unsigned it=0;it<m_popup.size();it++) {
        auto n = m_popup[it]->getNode().lock();
        if (n==NULL) {
            toErase.push_back(it);
            continue;
        }

        bool open = true;
        if (ImGui::Begin(n->getName().c_str(), &open)) {
            m_popup[it]->draw();
        }
        ImGui::End();

        if (!open) toErase.push_back(it);
    }

    for (int i=toErase.size()-1;i>=0;i--) m_popup.erase(m_popup.begin()+toErase[i]);
}

void NodePopup::mouseDoubleClick() {
    if(ed::GetDoubleClickedNode()) {
        BaseNodeGui * nodegui = ed::GetDoubleClickedNode().AsPointer<BaseNodeGui>();
        core::BaseNode::WPtr obj = nodegui->getNode();

        for (unsigned i=0;i<m_popup.size();i++) {
            if (m_popup[i]->getNode().lock() == obj.lock()) return;
        }

        m_popup.push_back(MenuNodePopup::SPtr(new MenuNodePopup(obj)));
//        auto o = obj.lock();
//        if (! o) return;

//        if(std::dynamic_pointer_cast<core::TaskNode>(o)) {
//            m_popup[nodegui] = [this,nodegui]()
//            {
//                auto o = nodegui->getNode().lock();
//                if (! o) {
//                    m_popup.erase(nodegui);
//                    return;
//                }
//                core::TaskNode::SPtr taskNode = std::dynamic_pointer_cast<core::TaskNode>(o);

//                bool draw = true;
//                if (ImGui::Begin(o->getName().c_str(), &draw))
//                {
//                    ImGui::BeginTabBar(o->getName().c_str());
//                    if (ImGui::BeginTabItem("Prametrize"))
//                    {
//                        visual::parametrize(o);
//                        ImGui::EndTabItem();
//                    }
//                    if (ImGui::BeginTabItem("InternalTasks"))
//                    {
//                        WidgetSplitInternalTasks internalTask(taskNode);
//                        internalTask.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
//                        ImGui::EndTabItem();
//                    }
//                    if (ImGui::BeginTabItem("Infos"))
//                    {
//                        WidgetSplitInfos info(taskNode,&(taskNode->getInternalStream()));
//                        info.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
//                        ImGui::EndTabItem();
//                    }
//                    ImGui::EndTabBar();
//                }
//                ImGui::End();

//                if (!draw) {
//                    m_popup.erase(nodegui);
//                }
//            };
//        } else if(std::dynamic_pointer_cast<core::BaseDataNode>(o)) {
//            m_popup[nodegui] = [this,nodegui](){
//                auto o = nodegui->getNode().lock();
//                if (! o) {
//                    m_popup.erase(nodegui);
//                    return;
//                }

//                bool draw = true;
//                if (ImGui::Begin(o->getName().c_str(), &draw))
//                {
//                    ImGui::BeginTabBar(o->getName().c_str());
//                    if (ImGui::BeginTabItem("Prametrize"))
//                    {
//                        visual::parametrize(o);
//                    }
//                    ImGui::EndTabBar();
//                }

//                ImGui::End();

//                if (!draw) {
//                    m_popup.erase(nodegui);
//                }
//            };
//        }
    }

}

void NodePopup::showTaskInsights() {
    BaseNodeGui * node = ed::GetHoveredNode().AsPointer<BaseNodeGui>();
    if (m_hoover == NULL) {
        m_beginHooverTime = std::chrono::system_clock::now();
        m_hoover = node;
        return;
    } else if(node != m_hoover) {
        m_beginHooverTime = std::chrono::system_clock::now();
        m_hoover = node;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
//        if (task->getInputsMap().empty() && task->getRequirementsMap().empty() && task->getExecMap().empty()) return;

        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(node->getNode().lock()->getTypeInfo()) << std::endl;

        core::TaskNode::SPtr task = std::dynamic_pointer_cast<core::TaskNode>(node->getNode().lock());
        if (task) {

            if (task->getRequirementsMap().size()) {
                msg << "Requirement on :" << std::endl;
                for (auto it : task->getRequirementsMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto req: it.second) {
                        msg << " *" << req->getClassName() << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (task->getInputsMap().size()) {
                msg << "Input on :" << std::endl;
                for (auto it: task->getInputsMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        msg << " *" << in->getClassName() << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (task->getExecMap().size()) {
                msg << "Exec on :" << std::endl;
                for (auto it: task->getExecMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        for (auto t : in.second) {
                            msg << " *" << t->getName() << std::endl;
                        }
                    }
                }
    //            msg << std::endl;
            }
        }

        ImVec2 initCursor = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImGui::GetMousePos());
        ImVec2 currCursor = ImGui::GetCursorPos();

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(122, 86, 153), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );

        ImGui::SetCursorPos(initCursor);
    }
}

void NodePopup::showPinInsights() {
    GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();

    if (m_hoover == NULL) {
        m_beginHooverTime = std::chrono::system_clock::now();
        m_hoover = pin;
        return;
    } else if(pin != m_hoover) {
        m_beginHooverTime = std::chrono::system_clock::now();
        m_hoover = pin;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
        Connectable * c = pin->getOwner();
        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(c->getTypeInfo()) << std::endl;

        core::BaseDataContainer::SPtr data = pin->getOwner()->getDataContainer().lock();
        if (data && ! pin->type()) {
            if (data->getRequirementsMap().size()) {
                msg << "Requirement on :" << std::endl;
                for (auto it : data->getRequirementsMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto req: it.second) {
                        msg << " *" << req->getClassName() << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (data->getInputsMap().size()) {
                msg << "Input on :" << std::endl;
                for (auto it: data->getInputsMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        msg << " *" << in->getClassName() << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (data->getExecMap().size()) {
                msg << "Exec on :" << std::endl;
                for (auto it: data->getExecMap()) {
                    msg << "-" << core::helper::NameDecoder::decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        for (auto t : in.second) {
                            msg << " *" << t->getName() << std::endl;
                        }
                    }
                }
//                msg << std::endl;
            }
        }

        ImVec2 initCursor = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImGui::GetMousePos());
        ImVec2 currCursor = ImGui::GetCursorPos();

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(80, 106, 133), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );

        ImGui::SetCursorPos(initCursor);
    }
}

}

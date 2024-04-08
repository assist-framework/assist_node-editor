#include <assist/visual/NodeInsight.h>
#include <assist/visual/NodeView.h>
#include <assist/core/model/internaldata/InternalDataHelp.h>

namespace assist::visual {

#define HOVER_TIME 1000

class NodeView;

NodeInsight::NodeInsight(NodeView *) {}

void NodeInsight::draw(NodeView *) {
    if (ed::GetHoveredPin()) showPinInsights();
    else showTaskInsights();
}



//void NodePopup::mouseDoubleClick() {
//    if(ed::GetDoubleClickedNode()) {
//        BaseNodeGui * nodegui = ed::GetDoubleClickedNode().AsPointer<BaseNodeGui>();
//        core::BaseNode::WPtr obj = nodegui->getNode();

//        for (unsigned i=0;i<m_popup.size();i++) {
//            if (m_popup[i]->getNode().lock() == obj.lock()) return;
//        }

//        m_popup.push_back(MenuNodePopup::SPtr(new MenuNodePopup(obj)));
////        auto o = obj.lock();
////        if (! o) return;

////        if(std::dynamic_pointer_cast<core::TaskNode>(o)) {
////            m_popup[nodegui] = [this,nodegui]()
////            {
////                auto o = nodegui->getNode().lock();
////                if (! o) {
////                    m_popup.erase(nodegui);
////                    return;
////                }
////                core::TaskNode::SPtr taskNode = std::dynamic_pointer_cast<core::TaskNode>(o);

////                bool draw = true;
////                if (ImGui::Begin(o->getName().c_str(), &draw))
////                {
////                    ImGui::BeginTabBar(o->getName().c_str());
////                    if (ImGui::BeginTabItem("Prametrize"))
////                    {
////                        visual::parametrize(o);
////                        ImGui::EndTabItem();
////                    }
////                    if (ImGui::BeginTabItem("InternalTasks"))
////                    {
////                        WidgetSplitInternalTasks internalTask(taskNode);
////                        internalTask.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
////                        ImGui::EndTabItem();
////                    }
////                    if (ImGui::BeginTabItem("Infos"))
////                    {
////                        WidgetSplitInfos info(taskNode,&(taskNode->getInternalStream()));
////                        info.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
////                        ImGui::EndTabItem();
////                    }
////                    ImGui::EndTabBar();
////                }
////                ImGui::End();

////                if (!draw) {
////                    m_popup.erase(nodegui);
////                }
////            };
////        } else if(std::dynamic_pointer_cast<core::BaseDataNode>(o)) {
////            m_popup[nodegui] = [this,nodegui](){
////                auto o = nodegui->getNode().lock();
////                if (! o) {
////                    m_popup.erase(nodegui);
////                    return;
////                }

////                bool draw = true;
////                if (ImGui::Begin(o->getName().c_str(), &draw))
////                {
////                    ImGui::BeginTabBar(o->getName().c_str());
////                    if (ImGui::BeginTabItem("Prametrize"))
////                    {
////                        visual::parametrize(o);
////                    }
////                    ImGui::EndTabBar();
////                }

////                ImGui::End();

////                if (!draw) {
////                    m_popup.erase(nodegui);
////                }
////            };
////        }
//    }

//}

void NodeInsight::showTaskInsights() {
    NodeActionGui * actiongui = ed::GetHoveredNode().AsPointer<NodeActionGui>();
    if (!actiongui) return;
    BaseNodeGui * object = dynamic_cast<BaseNodeGui*>(actiongui);
    if (!object) return;

    if (NodeTaskGui * task_gui = dynamic_cast<NodeTaskGui*>(object)) {
        if (task_gui->getHoveredTask()) {
            if (task_gui->getHoveredTask() != m_hoover) {
                m_beginHooverTime = std::chrono::system_clock::now();
                m_hoover = task_gui->getHoveredTask();
                return;
            }

            showlocalTaskInsights(task_gui->getHoveredTask());
        } else {
            core::TaskNode::SPtr task = std::dynamic_pointer_cast<core::TaskNode>(task_gui->getNode().lock());
            if (task == NULL) return;

            if (task.get() != m_hoover) {
                m_beginHooverTime = std::chrono::system_clock::now();
                m_hoover = task.get();
                return;
            }

            showTaskNodeInsights(task.get());
        }
    } else if (DataNodeGui * node_gui = dynamic_cast<DataNodeGui*>(object)) {
        auto n = node_gui->getNode().lock();
        if (n == NULL) return;

        if (n.get() != m_hoover) {
            m_beginHooverTime = std::chrono::system_clock::now();
            m_hoover = n.get();
            return;
        }

        showDataNodeInsights(n.get());
    }
}

inline void fill_signal_message(std::stringstream & msg, core::BaseSignalOut * sig) {
    msg << sig->getName() << std::endl;

    if (sig->getRequirements().size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: sig->getRequirements()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getInputs().size()) {
        msg << "\t-Notify Inputs on :" << std::endl;
        for (auto req: sig->getInputs()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getExecMap().size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto in: sig->getExecMap()) {
            for (auto t : in.second) {
                msg << "\t  *" << t->getName() << std::endl;
            }
        }
    }
    msg << std::endl;
}

void NodeInsight::showlocalTaskInsights(core::LocalTask * task) {
    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
        std::stringstream msg;
        msg << task->getName() << std::endl;
        msg << "Nb exec : " << task->getNumberOfExecution() << std::endl;
        msg << "****************************" << std::endl;

        for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
            fill_signal_message(msg,(*it).get());
        }

        ImVec2 initCursor = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImGui::GetMousePos());
        ImVec2 currCursor = ImGui::GetCursorPos();

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(122, 86, 86), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );

        ImGui::SetCursorPos(initCursor);
    }
}


void NodeInsight::showDataNodeInsights(core::BaseNode * node) {
    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(node->getTypeInfo()) << std::endl;

        auto help = node->internalData().get_from_xml<core::InternalDataHelp>();
        if (help) {
            msg << "-----------NOTE-----------" << std::endl;
            msg << help->d_help.getValue() << std::endl;
        }

        msg << "****************************" << std::endl;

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

void NodeInsight::showTaskNodeInsights(core::TaskNode * task) {
    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << std::endl;

        auto help = task->internalData().get_from_xml<core::InternalDataHelp>();
        if (help) {
            msg << "-----------NOTE-----------" << std::endl;
            msg << help->d_help.getValue() << std::endl;
        }

        msg << "****************************" << std::endl;

        for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
            fill_signal_message(msg,(*it).get());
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

void NodeInsight::showPinInsights() {
    GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();

    if(pin != m_hoover) {
        m_beginHooverTime = std::chrono::system_clock::now();
        m_hoover = pin;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginHooverTime).count() > HOVER_TIME)
    {
        Connectable * c = pin->getOwner();
        std::stringstream msg;

        core::BaseConnectable::SPtr data = pin->getOwner()->getBaseConnectable(pin->type()).lock();

        msg << core::helper::NameDecoder::decodeFullClassName(c->getTypeInfo());
        if (auto d = std::dynamic_pointer_cast<core::BaseDataContainer>(data))
            msg << "(" << d->getNumberOfModification() << ")" << std::endl;
        else msg << std::endl;

        msg << "****************************" << std::endl;

        if (! data->getHelp().empty()) {
            msg << data->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

//            msg << d->getValueString();
//            msg << "****************************" << std::endl;
//        } else if (auto l = std::dynamic_pointer_cast<core::BaseDataLink>(data)) {
//            if (l->isConnected()) {
//                msg << l->getLinked()->getValueString();
//                msg << "****************************" << std::endl;
//            }
//        }

        if (auto sig = std::dynamic_pointer_cast<core::SignalHandler>(data)) {
            for (auto it = sig->getOutputSignals().cbegin();it!=sig->getOutputSignals().cend();it++) {
                fill_signal_message(msg,(*it).get());
            }
        } else if (auto sig = std::dynamic_pointer_cast<core::BaseSignalOut>(data)) {
            fill_signal_message(msg,sig.get());
        }

//        auto help = data->internalData().get_from_xml<core::InternalDataHelp>().lock();
//        if (help) {
//            msg << "-----------NOTE-----------" << std::endl;
//            msg << help->d_help.getValue() << std::endl;
//        }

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

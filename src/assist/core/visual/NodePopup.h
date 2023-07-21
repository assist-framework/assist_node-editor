#pragma once

#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>

namespace assist::visual {

class NodePopup {
public:

    void draw() {
        showPopup();
        mouseDoubleClick();

        if (ed::GetHoveredPin()) showPinInsights();
        else showTaskInsights();
    }

    void showPopup() {
        std::map<void*,std::function<void()> > popup = m_popup;
        for (auto it=popup.cbegin();it!=popup.cend();it++) {
            it->second();
        }
    }

    void mouseDoubleClick() {
        if(ed::GetDoubleClickedNode()) {
            BaseNodeGui * nodegui = ed::GetDoubleClickedNode().AsPointer<BaseNodeGui>();
            core::BaseNode::WPtr obj = nodegui->getNode();
            auto o = obj.lock();
            if (! o) return;

            if(std::dynamic_pointer_cast<core::TaskNode>(o)) {
                m_popup[nodegui] = [this,nodegui]()
                {
                    auto o = nodegui->getNode().lock();
                    if (! o) {
                        m_popup.erase(nodegui);
                        return;
                    }
                    core::TaskNode::SPtr taskNode = std::dynamic_pointer_cast<core::TaskNode>(o);

                    bool draw = true;
                    if (ImGui::Begin(o->getName().c_str(), &draw))
                    {
                        ImGui::BeginTabBar(o->getName().c_str());
                        if (ImGui::BeginTabItem("Prametrize"))
                        {
                            visual::parametrize(o);
                            ImGui::EndTabItem();
                        }
                        if (ImGui::BeginTabItem("InternalTasks"))
                        {
                            WidgetSplitInternalTasks internalTask(taskNode);
                            internalTask.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
                            ImGui::EndTabItem();
                        }
                        if (ImGui::BeginTabItem("Infos"))
                        {
                            WidgetSplitInfos info(&(taskNode->getInternalStream()));
                            info.draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
                            ImGui::EndTabItem();
                        }
                        ImGui::EndTabBar();
                    }
                    ImGui::End();

                    if (!draw) {
                        m_popup.erase(nodegui);
                    }
                };
            } else if(std::dynamic_pointer_cast<core::BaseDataNode>(o)) {
                m_popup[nodegui] = [this,nodegui](){
                    auto o = nodegui->getNode().lock();
                    if (! o) {
                        m_popup.erase(nodegui);
                        return;
                    }

                    bool draw = true;
                    if (ImGui::Begin(o->getName().c_str(), &draw))
                    {
                        ImGui::BeginTabBar(o->getName().c_str());
                        if (ImGui::BeginTabItem("Prametrize"))
                        {
                            visual::parametrize(o);
                        }
                        ImGui::EndTabBar();
                    }

                    ImGui::End();

                    if (!draw) {
                        m_popup.erase(nodegui);
                    }
                };
            }
        }
        /* //POPUP ON PINS
        else if (ed::GetDoubleClickedPin()) {
            GuiPinData * pin = ed::GetDoubleClickedPin().AsPointer<GuiPinData>();
            if(pin == NULL) return;

            m_popup[pin] = [this,pin](){
                core::BaseDataContainer::SPtr data = pin->getOwner()->getData().lock();
                if (! data) {
                    m_popup.erase(pin);
                    return;
                }

                bool draw = true;
                if (ImGui::Begin(data->getName().c_str(), &draw))
                {
                    std::stringstream msg;
                    msg << "Callback on :" << std::endl;
                    for (auto execmap: data->getTasks()) {
                        msg << "=" << core::helper::NameDecoder::decodeClassName(execmap.first.type) << "=" << std::endl;
                        for (auto link: execmap.second) {
                            for (auto task: link.second) {
                                msg << "   -" << link.first->getName() << "=>" << task->getName() << std::endl;
                            }
                        }
                    }
                    ImGui::Text("%s",msg.str().c_str());
                }

                ImGui::End();

                if (!draw) {
                    m_popup.erase(pin);
                }
            };
        }*/
    }

    /// Extract the class name (removing namespaces and templates)
    std::string decodeFullClassName(const std::type_info& t) {
        std::string full_name = core::helper::NameDecoder::decodeFullName(t);
        std::string class_name = full_name;
        std::string template_name = "";


        size_t ntemplate = class_name.find_first_of('<');
        if (ntemplate!=std::string::npos) {
            template_name = class_name.substr(ntemplate,class_name.size()-1);
            size_t npos = template_name.find_last_of(':');
            if (npos!=std::string::npos) {
                template_name = template_name.substr(npos+1,template_name.size());
            }

            class_name = class_name.substr(0,ntemplate);
        }

        size_t npos = class_name.find_last_of(':');
        if (npos!=std::string::npos) {
            class_name = class_name.substr(npos+1,full_name.size());
        }

        if (template_name.empty()) {
            return class_name;
        } else {
            return class_name + "<" + template_name + ">";
        }
    }


    void showTaskInsights() {
        BaseNodeGui * node = ed::GetHoveredNode().AsPointer<BaseNodeGui>();
        if(node == NULL) {
            m_beginNodeHoover = std::chrono::system_clock::now();
            return;
        }

        core::TaskNode::SPtr task = std::dynamic_pointer_cast<core::TaskNode>(node->getNode().lock());

        if(task == NULL) {
            m_beginNodeHoover = std::chrono::system_clock::now();
            return;
        }

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginNodeHoover).count() > 500)
        {
            if (task->getInputsMap().empty() && task->getRequirementsMap().empty() && task->getExecMap().empty()) return;

            std::stringstream msg;
            if (task->getRequirementsMap().size()) {
                msg << "Requirement on :" << std::endl;
                for (auto it : task->getRequirementsMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto req: it.second) {
                        msg << " *" << decodeFullClassName(typeid(*req)) << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (task->getInputsMap().size()) {
                msg << "Input on :" << std::endl;
                for (auto it: task->getInputsMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        msg << " *" << decodeFullClassName(typeid(*in)) << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (task->getExecMap().size()) {
                msg << "Exec on :" << std::endl;
                for (auto it: task->getExecMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        for (auto t : in.second) {
                            msg << " *" << decodeFullClassName(typeid(*t)) << std::endl;
                        }
                    }
                }
                msg << std::endl;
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

    void showPinInsights() {
        GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();

        if(pin == NULL) {
            m_beginPinHoover = std::chrono::system_clock::now();
            return;
        }

        if (pin->type()) return;

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - m_beginPinHoover).count() > 500)
        {
            core::BaseDataContainer::SPtr data = pin->getOwner()->getData().lock();
            if (! data) return;
            if (data->getInputsMap().empty() && data->getRequirementsMap().empty() && data->getExecMap().empty()) return;

            std::stringstream msg;
            if (data->getRequirementsMap().size()) {
                msg << "Requirement on :" << std::endl;
                for (auto it : data->getRequirementsMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto req: it.second) {
                        msg << " *" << decodeFullClassName(typeid(*req)) << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (data->getInputsMap().size()) {
                msg << "Input on :" << std::endl;
                for (auto it: data->getInputsMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        msg << " *" << decodeFullClassName(typeid(*in)) << std::endl;
                    }
                }
                msg << std::endl;
            }

            if (data->getExecMap().size()) {
                msg << "Exec on :" << std::endl;
                for (auto it: data->getExecMap()) {
                    msg << "-" << decodeFullClassName(it.first.type) << std::endl;
                    for (auto in: it.second) {
                        for (auto t : in.second) {
                            msg << " *" << t->getName() << std::endl;
                        }
                    }
                }
                msg << std::endl;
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

private:
    std::map<void* ,std::function<void()> > m_popup;
    std::chrono::system_clock::time_point m_beginPinHoover;
    std::chrono::system_clock::time_point m_beginNodeHoover;
};

}

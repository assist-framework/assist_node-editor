#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

class WidgetNodeConfig : public visual::BaseWidget {
public:
    typedef std::shared_ptr<BaseWidget> SPtr;

    WidgetNodeConfig(core::BaseNode::WPtr n)
    : m_node(n) {}

    bool isValid() { return m_node.lock() != NULL; }

    void draw(float , float ) {
        auto node = m_node.lock();
        if (node==NULL) return;

        ImGui::PushID(node.get());

        if (core::TaskNode::SPtr task = std::dynamic_pointer_cast<core::TaskNode>(node)) draw_task(task);
        else if (core::BaseDataNode::SPtr data = std::dynamic_pointer_cast<core::BaseDataNode>(node)) draw_data(data);
        else if (core::GroupNode::SPtr group = std::dynamic_pointer_cast<core::GroupNode>(node)) draw_group(group);

        ImGui::PopID();
    }

private:
    core::BaseNode::WPtr m_node;

    void drawParam(core::BaseNode::SPtr node, core::BaseParameter::SPtr params) {
        ImGuiID id = (size_t) params.get();
    //    ImGui::PushID(params.get());
        ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);
    //    if (ImGui::TreeNodeEx("",ImGuiTreeNodeFlags_DefaultOpen)) {
    //    bool save = params->hasFlag(core::BaseConnectable::NO_SAVE);
    //    if (ImGui::Checkbox("##SAVE",&save)) {
    //        if (save) params->addFlag(core::BaseConnectable::NO_SAVE);
    //        else params->delFlag(core::BaseConnectable::NO_SAVE);
    //    }
    //    ImGui::SameLine();

        bool show_widget = false;

        if (ImGui::TreeNodeEx("",0)) {
            show_widget = true;
        }

        ImGui::SameLine();
    //                    ImGui::SetCursorPosX(x);
        bool isInput = params->internalData().has<ParamExportIn>();
        bool isOutput = params->internalData().has<ParamExportOut>();

        if (isInput) {
            if (ImGui::ArrowButton("##INPUT",ImGuiDir_Left))
                params->internalData().clear<ParamExportIn>();
        } else {
            if (ImGui::ArrowButton("##INPUT",ImGuiDir_None))
                params->internalData().get_or_create<ParamExportIn>();
        }
    //        if (ImGui::Checkbox("{##INPUT}",&isInput)) {
    //            if (isInput) params->internalData().get_or_create<ParamExportIn>();
    //            else params->internalData().clear<ParamExportIn>();
    //        }

        ImGui::SameLine();

        if (params->hasFlag(core::BaseParameter::NO_SAVE)) {
            if (params->hasFlag(core::BaseParameter::SAVE_XML))
                ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(255,255,0,255)) ;
            else
                ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(255,0,0,255)) ;
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0,255,0,255)) ;
        }

        if (ImGui::Button(params->getName().c_str())) {
            // if (params->hasFlag(core::BaseParameter::NO_SAVE)) {
            //     if (params->hasFlag(core::BaseParameter::SAVE_XML)) {
            //         params->delFlag(core::BaseParameter::NO_SAVE);
            //         params->delFlag(core::BaseParameter::SAVE_XML);
            //     } else {
            //         params->addFlag(core::BaseParameter::SAVE_XML);
            //     }
            // } else {
            //     params->delFlag(core::BaseParameter::SAVE_XML);
            //     params->addFlag(core::BaseParameter::NO_SAVE);
            // }
            BaseWidget::SPtr widget = WidgetFactory::getFactory()->create(params);
            if (widget) {
                auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
                backend->getActiveWindow()->addPopupWidget(widget,node->getName() + ":" + params->getName());
            }

        }
    //    ImGui::Text("%s",params->getName().c_str());

        ImGui::PopStyleColor() ;

        ImGui::SameLine();
        if (isOutput) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right))
                params->internalData().clear<ParamExportOut>();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_None))
                params->internalData().get_or_create<ParamExportOut>();
        }

        // ImGui::SameLine();
        // if (ImGui::Button("[]")) {
        //     BaseWidget::SPtr widget = WidgetFactory::getFactory()->create(params);
        //     if (widget) {
        //         auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
        //         backend->getActiveWindow()->addPopupWidget(widget,node->getName() + ":" + params->getName());
        //     }
        // }

        ImGui::Separator();

        if (show_widget) {
            BaseWidget::SPtr widget = params->internalData().get<BaseWidget>();
            if (widget != NULL) {
                widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);
            } else {
                BaseWidget::SPtr widget = WidgetFactory::getFactory()->create(params);
                if (widget) {
                    params->internalData().set<BaseWidget>(widget);
                    widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);
                }
            }

            ImGui::TreePop();
        }

        ImGui::EndChild();
    //    ImGui::PopID();
    }

    template<class T>
    void draw_input(std::shared_ptr<T> link) {
    //    ImGui::PushID(link.get());
        ImGuiID id = (size_t) link.get();
        ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);

    //    if (ImGui::TreeNodeEx(link->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {

            bool isInput = link->internalData().template has<LinkHideIn>();

            if (isInput) {
                if (ImGui::ArrowButton("##INPUT",ImGuiDir_None))
                    link->internalData().template clear<LinkHideIn>();
            } else {
                if (ImGui::ArrowButton("##INPUT",ImGuiDir_Left))
                    link->internalData().template get_or_create<LinkHideIn>();
            }

            ImGui::SameLine();
            ImGui::Text("%s",link->getName().c_str());

    //        if (ImGui::Checkbox("##INPUT",&isInput)) {
    //            if (isInput) link->internalData().template get_or_create<ParamExportIn>();
    //            else link->internalData().template clear<ParamExportIn>();
    //        }
    //        ImGui::TreePop();
    //    }
        ImGui::EndChild();
    //    ImGui::PopID();
    }

    template<class T>
    void draw_output(std::shared_ptr<T> link) {
    //    ImGui::PushID(link.get());
        ImGuiID id = (size_t) link.get();
        ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);
    //    if (ImGui::TreeNodeEx(link->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("%s",link->getName().c_str());
            ImGui::SameLine();
            bool isOutput = link->internalData().template has<LinkHideOut>();

            ImGui::SameLine();
            if (isOutput) {
                if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_None))
                    link->internalData().template clear<LinkHideOut>();
            } else {
                if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right))
                    link->internalData().template get_or_create<LinkHideOut>();
            }

    //        if (ImGui::Checkbox("##OUTPUT",&isOutput)) {
    //            if (isOutput) link->internalData().template get_or_create<ParamExportOut>();
    //            else link->internalData().template clear<ParamExportOut>();
    //        }
    //        ImGui::TreePop();
    //    }

        ImGui::EndChild();
    //    ImGui::PopID();
    }

    template<class T>
    void draw_inoutput(std::shared_ptr<T> link) {
    //    ImGui::PushID(link.get());

        ImGuiID id = (size_t) link.get();
        ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);



        bool isInput = link->internalData().template has<LinkHideIn>();
        bool isOutput = link->internalData().template has<LinkHideOut>();

    //    if (ImGui::Checkbox("##INPUT",&isInput)) {
    //        if (isInput) link->internalData().template get_or_create<ParamExportIn>();
    //        else link->internalData().template clear<ParamExportIn>();
    //    }

        if (isInput) {
            if (ImGui::ArrowButton("##INPUT",ImGuiDir_None))
                link->internalData().template clear<LinkHideIn>();
        } else {
            if (ImGui::ArrowButton("##INPUT",ImGuiDir_Left))
                link->internalData().template get_or_create<LinkHideIn>();
        }

        ImGui::SameLine();

        ImGui::Text("%s",link->getName().c_str());

        ImGui::SameLine();
    //    if (ImGui::Checkbox("##OUTPUT",&isOutput)) {
    //        if (isOutput) link->internalData().template get_or_create<ParamExportOut>();
    //        else link->internalData().template clear<ParamExportOut>();
    //    }

        if (isOutput) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_None))
                link->internalData().template clear<LinkHideOut>();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right))
                link->internalData().template get_or_create<LinkHideOut>();
        }

        ImGui::EndChild();
    //    ImGui::PopID();
    }

    void draw_task(core::TaskNode::SPtr task) {
        for (auto it=task->getParams().cbegin();it!=task->getParams().cend();it++) {
            drawParam(task,*it);
        }

        if (ImGui::TreeNode("Links")) {
            for (auto it=task->getInputLinks().cbegin();it!=task->getInputLinks().cend();it++) {
                draw_input(*it);
            }

            for (auto it=task->getOutputLinks().cbegin();it!=task->getOutputLinks().cend();it++) {
                draw_output(*it);
            }

            for (auto it=task->getInOutputLinks().cbegin();it!=task->getInOutputLinks().cend();it++) {
                draw_inoutput(*it);
            }

            for (auto it=task->getDataListInput().cbegin();it!=task->getDataListInput().cend();it++) {
                draw_input(*it);
            }

    //        for (auto it=task->getInputSignals().cbegin();it!=task->getInputSignals().cend();it++) {
    //            draw_input(*it);
    //        }

    //        for (auto it=task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
    //            draw_output(*it);
    //        }

            ImGui::TreePop();
        }
    }

    void draw_data(core::BaseDataNode::SPtr data) {
        ImGui::PushID(data.get());
        ImGui::BeginChild("##DataChild",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border);
        ImGui::Text("Value");

        ImGui::SameLine();
        bool save = data->hasFlag(core::BaseConnectable::NO_SAVE);
        if (ImGui::Checkbox("##SAVE",&save)) {
            if (save) data->addFlag(core::BaseConnectable::NO_SAVE);
            else data->delFlag(core::BaseConnectable::NO_SAVE);
        }

        ImGui::SameLine();
        if (ImGui::Button("[]")) {
            BaseWidget::SPtr widget = WidgetFactory::getFactory()->create(data);
            if (widget) {
                auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
                backend->getActiveWindow()->addPopupWidget(widget,data->getName() + ":value");
            }
        }


        BaseWidget::SPtr widget = data->internalData().get<BaseWidget>();
        if (widget == NULL) {
            widget = WidgetFactory::getFactory()->create(data);
            if (widget) {
                data->internalData().set<BaseWidget>(widget);
                widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);
            }
        } else {
            widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);
        }

        ImGui::EndChild();
        ImGui::PopID();

        for (auto it=data->getParams().cbegin();it!=data->getParams().cend();it++) {
            drawParam(data,*it);
        }
    }

    void draw_group(core::GroupNode::SPtr group) {
        for (auto it=group->getParams().cbegin();it!=group->getParams().cend();it++) {
            drawParam(group,*it);
        }
    }

};

}

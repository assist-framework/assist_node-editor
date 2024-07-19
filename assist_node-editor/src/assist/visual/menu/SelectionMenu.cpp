#include <assist/visual/menu/SelectionMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

void SelectionMenu::draw(NodeView * /*view*/) {


    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

//    if (nodeCount==0)
//        memset(m_filter,0,256);

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing(); ImGui::SameLine();
    ImGui::TextUnformatted("Selection");

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        NodeActionGui * actiongui = (*it).AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        auto *nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) continue;

//        auto node = nodegui->getNode().lock();
//        if (!node) continue;

//        if (! nodegui->isInContext(view->getContextId())) continue;

//        if (!filter.empty()) {
//            auto match = to_lower(node->getName()).find(filter);
//            if (match == std::string::npos) continue;
//        }

//        ImGui::Separator();
        ImGui::PushID(nodegui);

        if (ImGui::TreeNodeEx(nodegui->getNode().lock()->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {


            if (NodeTaskGui * task = dynamic_cast<NodeTaskGui*>(nodegui)) draw_task(task);
            else if (DataNodeGui * data = dynamic_cast<DataNodeGui*>(nodegui)) draw_data(data);
            else if (GroupNodeGui * data = dynamic_cast<GroupNodeGui*>(nodegui)) draw_group(data);




            ImGui::TreePop();
        }
        ImGui::PopID();
    }
}

void SelectionMenu::drawParam(core::BaseParameter::SPtr params) {
    ImGuiID id = (size_t) params.get();
//    ImGui::PushID(params.get());
    ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);
//    if (ImGui::TreeNodeEx("",ImGuiTreeNodeFlags_DefaultOpen)) {
    if (ImGui::TreeNodeEx("",0)) {
        ImGui::SameLine();
    //                    ImGui::SetCursorPosX(x);
        bool isInput = params->internalData().has<ParamExportIn>();
        bool isOutput = params->internalData().has<ParamExportOut>();

        if (isInput) {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_Left,ImVec2(15,15),0))
                params->internalData().clear<ParamExportIn>();
        } else {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_None,ImVec2(15,15),0))
                params->internalData().get_or_create<ParamExportIn>();
        }
//        if (ImGui::Checkbox("{##INPUT}",&isInput)) {
//            if (isInput) params->internalData().get_or_create<ParamExportIn>();
//            else params->internalData().clear<ParamExportIn>();
//        }

        ImGui::SameLine();
        ImGui::Text("%s",params->getName().c_str());

        ImGui::SameLine();
        if (isOutput) {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_Right,ImVec2(15,15),0))
                params->internalData().clear<ParamExportOut>();
        } else {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_None,ImVec2(15,15),0))
                params->internalData().get_or_create<ParamExportOut>();
        }

        ImGui::SameLine();
        bool save = params->hasFlag(core::BaseConnectable::NO_SAVE);
        if (ImGui::Checkbox("Save",&save)) {
            if (save) params->addFlag(core::BaseConnectable::NO_SAVE);
            else params->delFlag(core::BaseConnectable::NO_SAVE);
        }

//        if (ImGui::Checkbox("}",&isOutput)) {
//            if (isOutput) params->internalData().get_or_create<ParamExportOut>();
//            else params->internalData().clear<ParamExportOut>();
//        }

//        if (ImGui::ArrowButtonEx("}",ImGuiDir_Left,ImVec2(10,10),0)) {

//        }
//        ImGui::ColorButton("S",ImVec4(255,0,0,255));


        BaseWidget::SPtr widget = params->internalData().get<BaseWidget>();
        if (widget==NULL) {
            widget = WidgetFactory::getFactory()->create(params);
            if (widget != NULL) params->internalData().set<BaseWidget>(widget);
        }


        if (widget != NULL) {
            ImGui::SameLine();
            if (ImGui::Button("[]")) {
                visual::MainWindow::getActiveWindow()->addPopupWidget(widget);
            }
        }

        ImGui::Separator();

        if (widget != NULL) {

            widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);

        }

        ImGui::TreePop();
    } else {

        ImGui::SameLine();
    //                    ImGui::SetCursorPosX(x);
        bool isInput = params->internalData().has<ParamExportIn>();
        bool isOutput = params->internalData().has<ParamExportOut>();

//        if (ImGui::Checkbox("##INPUT",&isInput)) {
//            if (isInput) params->internalData().get_or_create<ParamExportIn>();
//            else params->internalData().clear<ParamExportIn>();
//        }
        if (isInput) {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_Left,ImVec2(15,15),0))
                params->internalData().clear<ParamExportIn>();
        } else {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_None,ImVec2(15,15),0))
                params->internalData().get_or_create<ParamExportIn>();
        }

        ImGui::SameLine();
        ImGui::Text("%s",params->getName().c_str());

        ImGui::SameLine();

        if (isOutput) {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_Right,ImVec2(15,15),0))
                params->internalData().clear<ParamExportOut>();
        } else {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_None,ImVec2(15,15),0))
                params->internalData().get_or_create<ParamExportOut>();
        }



        ImGui::SameLine();
        bool save = params->hasFlag(core::BaseConnectable::NO_SAVE);
        if (ImGui::Checkbox("Save",&save)) {
            if (save) params->addFlag(core::BaseConnectable::NO_SAVE);
            else params->delFlag(core::BaseConnectable::NO_SAVE);
        }
    }

    ImGui::EndChild();
//    ImGui::PopID();
}

template<class T>
void SelectionMenu::draw_input(std::shared_ptr<T> link) {
//    ImGui::PushID(link.get());
    ImGuiID id = (size_t) link.get();
    ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);

//    if (ImGui::TreeNodeEx(link->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {

        bool isInput = link->internalData().template has<ParamExportIn>();

        if (isInput) {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_Left,ImVec2(15,15),0))
                link->internalData().template clear<ParamExportIn>();
        } else {
            if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_None,ImVec2(15,15),0))
                link->internalData().template get_or_create<ParamExportIn>();
        }

        ImGui::SameLine();
        ImGui::Text("%s",link->getName().c_str());


        ImGui::Text("%s",link->getLinkPath().c_str());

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
void SelectionMenu::draw_output(std::shared_ptr<T> link) {
//    ImGui::PushID(link.get());
    ImGuiID id = (size_t) link.get();
    ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);
//    if (ImGui::TreeNodeEx(link->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("%s",link->getName().c_str());
        ImGui::SameLine();
        bool isOutput = link->internalData().template has<ParamExportOut>();

        ImGui::SameLine();
        if (isOutput) {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_Right,ImVec2(15,15),0))
                link->internalData().template clear<ParamExportOut>();
        } else {
            if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_None,ImVec2(15,15),0))
                link->internalData().template get_or_create<ParamExportOut>();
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
void SelectionMenu::draw_inoutput(std::shared_ptr<T> link) {
//    ImGui::PushID(link.get());

    ImGuiID id = (size_t) link.get();
    ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle);



    bool isInput = link->internalData().template has<ParamExportIn>();
    bool isOutput = link->internalData().template has<ParamExportOut>();

//    if (ImGui::Checkbox("##INPUT",&isInput)) {
//        if (isInput) link->internalData().template get_or_create<ParamExportIn>();
//        else link->internalData().template clear<ParamExportIn>();
//    }

    if (isInput) {
        if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_Left,ImVec2(15,15),0))
            link->internalData().template clear<ParamExportIn>();
    } else {
        if (ImGui::ArrowButtonEx("##INPUT",ImGuiDir_None,ImVec2(15,15),0))
            link->internalData().template get_or_create<ParamExportIn>();
    }

    ImGui::SameLine();

    ImGui::Text("%s",link->getName().c_str());

    ImGui::SameLine();
//    if (ImGui::Checkbox("##OUTPUT",&isOutput)) {
//        if (isOutput) link->internalData().template get_or_create<ParamExportOut>();
//        else link->internalData().template clear<ParamExportOut>();
//    }

    if (isOutput) {
        if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_Right,ImVec2(15,15),0))
            link->internalData().template clear<ParamExportOut>();
    } else {
        if (ImGui::ArrowButtonEx("##OUTPUT",ImGuiDir_None,ImVec2(15,15),0))
            link->internalData().template get_or_create<ParamExportOut>();
    }

    ImGui::Text("%s",link->getLinkPath().c_str());

    ImGui::EndChild();
//    ImGui::PopID();
}



void SelectionMenu::draw_task(NodeTaskGui * taskgui) {
    core::TaskNode::SPtr task = taskgui->getTask().lock();
    if (!task) return;

    for (auto it=task->getParams().cbegin();it!=task->getParams().cend();it++) {
        drawParam(*it);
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

        for (auto it=task->getInputSignals().cbegin();it!=task->getInputSignals().cend();it++) {
            draw_input(*it);
        }

        for (auto it=task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
            draw_output(*it);
        }

        for (auto it=task->getDataListInput().cbegin();it!=task->getDataListInput().cend();it++) {
            draw_input(*it);
        }
        ImGui::TreePop();
    }
}

void SelectionMenu::draw_data(DataNodeGui * datagui) {
    auto data = datagui->getData().lock();
    if (!data) return;

    ImGui::PushID(data.get());
    ImGui::BeginChild("##DataChild",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border);
    ImGui::Text("Value");

    BaseWidget::SPtr widget = data->internalData().get<BaseWidget>();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget != NULL) data->internalData().set<BaseWidget>(widget);
    }

    if (widget != NULL) {
        ImGui::SameLine();
        if (ImGui::Button("[]")) {
            visual::MainWindow::getActiveWindow()->addPopupWidget(widget);
        }

        widget->draw_widget(ImGui::GetWindowSize().x-20,ImGui::GetWindowSize().x-20);
    }

    ImGui::EndChild();
    ImGui::PopID();

    for (auto it=data->getParams().cbegin();it!=data->getParams().cend();it++) {
        drawParam(*it);
    }
}

void SelectionMenu::draw_group(GroupNodeGui * g) {
    core::GroupNode::SPtr group = g->getGroup().lock();
    if (!group) return;

    for (auto it=group->getParams().cbegin();it!=group->getParams().cend();it++) {
        drawParam(*it);
    }
}

//Force id to 0 to show first
int selection_menu = MenuNodeView::addMenu<SelectionMenu>(0);

}

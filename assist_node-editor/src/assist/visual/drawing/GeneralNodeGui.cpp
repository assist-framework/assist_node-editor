#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "imgui.h"
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void GeneralNodeGui::drawTreeMenu(NodeView * /*fw*/) {
    auto node = getNode();
    if (!node) return;

    TreeViewFactory::invoke(node);
}

const char * GeneralNodeGui::getName() const {
    return m_node->getName();
}

void GeneralNodeGui::deleteNode() {
    m_node->setContainerContext(NULL);
}

core::BaseNode::SPtr GeneralNodeGui::duplicate(NodeView * ) {
    auto n = getNode();
    if (!n) return NULL;

    core::BaseObjectDescription currObject;
    currObject.className = n->getClassName();
    currObject.templateName = n->getTemplateName();

    auto res = core::ObjectFactory::create(&currObject);

    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setParam(param->getName(),param->getValueString());
        }
    }

    BaseNodeGui * internalData = NodeEditor::toGui(res.get());
    if (internalData) {
        internalData->setPosition(getPosition() + Vec2d(50,0));
    }

    return res;
}

void GeneralNodeGui::resizeAction(NodeView * fw) {
    Vec2d pos = {ed::GetNodePosition(m_ID).x, ed::GetNodePosition(m_ID).y};
    Vec2d max_pos = pos + m_header_size;
    Vec2d min_pos = pos + p_size.getValue() - m_header_size;
    doResizeAction(fw, min_pos, max_pos);
}

void GeneralNodeGui::doResizeAction(NodeView * /*fw*/, Vec2d min_box, Vec2d max_box) {
    Vec2d cur_pos = m_absolute_position;
    Vec2d & position = p_position.beginEdit();
    Vec2d & size = p_size.beginEdit();
    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (m_resize.m_resizing[0]) {
        float max_displacement = min_box[0] - cur_pos[0];
        float displacement = std::min(mouse_pos[0] - (float) cur_pos[0], max_displacement);
        
        size[0] -= displacement;
        position[0] += displacement;
    }

    if (m_resize.m_resizing[1]) {
        float max_displacement = min_box[1] - cur_pos[1];
        float displacement = std::min(mouse_pos[1] - (float) cur_pos[1], max_displacement);
        
        size[1] -= displacement;
        position[1] += displacement;
    }

    if (m_resize.m_resizing[2]) {
        float min_displacement = max_box[0] - (cur_pos[0] + size[0]);
        float displacement = std::max(mouse_pos[0] - ((float) cur_pos[0] + (float)size[0]), min_displacement);
        
        size[0] += displacement;
    }

    if (m_resize.m_resizing[3]) {
        float min_displacement = max_box[1] - (cur_pos[1] + size[1]);
        float displacement = std::max(mouse_pos[1] - ((float) cur_pos[1] + (float)size[1]), min_displacement);
        
        size[1] += displacement;
    }
    
    p_position.endEdit();
    p_size.endEdit();
}

void GeneralNodeGui::menuAction(NodeView * /*fw*/) {
    auto node = m_node;
    if (!node) return;

    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",node->getName());
        ImGui::Separator();

         if (ImGui::TreeNode("Params")) {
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

        ImGui::EndPopup();
    }
    // visual::ActionMenuFactory::draw(m_node);
}

void GeneralNodeGui::doubleClickAction(NodeView * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    auto n_wptr = m_node->getWptr();
    if (mw) {
        mw->addPopupWidget([n_wptr]() {
            auto node = n_wptr.lock();
            if (!node) return false;
            visual::TabViewFactory::invoke(node);
            return true;
        },m_node->getName());
    }
}

float GeneralNodeGui::drawHeader(float size) {
    auto node = getNode();
    if(!node) return 0.0;
    return doDrawHeader(size, node->getName(), node->getClassName().c_str());
}

void GeneralNodeGui::drawPins(NodeView * fw) {
//    ImGui::Spacing();
    ImVec2 size(p_size.getValue()[0] - size_padding_x(), p_size.getValue()[1]);

    ImVec2 posc = ImGui::GetCursorPos();

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;
    float sz_task = 0;

    double py = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0,0));

    auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
    auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);
    auto * data_node = dynamic_cast<core::BaseDataNode*>(m_node);

    ///PARAMS
    if(link_container && fw->show_data_links()) {
        for (auto param : m_node->getParams()){
            auto data_link = NodeEditor::toPinGui(param->getConnectable());
            if(!data_link) continue;
            sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
        }
    }

    ///INOUT
    if(link_container && fw->show_data_links()) {
        for (auto link : link_container->getLinks()) {
            if(!dynamic_cast<core::BaseDataLinkInOut*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
        }
    }
    if(data_node) {
        auto pin_data_connection = NodeEditor::toPinGui(data_node);
        if (! pin_data_connection) return;
        sz_inout = std::max(sz_inout, pin_data_connection->draw(fw,size.x));
    }

    ///INPUT
    double pos_y = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0,0));

    if (link_container && fw->show_data_links()) {
        for (auto link : link_container->getLinks()) {
            if(!dynamic_cast<core::BaseDataListInput*>(link)
            && !dynamic_cast<core::BaseDataLinkIn*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            sz_in = std::max(sz_in, data_link->draw(fw, size.x));
        }
    }

    double pos_y_in = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(pos_y);
    ImGui::Dummy(ImVec2(0,0));

    ///OUTPUT
    if (link_container && fw->show_data_links()) {
        for (auto it=link_container->getDataOuts().cbegin();it!=link_container->getDataOuts().cend();it++) {
            core::BaseDataOut * link = *it;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            sz_out = std::max(sz_out, data_link->draw(fw,size.x));
        }

        for (auto it=link_container->getLinks().cbegin();it!=link_container->getLinks().cend();it++) {
            core::BaseLink * link = *it;
            if(!dynamic_cast<core::BaseDataLinkOut*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            sz_out = std::max(sz_out, data_link->draw(fw,size.x));
        }
    }

    double pos_y_out = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
    ImGui::Dummy(ImVec2(0,0));

    ///TASKS
    if(task_container && fw->show_tasks() && task_container->getTasks().size()) {
        ImGui::SetCursorPosX(posc.x);
        ImGui::Dummy(ImVec2(0,0));

        for(core::BaseLocalTask* task : task_container->getTasks()) {
            auto task_link = NodeEditor::toPinGui(task);
            if(!task_link) continue;

            sz_task = std::max(sz_task, task_link->draw(fw,size.x));
        }
    }

    double sizeX = std::max(std::max(sz_in + sz_out + 100, sz_inout), sz_task);
    double sizeY = ImGui::GetCursorPosY() - py;

    m_header_size[0] = std::max(m_header_size[0],sizeX);
    m_header_size[1] += sizeY + size_padding_y();
}

void GeneralNodeGui::get_links(std::unordered_set<LinkGui *> & /*links*/) {}

Vec4f GeneralNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_task_color();
}

void GeneralNodeGui::draw(NodeView * fw) {
    Vec2d const& position = p_position.getValue();
    Vec2d & size = p_size.beginEdit();

    if (ed::GetHoveredNode() == getId()) {
        fw->draw_tool_tip(m_node,[this](){
            ImGui::Text("Class: %s",core::helper::NameDecoder::decodeClassName(m_node->getTypeInfo()).c_str());
            ImGui::Text("Template: %s",core::helper::NameDecoder::decodeTemplateName(m_node->getTypeInfo()).c_str());
            ImGui::Text("Namespace: %s",core::helper::NameDecoder::decodeNamespaceName(m_node->getTypeInfo()).c_str());
            ImGui::Separator();
            // ImGui::Text("%s",m_node->getDescription());
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 15.0f); // ~35 caractères
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(180, 180, 180, 255)); // gris
            ImGui::Text("%s", m_node->getDescription());
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        });
    }

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = getColor(fw);

    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ed::BeginNode(m_ID);

    ed::SetNodePosition(getId(), ImVec2(position[0], position[1]));
    ImVec2 posc = ImGui::GetCursorPos();

    ImGui::Dummy(ImVec2(size[0]-size_padding_x(),
                        size[1]-size_padding_y()));

    ImGui::SetCursorPos(posc);

    m_header_size[0] = drawHeader(size[0]-size_padding_x()) + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size[0]-size_padding_x(), 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    drawPins(fw);

    if (size[0]<m_header_size[0]) size[0] = m_header_size[0];
    if (size[1]<m_header_size[1]) size[1] = m_header_size[1];

    double widget_size = size[1]-m_header_size[1];

    if (widget_size>20) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(size[0]-size_padding_x(), 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

    m_resize.draw_resize(fw->get_resizePadding());
    p_size.endEdit();

    auto p = ed::GetNodePosition(getId());
    m_absolute_position = Vec2d(p.x,p.y);
}

void GeneralNodeGui::renderWidget(int tabs_y, NodeView * fw) {
    Vec2d widget_size = p_size.getValue() + Vec2d(-12, - m_header_size[1] - 12);
    if (widget_size[1]<=20) return;

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos = get_absolute_position() - fw->getOrigin() + Vec2d(6, m_header_size[1] + 6);

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],
                                    widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    auto widget = visual::get_widget(m_node);
    if (widget==NULL) return;

    double pos_x = (widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
//    double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y - screen_y;
    double pos_y = (widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = widget_size[0]/ed::GetCurrentZoom();
    double height = widget_size[1]/ed::GetCurrentZoom();

    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

    ImGuiID id((long) widget.get());
    ImGui::BeginChild(id, ImVec2(width,height));
        float zoom = 1.0/ed::GetCurrentZoom();

        // ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImGui::GetStyle().FramePadding * zoom);
        // ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImGui::GetStyle().ItemSpacing * zoom);
        // ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImGui::GetStyle().ItemInnerSpacing * zoom);
        // ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImGui::GetStyle().WindowPadding * zoom);
        // ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, ImGui::GetStyle().GrabMinSize * zoom);

        auto s = ImGui::GetStyle().FontScaleDpi;
        auto b = ImGui::GetStyle().FontSizeBase;
        auto m = ImGui::GetStyle().FontScaleMain;

        // ImGui::GetStyle().FontScaleDpi *= zoom;
        ImGui::GetStyle().FontScaleMain *= zoom;
        ImGui::GetStyle().FontSizeBase *= zoom;

        ImGui::SetWindowFontScale(zoom);

        widget->draw();

        ImGui::GetStyle().FontScaleDpi = s;
        ImGui::GetStyle().FontScaleMain = m;
        ImGui::GetStyle().FontSizeBase = b;

        ImGui::SetWindowFontScale(1);
        // ImGui::PopStyleVar(5); // Pop tous les style vars pushés
    ImGui::EndChild();
}

}

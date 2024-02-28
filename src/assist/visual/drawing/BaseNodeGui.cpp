#include <assist/visual/node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {


void ResizeArea::draw(const std::string & cid, NodeView * fw) {
    if (ed::IsNodeSelected(getId())) {
        ed::SelectNode(m_node->getId(),true);
        ed::DeselectNode(getId());
    }

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

    ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING)*0.5);

    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
    ed::BeginNode(m_ID);

    auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
    builder.m_IsGroup = true;


    Vec2d size = m_node->getSize(cid);

    double w = std::max((float) size[0]+RESIZE_PADDING,m_minimum_size.x);
    double h = std::max((float) size[1]+RESIZE_PADDING,m_minimum_size.y);

    ImVec2 size_resize(w ,h );

    ImVec2 posHeader = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size_resize);
    builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
    builder.m_GroupBounds.Floor();

    ed::EndNode();
//	ImGui::PopStyleVar();
    ed::PopStyleColor();
    ed::PopStyleColor();
    ed::PopStyleVar();

//    m_size = m_node->d_size.getValue();
}

void BaseNodeGui::draw(const std::string & cid,NodeView * fw) {
    ContextParam & node_param = m_params[cid];

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ed::BeginNode(m_ID);

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));
    ImVec2 posc = ImGui::GetCursorPos();
    node_param.cursor_position = Vec2d(posc.x,posc.y);
    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));

    drawHeader(fw);
    drawPins(fw);

//    double header_height = ImGui::GetCursorPos().y - posc.y;
//    ImVec2 posHeader = ImVec2(node_param.position[0],node_param.position[1]);//ImGui::GetCursorPos();

    ImVec2 minimumSize = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                node_param.header_size[1]+node_param.pin_size[1]);
    if (node_param.size[0]<minimumSize[0]) node_param.size[0] = minimumSize[0];
    if (node_param.size[1]<minimumSize[1]) node_param.size[1] = minimumSize[1];

    if (getResize()!=NULL)
        getResize()->setMinimumSize(minimumSize);

    double widget_width = node_param.size[0] - 20;
    double widget_height = node_param.size[1] - minimumSize.y - 12;
    ImGui::Dummy(ImVec2(widget_width,widget_height));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

//    m_resize.resize(d_size.getValue());
    if (getResize()!=NULL)
        getResize()->draw(cid,fw);
}


void BaseNodeGui::renderWidget(const std::string & cid, int tabs_y) {
    ContextParam & node_param = m_params[cid];
    if (!node_param.show_widget) return;

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + node_param.header_size[1] + node_param.pin_size[1] + 16;

    Vec2d widget_size;
    widget_size[0] = node_param.size[0] + 6;
    widget_size[1] = node_param.size[1] - node_param.header_size[1] - node_param.pin_size[1];

    if (widget_size[1]<=20) return;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],
                                    widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    WidgetData::SPtr widget = getWidget();
    if (widget==NULL) return;

    if (widget_size[1]<=widget->getMinimumHeight()) return;

    ImVec2 posNow = ImGui::GetCursorPos();

    double pos_x = (widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
//    double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y - screen_y;
    double pos_y = (widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = widget_size[0]/ed::GetCurrentZoom();
    double height = widget_size[1]/ed::GetCurrentZoom();

    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

    ImGuiID id((long) widget.get());
    ImGui::BeginChild(id, ImVec2(width,height));
        ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());
        widget->draw_widget(width-6,height-6);
        ImGui::SetWindowFontScale(1);
    ImGui::EndChild();

    ImGui::SetCursorPos(posNow) ;
}

}


#include "assist/core/model/Base.h"
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/core/model/links/Interface.h>

namespace assist::visual {

void GeneralNodeGui::drawTreeMenu(BaseNodeViewer * /*fw*/) {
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

core::BaseNode::SPtr GeneralNodeGui::duplicate(BaseNodeViewer * ) {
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

void GeneralNodeGui::resizeAction(BaseNodeViewer * fw) {
    Vec2d pos = {ed::GetNodePosition(m_ID).x, ed::GetNodePosition(m_ID).y};
    Vec2d max_pos = pos + m_header_size;
    Vec2d min_pos = pos + p_size.getValue() - m_header_size;
    doResizeAction(fw, min_pos, max_pos);
}

void GeneralNodeGui::doResizeAction(BaseNodeViewer * /*fw*/, Vec2d min_box, Vec2d max_box) {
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

void GeneralNodeGui::menuAction(BaseNodeViewer * /*fw*/) {
    ImGui::Text("%s",m_node->getName());
    ImGui::Separator();

    if (ImGui::TreeNode("Parameters")) {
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
}

void GeneralNodeGui::doubleClickAction(BaseNodeViewer * /*fw*/) {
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

float GeneralNodeGui::drawHeader(BaseNodeViewer *fw, float size) {
    auto node = getNode();
    if(!node) return 0.0;


    if (auto* interface = dynamic_cast<core::BaseInterfaceContainer*>(m_node)) {
        ImVec2 posc = ImGui::GetCursorPos();
        ImGui::SetCursorPosX(posc.x + size - PIN_ICON_SIZE);
        auto pin = NodeEditor::toPinGui(interface->getDataInterface());
        pin->draw(fw,0);
        ImGui::SetCursorPos(posc);
    }

    return doDrawHeader(size, node->getName(), node->getClassName().c_str());
}

void GeneralNodeGui::drawPins(BaseNodeViewer * fw) {
    ImVec2 posc = ImGui::GetCursorPos();

    double new_w = 0.0;
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node)) {
        std::vector<NodePinGui*> resolvedPins;
        resolvedPins.reserve(frameNode->directPins.size());
        for (FramePin* pin : frameNode->directPins)
            resolvedPins.push_back(pin->gui);
        new_w = NodeEditor::drawPins(
            fw, core::makeContainerIterable<NodePinGui>(resolvedPins), p_size.getValue()[0]);
    } else {
        auto res = core::makeMultiIterable<NodePinGui>();
        res.addTransform(m_node->getParams(),[](auto p) { return NodeEditor::toPinGui(p->toConnectable()); });
        if (auto* link_container = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
            res.addTransform(link_container->getLinks(),[](auto p) { return NodeEditor::toPinGui(p); });
            res.addTransform(link_container->getDataIn(),[](auto p) { return NodeEditor::toPinGui(p); });
            res.addTransform(link_container->getDataOut(),[](auto p) { return NodeEditor::toPinGui(p); });
        }
        if (auto* task_container = dynamic_cast<core::TaskContainer*>(m_node))
            res.addTransform(task_container->getTasks(),[](auto p) { return NodeEditor::toPinGui(p); });
        new_w = NodeEditor::drawPins(fw, std::move(res), p_size.getValue()[0]);
    }

    m_header_size[0] = std::max(m_header_size[0],new_w);
    m_header_size[1] += ImGui::GetCursorPosY() - posc.y;
}

void GeneralNodeGui::get_links(std::unordered_set<LinkGui *> & links) {
    for (auto param : m_node->getParams()) {
        auto data_param = NodeEditor::toPinGui(param);
        if(!data_param) continue;
        data_param->get_links(links);
    }

    if (auto* link_container = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
        for (auto link : link_container->getLinks()) {
            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;
            data_link->get_links(links);
        }
    }

    if (auto* task_container = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto it=task_container->getTasks().cbegin();it!=task_container->getTasks().cend();it++) {
            auto * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            data_link->get_links(links);
        }
    }
}

Vec4f GeneralNodeGui::getColor(BaseNodeViewer * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_task_color();
}

void GeneralNodeGui::draw(BaseNodeViewer * fw) {
    if (!NodeEditor::registerNodeId(m_ID, "GeneralNodeGui::draw"))
        return;

    Vec2d const& position = p_position.getValue();
    Vec2d & size = p_size.beginEdit();

    if (ed::GetHoveredNode() == getId() && !ed::GetHoveredPin()) {
        fw->draw_tool_tip(m_node,[this](){
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 15.0f); // ~35 caractères
            ImGui::Text("Class: %s",core::helper::NameDecoder::decodeClassName(typeid(*m_node)).c_str());
            ImGui::Text("Template: %s",core::helper::NameDecoder::decodeTemplateName(typeid(*m_node)).c_str());
            ImGui::Text("Namespace: %s",core::helper::NameDecoder::decodeNamespaceName(typeid(*m_node)).c_str());
            ImGui::Separator();
            // ImGui::Text("%s",m_node->getDescription());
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

    ImGui::Dummy(ImVec2(size[0]-size_padding_x(), size[1]-size_padding_y()));
    ImGui::SetCursorPos(posc);

    m_header_size[0] = drawHeader(fw, size[0]-size_padding_x()) + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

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

void GeneralNodeGui::renderWidget(int tabs_y, BaseNodeViewer * /*fw*/) {
    auto pos = ed::GetNodePosition(getId());
    auto size = ed::GetNodeSize(getId());

    Vec2d widget_pos(pos.x + 6,pos.y+m_header_size[1] + 6);
    Vec2d widget_size(size.x - 12,size.y - m_header_size[1] - 12);
    if (widget_size[1]<=20) return;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    auto widget = visual::get_widget(m_node);
    if (widget==NULL) return;

    double pos_x = (widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
    double pos_y = (widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = widget_size[0]/ed::GetCurrentZoom();
    double height = widget_size[1]/ed::GetCurrentZoom();

    ImGuiID id((long) widget);
    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));
    ImGui::BeginChild(id, ImVec2(width,height));
    widget->draw();
    ImGui::EndChild();
}

}

#include <node-editor.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <cmath>
#include <limits>

namespace assist::visual {

void NodeView::do_group_or_ungroup() {
    std::vector<ed::NodeId> selectedNodesId;
    selectedNodesId.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodesId.data(), static_cast<int>(selectedNodesId.size()));
    selectedNodesId.resize(nodeCount);

    auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
    if (action != NULL) {
        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto node = a->m_Objects[i]->AsNode();
                if (node) selectedNodesId.push_back(node->m_ID);
            }
        }
    }


    core::ContainerContext* new_context;
    ImVec2 new_context_pos = {0, 0};

    // move_back related stuff is meant to move nodes inside empty group, instead of moving the empty group around the nodes
    bool move_back_nodes = false;
    Vec2d move_back_displacement(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());

    if(m_grouping_group) {
        new_context = m_grouping_group->getNodeContext();
        move_back_nodes = m_grouping_group->getNodeContext()->getNodes().empty();
        new_context_pos = ed::GetNodePosition(m_grouping_group->getId());
        new_context_pos.y += m_grouping_group->getHeaderSize()[1];
    } else
        new_context = m_context_view;


    std::unordered_set<core::BaseNode*> selectedNodes;
    for (unsigned i=0;i<selectedNodesId.size();i++) {
        NodeActionGui * act = selectedNodesId[i].AsPointer<NodeActionGui>();
        if(act == m_grouping_group) continue;
        if (GeneralNodeGui* nodegui = dynamic_cast<GeneralNodeGui*>(act)) {
            if(nodegui->getNode()->getContainerContext() == new_context) continue; // prevent inserting a node in its current group
            selectedNodes.insert(nodegui->getNode());
        } if(ContextNodeGui* contextgui = dynamic_cast<ContextNodeGui*>(act)) {
            if(contextgui->getNodeContext()->getContainerContext() == new_context) continue; // prevent inserting a node in its current group
            selectedNodes.insert(contextgui->getNodeContext());
        }
    }
    
    std::vector<core::BaseNode*> move_nodes;
    for (auto n : selectedNodes) move_nodes.push_back(n);
    new_context->moveNodes(move_nodes);

    //     if (n->getContainerContext()->)
    //     // n->setContainerContext(new_context);
    //     // if(n->getContainerContext() != new_context) continue; // failed to group
    // }

    for (auto n : selectedNodes) {
        if(auto gui = NodeEditor::toGui(n)) {
            auto abs_pos = ed::GetNodePosition(gui->getId());
            
            auto offset = abs_pos - new_context_pos;

            gui->setPosition(offset.x, offset.y);

            if(move_back_nodes) {
                move_back_displacement[0] = std::min(move_back_displacement[0], gui->getPosition()[0]);
                move_back_displacement[1] = std::min(move_back_displacement[1], gui->getPosition()[1]);
            }
        }
    }

    if(move_back_nodes) {
        move_back_displacement -= Vec2d(size_padding_x() + 40, 15);
        for(auto n : selectedNodes) {
            if(n->getContainerContext() != new_context) continue; // failed to group, do not move
            if(auto gui = NodeEditor::toGui(n)) {
                gui->translate(-move_back_displacement);
            }
        }
    }
    
    if (m_grouping_group) {
        NodeEditor::update_layout(m_grouping_group->getNodeContext());
    }

    m_grouping_group=NULL;
}

void NodeView::try_group_or_ungroup(ed::NodeId id) {
    for (auto n : m_context_view->getNodes()) {
        if(auto g = dynamic_cast<core::GroupNode*>(n)) {
            ContextNodeGui * group_gui = NodeEditor::toGui<ContextNodeGui>(g);

            auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
            m_grouping_group = group_gui->can_group(id, pos, this);
            if (m_grouping_group) return; //already find in childs of the group
        }
    }
}


void NodeView::actionContextMenu() {
    bool open = false;
    ed::Suspend();

    if (ed::ShowBackgroundContextMenu()) {
        open = true;
        memset(m_buffer,0,256);
        ImGui::OpenPopup("Create New Node");
    }

    ed::Resume();

    if(open) {
        openPopupPosition = ImGui::GetMousePos();
    }

    ed::Suspend();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

    if (ImGui::BeginPopup("Create New Node")) {
        ImGui::InputText("##edit", m_buffer, 256);
        auto filter = to_lower(m_buffer);

        for (auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            const core::ObjectFactory * factory = it->second;

            NamespaceMapEntries<core::ClassEntry>::SPtr parsed = NamespaceMapEntries<core::ClassEntry>::parse(factory->entries());

            if (auto entry = draw_menu_tree<core::ClassEntry>(factory->getName().c_str(), parsed, filter.c_str())) {
                core::BaseNode::SPtr node = core::ObjectFactory::create(entry);
                if (node) {
                    auto root_context = m_context_view;
                    root_context->moveNode(node);
                    node->init();

                    auto gui = NodeEditor::toGui(node.get());
                    Vec2d position(openPopupPosition.x,openPopupPosition.y);

                    for(auto n : root_context->getNodes()) {
                        auto context_gui = NodeEditor::toGui<ContextNodeGui>(n);
                        if(!context_gui) continue;

                        if(auto new_context = context_gui->can_group(gui->getId(), openPopupPosition, this)) {
                            auto new_node_context = dynamic_cast<core::BaseNodeContext*>(new_context->getNodeContext());
                            node->setContainerContext(new_node_context);
                            auto pos = openPopupPosition - ed::GetNodePosition(new_context->getId());
                            position = Vec2d(pos.x, pos.y) - Vec2d(0, new_context->getHeaderSize()[1]);
                            break;
                        }
                    }

                    if (gui) gui->setPosition(position);
                }
            }
        }

        if(auto group = dynamic_cast<GroupNodeGui*>(NodeEditor::toGui(dynamic_cast<core::BaseNodeContext*>(m_context_view)))) {
            group->menuAction(this);
        }

        ImGui::EndPopup();
    }

    ImGui::PopStyleVar();
    ed::Resume();
}

void NodeView::showWidgets(int tabs_y) {
    // ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImGui::GetStyle().FramePadding * zoom);
    // ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImGui::GetStyle().ItemSpacing * zoom);
    // ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImGui::GetStyle().ItemInnerSpacing * zoom);
    // ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImGui::GetStyle().WindowPadding * zoom);
    // ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, ImGui::GetStyle().GrabMinSize * zoom);

    float zoom = 1.0/ed::GetCurrentZoom();

    // auto s = ImGui::GetStyle().FontScaleDpi;
    // auto m = ImGui::GetStyle().FontScaleMain;
    // auto b = ImGui::GetStyle().FontSizeBase;
    auto prev_style = ImGui::GetStyle();

    // ImGui::GetStyle().FontScaleDpi *= zoom;
    // ImGui::GetStyle().FontScaleMain *= zoom;
    // ImGui::GetStyle().FontSizeBase *= zoom;
    ImGui::GetStyle().ScaleAllSizes(zoom);
    // ImGui::SetWindowFontScale(zoom);

    for (auto n : m_context_view->getNodes()) {
        BaseNodeGui * gui = NodeEditor::toGui(n);
        if (! gui) continue;

        gui->renderWidget(tabs_y,this);
    }


    // ImGui::GetStyle().FontScaleDpi = s;
    // ImGui::GetStyle().FontScaleMain = m;
    // ImGui::GetStyle().FontSizeBase = b;
    ImGui::GetStyle() = prev_style;
    // ImGui::SetWindowFontScale(1);
    // ImGui::PopStyleVar(5); // Pop tous les style vars pushés
}

void NodeView::draw(MainWindow * mw) {
    m_tooltip = NULL;

    ImGui::BeginChild("NodeView");

    ed::SetCurrentEditor(m_Editor);

    float width = d_menu_width.getValue();
    float rightPaneWidth = ImGui::GetContentRegionAvail().x-width;

    if (width>=MINIMUM_SPLITTER_WIDTH) {
        if (Splitter("##Splitter", true, 4.0f, &width, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH)) {
            d_menu_width.setValue(width);
        }

        ImGui::BeginChild("MenuNodeViewSelection", ImVec2(width, 0), false);
        m_menu.update();
        m_menu.showMenu(this);
        ImGui::EndChild();

        ImGui::SameLine();
    }

    ImGui::BeginChild("NodeView",ImVec2(rightPaneWidth,0),false,ImGuiWindowFlags_NoScrollbar);

    auto posTab = ImGui::GetCursorPos();

    m_menu.preDraw(this);

    auto posNow = ImGui::GetCursorPos();
    if (m_show_widget) showWidgets(posNow.y - posTab.y);

    ImGui::SetCursorPos(posNow);



    ed::Begin("Node editor");
        showNodes();

        if (d_show_external.getValue()) {
            if(auto node = dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
                if(auto gui = dynamic_cast<ContextNodeGui*>(NodeEditor::toGui(node))) {
                    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetRect();
                    auto corner = view_rect.GetTL() + ImVec2{15, 15};
                    gui->draw_context_input_pin_anchor(corner);
                    corner = view_rect.GetTR() + ImVec2{-30 - 24.f, 15};
                    gui->draw_context_output_pin_anchor(corner);
                }
            }
        }

        showLinks();

        actionPinMenu(mw);
        actionNodeMenu(mw);
        actionContextMenu();
        actionDoubleClick(mw);

        mouseClickPorts();

        menuDelete();

        m_menu.drawInNodeED(this);

        // AutoLayout::drawDebug(m_context_view);
    ed::End();

    if (d_show_external.getValue()) {
        if(auto node = dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
            if(auto gui = dynamic_cast<ContextNodeGui*>(NodeEditor::toGui(node))) {
                auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetRect();
                auto corner = view_rect.GetTL() + ImVec2{15, 15};
                gui->draw_context_input_pin_icons(this, corner);
                corner = view_rect.GetTR() + ImVec2{-30 - 24.f, 15};
                gui->draw_context_output_pin_icons(this, corner);
            }
        }
    }

    m_menu.postDraw(this);

    processActions();
    handleViewResetPosition();

    ImGui::EndChild();
    ImGui::EndChild();

    if (m_tooltip) {
        static ImVec2 prev_tooltip_size = {0, 0};
        auto window_size = ImGui::GetWindowSize();
        auto draw_pos = ImGui::GetMousePos() + ImVec2(16,16);

        auto overshoot_x = draw_pos.x + prev_tooltip_size.x - window_size.x + 5;
        if(overshoot_x > 0)
            draw_pos.x = std::max(0.f, draw_pos.x - overshoot_x);
        auto overshoot_y = draw_pos.y + prev_tooltip_size.y - window_size.y - 30;
        if(overshoot_y > 0)
            draw_pos.y = std::max(0.f, draw_pos.y - overshoot_y);

        ImGui::SetNextWindowPos(draw_pos);
        ImGui::BeginTooltip();
            m_draw_tool_tip();
            prev_tooltip_size = ImGui::GetWindowSize();
        ImGui::EndTooltip();
    }
}

int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>("NodeView");

}

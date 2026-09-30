#pragma once

#include <node-editor.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>
#include <cmath>
#include <limits>

#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <assist/core/ObjectFactory.h>

#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/Utils.h>
#include <assist/visual/MenuNodeView.h>

#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

#include <assist/visual/NodeEditor.h>

namespace assist::visual {

class NodeView : public BaseCustomGUI, public BaseNodeViewer {
    friend class MenuNodeView;

public:

    void beginDrawFrame() override { m_drawnNodeIds.clear(); m_drawnPinIds.clear(); m_drawnLinkIds.clear(); }
    bool registerNodeId(ed::NodeId id) override { return m_drawnNodeIds.insert(id.Get()).second; }
    bool registerPinId(ed::PinId id) override { return m_drawnPinIds.insert(id.Get()).second; }
    bool registerLinkId(ed::LinkId id) override { return m_drawnLinkIds.insert(id.Get()).second; }

    static const char* getDescription() {
        return "Explore and edit the live Assist graph as an interactive node canvas.";
    }

    void fitAll() { m_change_context = true; }
    void selectNode(BaseNodeGui* node) {
        if (!node) return;
        ed::SetCurrentEditor(m_Editor);
        ed::SelectNode(node->getId());
    }

    Params<ImRect> d_viewLocation;
    Params<double> d_menu_width;
    Params<bool> d_show_external;

    NodeView()
        : d_viewLocation(_init("viewLocation", "Saved position and zoom of the node editor viewport."))
        , d_menu_width(_init(200.0, "menu_width", "Width of the node editor side panel, in pixels."))
        , d_show_external(_init(true, "show_external", "Show pins connected to components outside the current context."))
        , m_reset_view_later(0)
        , m_save_view(true)
        , m_show_data_links(true)
        , m_show_signals(true)
        , m_show_tasks(true)
        , m_show_widget(true)
        , m_show_flow(false)
        , m_grouping_group(nullptr)
        , m_context_view(core::RootContext::getRootContext())
        , m_projection(GraphProjection::Mixed)
    {
        ed::Config config;
        config.SettingsFile = NULL;

        m_Editor = ed::CreateEditor(&config);

        m_startLinkPin = NULL;
        m_endLinkPin = NULL;

        ed::SetCurrentEditor(m_Editor);
        auto& editorStyle = ed::GetStyle();
        editorStyle.Colors[ed::StyleColor_NodeBg] = ImVec4(0,0,0,0);
        editorStyle.FlowDuration = 0.1;

        m_task_color = Vec4f(0.15,0.15,0.15, 0.9);
        m_data_color = Vec4f(0.4, 0.08, 0.08, 0.9);
        m_group_color = Vec4f(0.18, 0.4, 0.08, 0.9);
        m_block_color = Vec4f(0.1, 0.0, 0.3, 0.9);

        m_resizePadding = 4.0f;

        m_reset_view_later = 5;
        m_change_context = true;
    }

    ~NodeView() override
    {
        if (m_Editor)
        {
            ed::DestroyEditor(m_Editor);
            m_Editor = nullptr;
        }
    }

    virtual std::string getName()
    {
        return std::string("NodeView");
    }

    void testKeys() override {
        BaseCustomGUI::testKeys();
        const auto& io = ImGui::GetIO();
        if (io.KeyCtrl && !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)) undo();
        if (io.KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Y)
                           || (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)))) redo();
        //Ctrl+D
        if(testCtrl_plus_Key(ImGuiKey_D)) {
            std::map<BaseNodeGui*,core::BaseNode * > parentChildMap;

            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node creation
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                core::BaseNode::SPtr newNode = nodegui->duplicate(this);
                if (newNode) {
                    auto context = nodegui->getContext();
                    context->moveNode(newNode);
                    parentChildMap[nodegui] = newNode.get();
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadAdd)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadSubtract)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadMultiply)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }

                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }
    }

    void setProjection(GraphProjection projection) { m_projection = projection; }
    GraphProjection getProjection() const { return m_projection; }

    inline void showLabel (const char* label) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 25.0f); // ~35 caractères
        ImGui::TextUnformatted(label);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    void mouseClickPorts() {
        if (ed::BeginCreate(ImColor(255, 255, 255), 2.0f)) {
            ed::PinId startPinId = 0, endPinId = 0;
            if (ed::QueryNewLink(&startPinId, &endPinId)) {
                BaseSocket * startPin = startPinId.AsPointer<BaseSocket>();
                BaseSocket * endPin   = endPinId.AsPointer<BaseSocket>(); //cast pointer address to basedata

                if (startPin && endPin) {
                    startPin = startPin->realSocket();
                    endPin = endPin->realSocket();

                    std::stringstream srdtodst;
                    std::stringstream dsttosrc;

                    if (startPin!=endPin && (startPin->canConnect(endPin,&srdtodst) || endPin->canConnect(startPin,&dsttosrc))) {
                        showLabel("Release to create the connection");
                        ed::AcceptNewItem(ImColor(128, 255, 128), 4.0f);
                        m_startLinkPin = startPin;
                        m_endLinkPin = endPin;
                    } else {
                        std::string error_msg;
                        if (srdtodst.str().size() && dsttosrc.str().empty())  {
                            error_msg = srdtodst.str();
                        } else if (srdtodst.str().empty() && dsttosrc.str().size())  {
                            error_msg = dsttosrc.str();
                        } else if (srdtodst.str().size() && dsttosrc.str().size())  {
                            error_msg = std::string("Source to destination: ") + srdtodst.str()
                                        + "\nDestination to source: " + dsttosrc.str();
                        } else {
                            error_msg = std::string("These pin types are not compatible:\n");

                            if (! startPin->type()) error_msg+="Source: ";
                            else error_msg+="Destination: ";
                            error_msg+=core::helper::NameDecoder::decodeFullName(startPin->getSocketTypeInfo()) + std::string("\n");

                            if (! endPin->type()) error_msg+="Source: ";
                            else error_msg+="Destination: ";
                            error_msg+=core::helper::NameDecoder::decodeFullName(endPin->getSocketTypeInfo()) + std::string("\n");
                        }

                        showLabel(error_msg.c_str());

                        ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
                        m_startLinkPin = nullptr;
                        m_endLinkPin = nullptr;
                    }
                }
            } else {
                m_startLinkPin = nullptr;
                m_endLinkPin = nullptr;
            }
        } else {
            if (m_startLinkPin && m_endLinkPin) {
                m_startLinkPin->connect(m_endLinkPin);
                m_endLinkPin->connect(m_startLinkPin);
                recordConnection(m_startLinkPin, m_endLinkPin, true);
            }
            m_startLinkPin = nullptr;
            m_endLinkPin = nullptr;
        }

        ed::EndCreate();
    }

    void menuDelete() {
        if (ed::BeginDelete()) {
            ed::LinkId linkId = 0;

            while (ed::QueryDeletedLink(&linkId)) {
                if (ed::AcceptDeletedItem()) {
                    auto* link = linkId.AsPointer<LinkGui>();
                    recordConnection(link->getInputSocket(), link->getOutputSocket(), false);
                    m_user_delete_link.insert(link);
                }
            }

            ed::NodeId nodeId = 0;
            while (ed::QueryDeletedNode(&nodeId))
            {
                if (ed::AcceptDeletedItem())
                {
                    NodeActionGui * actiongui = nodeId.AsPointer<NodeActionGui>();
                    if (!actiongui) continue;
                    // Node ownership is private to its model context. Until the
                    // editor has a reversible remove API, discard commands that
                    // could retain endpoints owned by the deleted node.
                    m_history.clear(); m_history_cursor = 0;
                    actiongui->deleteNode();
                }
            }
        }
        ed::EndDelete();
    }

    void actionContextMenu() {
        bool open = false;
        ed::Suspend();

        if (ed::ShowBackgroundContextMenu()) {
            open = true;
            m_buffer.clear();
            ImGui::OpenPopup("Add Component");
        }

        ed::Resume();

        if(open) {
            openPopupPosition = ImGui::GetMousePos();
        }

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::BeginPopup("Add Component")) {
            ImGui::InputText("##edit", &m_buffer);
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
                        auto* creation_context = node->getContainerContext();
                        record({
                            [node]() { node->setContainerContext(nullptr); },
                            [node, creation_context, position]() {
                                creation_context->moveNode(node);
                                if (auto* restored = NodeEditor::toGui(node.get())) restored->setPosition(position);
                            }
                        });
                    }
                }
            }

            
            if(auto group = dynamic_cast<GroupNodeGui*>(NodeEditor::toGui(dynamic_cast<core::BaseNodeContext*>(m_context_view)))) {
                ImGui::BeginChild("Scrollable", ImVec2(200, std::min(m_menuaction_height, 500.0)), ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AlwaysUseWindowPadding);
                double y = ImGui::GetCursorPosY();

                group->menuAction(this);

                m_menuaction_height = ImGui::GetCursorPosY() - y;
                ImGui::EndChild();
            }

            ImGui::EndPopup();
        }

        ImGui::PopStyleVar();
        ed::Resume();
    }

    void actionDoubleClick(MainWindow * /*mw*/) {
        auto nodeid = ed::GetDoubleClickedNode();
        NodeActionGui * actiongui = nodeid.AsPointer<NodeActionGui>();
        if (actiongui) actiongui->doubleClickAction(this);

        auto pinid = ed::GetDoubleClickedPin();
        BaseSocket * puigui = pinid.AsPointer<BaseSocket>();
        if (puigui) FramePin::socketDoubleClick(puigui);
    }

    void actionNodeMenu(MainWindow * /*mw*/) {
        ed::Suspend();
        if (ed::ShowNodeContextMenu(&m_contextNodeId)) {
            ImGui::OpenPopup("Node Menu");
        }
        ed::Resume();

        NodeActionGui * actiongui = m_contextNodeId.AsPointer<NodeActionGui>();
        if (!actiongui) return;

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::BeginChild("Scrollable", ImVec2(0, std::min(m_menuaction_height + 16, 500.0)), ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AlwaysUseWindowPadding);
            double y = ImGui::GetCursorPosY();

            if (auto* exported = dynamic_cast<BaseExternalNodePin::NodeExportedContainer*>(actiongui))
                FramePin::drawExternalMenu(exported->pin());
            else {
                
                if (auto* gui = dynamic_cast<BaseNodeGui*>(actiongui)) {
                    auto before = gui->getLayout();
                    if (actiongui->drawLayoutMenu()) {
                        auto after = gui->getLayout();
                        record({[gui, before]() { gui->setLayout(before); },
                                [gui, after]() { gui->setLayout(after); }});
                    }
                } else actiongui->drawLayoutMenu();

                actiongui->menuAction(this);
            }
            m_menuaction_height = ImGui::GetCursorPosY() - y;
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
        ed::Resume();
    }

    void actionPinMenu(MainWindow * /*mw*/) {
        ed::Suspend();
        if (ed::ShowPinContextMenu(&m_contextPinId)) {
            ImGui::OpenPopup("Pin Menu");
        }
        ed::Resume();

        BaseSocket * pin_gui = m_contextPinId.AsPointer<BaseSocket>();
        if (pin_gui == NULL) return;

        ed::Suspend();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        if (FramePin* framePin = m_frameGraph.findPin(pin_gui->get_pin())) {
            if (framePin->externalGui)
                FramePin::drawExternalMenu(framePin->externalGui);
            else
                FramePin::drawSocketMenu(pin_gui);
        }
        ImGui::PopStyleVar();

        ed::Resume();
    }

    const ImRect& getClipRect() { return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect(); }

    void showWidgets(int tabs_y) {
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

        for (FrameNode* node : m_frameGraph.roots())
            if (EditorFrameGraph::accepts(m_projection, node->domain))
                node->renderWidget(tabs_y,this);


        // ImGui::GetStyle().FontScaleDpi = s;
        // ImGui::GetStyle().FontScaleMain = m;
        // ImGui::GetStyle().FontSizeBase = b;
        ImGui::GetStyle() = prev_style;
        // ImGui::SetWindowFontScale(1);
        // ImGui::PopStyleVar(5); // Pop tous les style vars pushés
    }

    inline void showNodes() {
        auto & m_links = NodeEditor::getContext()->m_links;
        m_links.clear();
        for (FrameLink* link : m_frameGraph.links(m_projection))
            m_links.insert(link->gui);

        // Update visibility flags
        for(LinkGui* link : m_links) {
            link->notify_connection_to_sockets();
        }

        // Then draw nodes
        for (FrameNode* node : m_frameGraph.roots())
            if (EditorFrameGraph::accepts(m_projection, node->domain))
                node->draw(this);
    }

    inline void showLinks() {
        auto & m_links = NodeEditor::getContext()->m_links;

        //Then we ask all nodes to render their links (including nodes that are not in context or grouped
        //If a link is connected to a pin that hass not been rendered at the previous step
        //node editor will not crash, it will simply not render the link which is what we want
        for (auto l : m_links) {
            if (! m_user_delete_link.count(l))
                if (FrameLink* frameLink = m_frameGraph.findLink(l))
                    frameLink->draw(this);
        }
    }

    void draw(MainWindow * mw) override {
        auto links_to_delete = m_user_delete_link;
        for (auto l : links_to_delete) {
            l->disconnect();
        }
        m_user_delete_link.clear();

        m_tooltip = NULL;

        m_frameGraph.build(m_context_view);
        NodeEditor::setActiveFrameGraph(&m_frameGraph);
        NodeEditor::setActiveViewer(this);
        NodeEditor::setActiveProjection(m_projection);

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
        beginDrawFrame();
        showNodes();

        if (d_show_external.getValue()) {
            if(dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
                if(FrameNode* node = m_frameGraph.contextNode()) {
                    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetRect();
                    auto corner = view_rect.GetTL() + ImVec2{15, 15};
                    node->drawBoundaryAnchors(this, corner, true);
                    corner = view_rect.GetTR() + ImVec2{-30 - 24.f, 15};
                    node->drawBoundaryAnchors(this, corner, false);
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
            if(dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
                if(FrameNode* node = m_frameGraph.contextNode()) {
                    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetRect();
                    auto corner = view_rect.GetTL() + ImVec2{15, 15};
                    node->drawBoundaryIcons(this, corner, true);
                    corner = view_rect.GetTR() + ImVec2{-30 - 24.f, 15};
                    node->drawBoundaryIcons(this, corner, false);
                }
            }
        }

        m_menu.postDraw(this);

        // Tree rows are laid out again every frame, so native top/bottom group
        // resizing fights the layout's SetNodePosition(). Handle vertical tree
        // resizing ourselves from a stable mouse-down reference instead.
        const bool treeResizeHandled = processTreeResize();
        if (!treeResizeHandled)
            processActions();
        handleViewResetPosition();

        ImGui::EndChild();
        ImGui::EndChild();

        if (m_tooltip) {
            // Context/block tooltips can be much taller than ordinary node tooltips.
            // The old shared prev_tooltip_size cache mixed sizes from unrelated
            // tooltip owners and could push a context tooltip to y=0 on re-entry.
            // Keep ordinary-node behavior unchanged, but give contexts an explicit
            // mouse-relative position and a sane maximum extent.
            if (dynamic_cast<core::BaseNodeContext*>(m_tooltip)) {
                const ImGuiViewport* viewport = ImGui::GetMainViewport();
                const ImVec2 tooltipPos = ImGui::GetMousePos() + ImVec2(16.0f, 16.0f);
                ImGui::SetNextWindowPos(tooltipPos, ImGuiCond_Always);
                if (viewport) {
                    const float maxWidth = std::max(240.0f, std::min(640.0f, viewport->WorkSize.x - 24.0f));
                    const float maxHeight = std::max(160.0f, std::min(viewport->WorkSize.y * 0.85f,
                                                                      viewport->WorkSize.y - 24.0f));
                    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f),
                                                        ImVec2(maxWidth, maxHeight));
                }
                ImGui::BeginTooltip();
                m_draw_tool_tip();
                ImGui::EndTooltip();
            } else {
                // Preserve the historical path for ordinary nodes/pins, whose
                // tooltip behavior is already stable.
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

        NodeEditor::setActiveFrameGraph(nullptr);
        NodeEditor::setActiveViewer(nullptr);
        NodeEditor::setActiveProjection(GraphProjection::Mixed);
    }

    void handleViewResetPosition() {
        if (m_reset_view_later==1) {
            reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->NavigateTo(d_viewLocation.getValue(), true, 0.0f);
        }

        if (m_reset_view_later>0)
            m_reset_view_later--;


        if (m_change_context) {
            ed::NavigateToContent();

            ImRect r;
            bool init = true;
            for (auto n : m_context_view->getNodes()) {
                auto gui = NodeEditor::toGui(n);
                if (gui==NULL) continue;

                auto pos = ImVec2(gui->p_position.getValue()[0],gui->p_position.getValue()[1]);
                auto sz = ImVec2(gui->p_size.getValue()[0],gui->p_size.getValue()[1]);

                if (init) {
                    r = ImRect(pos,pos+sz);
                    init = false;
                } else {
                    r.Add(ImRect(pos,pos+sz));
                }
            }
            if (! init)
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->NavigateTo(r, true, 0.1f);

            m_change_context = false;
        }
    }

    NodeActionGui* findNodeActionGui(ed::NodeId id) const {
        if (!m_context_view || !id) return nullptr;

        std::vector<core::ContainerContext*> pending{m_context_view};
        std::unordered_set<core::ContainerContext*> visited;

        while (!pending.empty()) {
            core::ContainerContext* context = pending.back();
            pending.pop_back();
            if (!context || !visited.insert(context).second) continue;

            for (auto* node : context->getNodes()) {
                if (!node) continue;

                if (auto* gui = NodeEditor::toGui(node)) {
                    if (gui->getId() == id) return gui;
                }

                if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node))
                    pending.push_back(childContext);
            }
        }

        return nullptr;
    }

    bool isKnownNodeActionGui(const NodeActionGui* candidate) const {
        if (!candidate || !m_context_view) return false;

        std::vector<core::ContainerContext*> pending{m_context_view};
        std::unordered_set<core::ContainerContext*> visited;

        while (!pending.empty()) {
            core::ContainerContext* context = pending.back();
            pending.pop_back();
            if (!context || !visited.insert(context).second) continue;

            for (auto* node : context->getNodes()) {
                if (!node) continue;

                if (NodeEditor::toGui(node) == candidate) return true;

                if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node))
                    pending.push_back(childContext);
            }
        }

        return false;
    }

    bool isTreeFrame(const FrameNode* frame) const {
        if (!frame) return false;

        // Detached tree branches are rendered later at their persistent
        // standalone canvas position by drawDetachedItems(). They therefore
        // interact like ordinary free-positioned nodes, not like tree rows.
        if (frame->detached)
            return false;

        // A context canvas is an interaction/layout boundary. Its children are
        // free-positioned canvas nodes and must keep imgui-node-editor's native
        // drag/resize behavior even when the context itself lives somewhere
        // below a TreeRoot/TreeBranch. Without this boundary test, every node
        // below a child-rectangle canvas is incorrectly classified as a tree row
        // just because a tree exists higher in the resolved hierarchy.
        for (const FrameNode* current = frame->parent; current; current = current->parent) {
            if (current->contextCanvas)
                return false;
        }

        // Outside a child canvas, inherited tree membership is intentional:
        // ordinary leaves do not necessarily carry TreeBranch themselves, but
        // they are still positioned by drawTreeItem() when an ancestor is a tree.
        for (const FrameNode* current = frame; current; current = current->parent) {
            if (current->layout == FrameNodeLayout::TreeRoot ||
                current->layout == FrameNodeLayout::TreeBranch)
                return true;
        }
        return false;
    }

    bool isTreeGui(const BaseNodeGui* gui) const {
        if (!gui) return false;
        for (FrameNode* frame : m_frameGraph.nodes(m_projection))
            if (frame && frame->gui == gui && isTreeFrame(frame))
                return true;
        return false;
    }

    const FrameNode* findFrameNodeById(ed::NodeId id) const {
        if (!id) return nullptr;

        // Model-backed records live in m_frameGraph.nodes(), but SOFA can add
        // presentation-only children through FrameNode::addChild(). Those child
        // records are only reachable recursively from the visible roots.
        std::function<const FrameNode*(const FrameNode*)> findRecursive;
        findRecursive = [&](const FrameNode* frame) -> const FrameNode* {
            if (!frame) return nullptr;

            const ed::NodeId frameNodeId = frame->frameId
                                               ? frame->frameId
                                               : (frame->gui ? frame->gui->getId() : ed::NodeId::Invalid);
            if (frameNodeId == id)
                return frame;

            for (const FrameNode* child : frame->children)
                if (const FrameNode* found = findRecursive(child))
                    return found;
            return nullptr;
        };

        for (const FrameNode* root : m_frameGraph.roots())
            if (const FrameNode* found = findRecursive(root))
                return found;
        return nullptr;
    }

    NodeActionGui* resolveFrameActionGui(ed::NodeId id, BaseNodeGui** visualGui = nullptr) const {
        if (visualGui) *visualGui = nullptr;

        if (const FrameNode* frame = findFrameNodeById(id)) {
            if (visualGui) *visualGui = frame->gui;
            if (frame->actionGui) return frame->actionGui;
            if (frame->gui) return frame->gui;
        }

        NodeActionGui* action = findNodeActionGui(id);
        if (visualGui && action)
            *visualGui = dynamic_cast<BaseNodeGui*>(action);
        return action;
    }

    BaseNodeGui* treeBottomResizeCandidate(const ImVec2& mouseCanvas) const {
        // This is intentionally a bottom-edge-only handle. At the junction of
        // two compact rows it therefore selects the upper node deterministically,
        // avoiding the ambiguous native Bottom/Top overlap altogether.
        const float zoom = std::max(0.001f, ed::GetCurrentZoom());
        const float tolerance = std::max(8.0f, m_resizePadding + 4.0f) / zoom;

        BaseNodeGui* best = nullptr;
        float bestDistance = std::numeric_limits<float>::infinity();
        float bestBottom = -std::numeric_limits<float>::infinity();

        for (FrameNode* frame : m_frameGraph.nodes(m_projection)) {
            if (!frame || !frame->gui || !frame->children.empty() || !frame->drawResize)
                continue;
            if (!isTreeFrame(frame))
                continue;

            const ed::NodeId id = frame->gui->getId();
            const ImVec2 pos = ed::GetNodePosition(id);
            const ImVec2 size = ed::GetNodeSize(id);
            if (size.x <= 0.0f || size.y <= 0.0f)
                continue;

            if (mouseCanvas.x < pos.x - tolerance ||
                mouseCanvas.x > pos.x + size.x + tolerance)
                continue;

            const float bottom = pos.y + size.y;
            const float distance = std::abs(mouseCanvas.y - bottom);
            if (distance > tolerance)
                continue;

            // Nearest bottom edge wins. If two are effectively tied, prefer the
            // lower bottom coordinate, which remains deterministic for nested rows.
            if (!best || distance < bestDistance - 0.001f ||
                (std::abs(distance - bestDistance) <= 0.001f && bottom > bestBottom)) {
                best = frame->gui;
                bestDistance = distance;
                bestBottom = bottom;
            }
        }
        return best;
    }

    void cancelNativeDragDuringTreeResize() {
        // processTreeResize() runs after ed::End(), so imgui-node-editor may
        // already have accepted and processed a native DragAction for the same
        // mouse gesture. Cancel it only if that drag actually contains the exact
        // tree node currently owned by the custom resize. This prevents a stale
        // tree-resize state from ever cancelling an unrelated SOFA child drag.
        if (!m_tree_resize_gui)
            return;

        auto* editor = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor);
        auto* action = editor ? editor->GetCurrentAction() : nullptr;
        auto* drag = action ? action->AsDrag() : nullptr;
        if (!drag)
            return;

        bool containsResizedTreeNode = false;
        for (auto* object : drag->m_Objects) {
            auto* node = object ? object->AsNode() : nullptr;
            if (node && node->m_ID == m_tree_resize_gui->getId()) {
                containsResizedTreeNode = true;
                break;
            }
        }
        if (!containsResizedTreeNode)
            return;

        for (auto* object : drag->m_Objects) {
            if (object)
                object->UpdateDrag(ImVec2(0.0f, 0.0f));
        }

        drag->m_IsActive = false;
        drag->m_Clear = true;
    }

    bool processTreeResize() {
        const ImVec2 mouseCanvas = ed::ScreenToCanvas(ImGui::GetMousePos());

        if (m_tree_resize_gui) {
            // Suppress the native node drag generated by the same mouse gesture.
            // This must happen every frame because node-editor can try to accept a
            // new DragAction again while the button is still held.
            cancelNativeDragDuringTreeResize();

            // Persistent GUI objects normally survive frame-graph rebuilds, but do
            // not keep an interaction alive if its model disappeared meanwhile.
            if (!isKnownNodeActionGui(m_tree_resize_gui)) {
                if (m_resize_gui == m_tree_resize_gui)
                    m_resize_gui = nullptr;
                m_tree_resize_gui = nullptr;
                m_tree_resize_active = false;
                return true;
            }

            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const double deltaY = static_cast<double>(mouseCanvas.y - m_tree_resize_mouse_down.y);
                const double minimumHeight = std::max(1.0, m_tree_resize_gui->getHeaderSize()[1]);
                const double newHeight = std::max(minimumHeight, m_tree_resize_before[1] + deltaY);
                m_tree_resize_gui->resize(m_tree_resize_before[0], newHeight);
                return true;
            }

            finishResizeHistory();
            m_tree_resize_gui = nullptr;
            m_tree_resize_active = false;
            return true;
        }

        // If the editor says a free-positioned node is currently hovered,
        // never let an overlapping tree resize band steal that gesture. Resolve
        // through FrameNode first so presentation-only SOFA child-layout nodes
        // are recognized even when their ID is absent from the model traversal.
        const ed::NodeId hoveredNodeId = ed::GetHoveredNode();
        if (hoveredNodeId) {
            if (const FrameNode* hoveredFrame = findFrameNodeById(hoveredNodeId)) {
                if (!isTreeFrame(hoveredFrame))
                    return false;
            } else if (auto* hoveredAction = findNodeActionGui(hoveredNodeId)) {
                if (auto* hoveredGui = dynamic_cast<BaseNodeGui*>(hoveredAction)) {
                    if (!isTreeGui(hoveredGui))
                        return false;
                }
            }
        }

        BaseNodeGui* hovered = treeBottomResizeCandidate(mouseCanvas);
        if (!hovered)
            return false;

        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            return false;

        // Finish any stale native resize transaction before starting the ASSIST
        // tree-specific one, then keep one immutable reference size/mouse point.
        finishResizeHistory();
        m_tree_resize_gui = hovered;
        m_tree_resize_active = true;
        m_tree_resize_mouse_down = mouseCanvas;
        m_tree_resize_before = hovered->getSize();
        m_resize_gui = hovered;
        m_resize_before = m_tree_resize_before;

        // In case node-editor already accepted a drag during this very frame,
        // cancel it immediately as well.
        cancelNativeDragDuringTreeResize();
        return true;
    }

    void processActions() {
        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
        if (action == NULL) {
            finishDragHistory();
            finishResizeHistory();
            m_last_drag_pos = {0, 0};
            m_grouping_group = nullptr;
            return;
        }

        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            finishResizeHistory();
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto node = a->m_Objects[i]->AsNode();
                if (node==NULL) continue;

                // Resolve the rendered frame first. SOFA child-layout nodes can
                // be presentation-only records whose editor ID/actionGui is not
                // discoverable by walking the core model hierarchy.
                BaseNodeGui* visualGui = nullptr;
                NodeActionGui* actionGui = resolveFrameActionGui(node->m_ID, &visualGui);
                if (!actionGui || !visualGui) continue;

                const FrameNode* dragFrame = findFrameNodeById(node->m_ID);

                // SOFA nodes that own a tree can be represented by a presentation
                // placeholder while attached. That placeholder intentionally has a
                // no-op dragAction(), because structural rows inside the tree must not
                // move independently. The TreeRoot itself, however, is the movable
                // container: dispatch its drag to the real visual GUI so its persistent
                // position follows imgui-node-editor. Detached branches are standalone
                // for the same reason and must also use their real visual GUI.
                const bool moveVisualGui = dragFrame &&
                                           (dragFrame->layout == FrameNodeLayout::TreeRoot || dragFrame->detached);

                BaseNodeGui* stateGui = moveVisualGui
                                            ? visualGui
                                            : dynamic_cast<BaseNodeGui*>(actionGui);
                if (!stateGui) stateGui = visualGui;

                if (!m_drag_before.count(stateGui))
                    m_drag_before[stateGui] = stateGui->getPosition();
                m_drag_active = true;

                const auto prev_pos = visualGui->get_absolute_position();
                const auto cur_pos = ed::GetNodePosition(node->m_ID);

                const Vec2d displacement = Vec2d{
                    cur_pos.x - prev_pos[0],
                    cur_pos.y - prev_pos[1]
                };

                if (moveVisualGui)
                    visualGui->dragAction(this, displacement);
                else
                    actionGui->dragAction(this, displacement);

                if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
                    try_group_or_ungroup(node->m_ID);
                }
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            // SizeAction is special: imgui-node-editor resizes the helper/proxy
            // node created by the GUI resize object, not necessarily the visual
            // FrameNode itself.  Keep the historical pointer-backed lookup here;
            // resolving this ID through EditorFrameGraph makes ordinary canvas
            // nodes and contexts silently stop resizing.
            NodeActionGui* obj = a->m_SizedNode
                                     ? a->m_SizedNode->ID().AsPointer<NodeActionGui>()
                                     : nullptr;
            if (obj) {
                BaseNodeGui* gui = dynamic_cast<BaseNodeGui*>(obj);
                if (gui && isTreeGui(gui)) {
                    // Tree rows are positioned by the renderer every frame, so
                    // native top/bottom resizing fights SetNodePosition().  The
                    // ASSIST-owned bottom-edge handler processTreeResize() owns
                    // those rows instead.
                } else {
                    if (gui && m_resize_gui != gui) {
                        finishResizeHistory();
                        m_resize_gui = gui;
                        m_resize_before = gui->getSize();
                    }
                    obj->resizeAction(this);
                }
            }
        }

        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            const ImGuiIO& io = ImGui::GetIO();
            if (io.MouseReleased[ImGuiMouseButton_Left]) {
                do_group_or_ungroup();
            }
        } else {
            m_grouping_group = nullptr;
        }
    }

    ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }

    inline ax::NodeEditor::Detail::EditorContext* getNodeEditor() {
        return (ax::NodeEditor::Detail::EditorContext*) m_Editor;
    }

    bool show_data_links() { return m_show_data_links; }
    bool show_signals() { return m_show_signals; }
    bool show_tasks() { return m_show_tasks; }

    void try_group_or_ungroup(ed::NodeId id) {
        m_grouping_group = nullptr;
        if (!m_context_view) return;

        for (auto n : m_context_view->getNodes()) {
            if(auto g = dynamic_cast<core::GroupNode*>(n)) {
                ContextNodeGui * group_gui = NodeEditor::toGui<ContextNodeGui>(g);
                if (!group_gui) continue;

                auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
                m_grouping_group = group_gui->can_group(id, pos, this);
                if (m_grouping_group) return; //already find in childs of the group
            }
        }
    }

    void do_group_or_ungroup() {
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

        // m_grouping_group is transient interaction state. Never dereference it
        // unless it still belongs to the current model hierarchy.
        if (m_grouping_group && !isKnownNodeActionGui(m_grouping_group))
            m_grouping_group = nullptr;

        if(m_grouping_group) {
            new_context = m_grouping_group->getNodeContext();
            move_back_nodes = new_context && new_context->getNodes().empty();
            new_context_pos = ed::GetNodePosition(m_grouping_group->getId());
            new_context_pos.y += m_grouping_group->getHeaderSize()[1];
        } else {
            new_context = m_context_view;
        }

        if (!new_context) {
            m_grouping_group = nullptr;
            m_drag_before.clear();
            m_drag_active = false;
            return;
        }

        std::unordered_set<core::BaseNode*> selectedNodes;
        for (unsigned i=0;i<selectedNodesId.size();i++) {
            NodeActionGui * act = findNodeActionGui(selectedNodesId[i]);
            if (!act || act == m_grouping_group) continue;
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
        struct MoveState { core::BaseNode* node; core::ContainerContext* beforeContext; Vec2d beforePosition; };
        std::vector<MoveState> before_states;
        for (auto* n : move_nodes)
            if (auto* gui = NodeEditor::toGui(n))
                before_states.push_back({n, n->getContainerContext(),
                                         m_drag_before.count(gui) ? m_drag_before[gui] : gui->getPosition()});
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

        struct FullMoveState { core::BaseNode* node; core::ContainerContext* beforeContext;
            Vec2d beforePosition; core::ContainerContext* afterContext; Vec2d afterPosition; };
        std::vector<FullMoveState> moves;
        for (auto& state : before_states)
            if (auto* gui = NodeEditor::toGui(state.node))
                moves.push_back({state.node, state.beforeContext, state.beforePosition,
                                 state.node->getContainerContext(), gui->getPosition()});
        if (!moves.empty()) record({
                [moves]() { for (auto& s : moves) { s.beforeContext->moveNode(s.node); NodeEditor::toGui(s.node)->setPosition(s.beforePosition); } },
                [moves]() { for (auto& s : moves) { s.afterContext->moveNode(s.node); NodeEditor::toGui(s.node)->setPosition(s.afterPosition); } }
            });
        m_drag_before.clear();
        m_drag_active = false;

        m_grouping_group=NULL;
    }

    bool & get_show_flow() { return m_show_flow; }
    bool & get_save_view() { return m_save_view; }
    bool & get_show_data_links() { return m_show_data_links; }
    bool & get_show_signals() { return m_show_signals; }
    bool & get_show_tasks() { return m_show_tasks; }
    bool & get_show_widget() { return m_show_widget; }
    Vec4f & get_task_color() override { return m_task_color; }
    Vec4f & get_data_color() override { return m_data_color; }
    Vec4f & get_group_color() override { return m_group_color; }
    Vec4f & get_block_color() override { return m_block_color; }

    float & get_resizePadding() override { return m_resizePadding; }

    bool get_show_external() override { return d_show_external.getValue(); }
    void set_show_external(bool b) override { d_show_external.setValue(b); }


    ContextNodeGui * getGroupingGroup() override { return m_grouping_group;}

    MenuNodeView * getMenu() { return &m_menu; }

    const std::unordered_set<LinkGui * > & getLinks() { return NodeEditor::getContext()->m_links; }

    void draw_tool_tip(core::Allocator * t,std::function<void()> d) override {
        if (m_tooltip) m_tooltip->del_delete_callback(this);

        m_tooltip = t;
        m_draw_tool_tip = d;

        m_tooltip->add_delete_callback(this,[this]() {
            m_tooltip->del_delete_callback(this);
            m_tooltip = NULL;
        });
    }

    void setContext(core::ContainerContext* context) override {
        m_context_view = context;
        m_change_context = true;
    }

    core::ContainerContext* getContext() override { return m_context_view; }

    void setExpanded(ContextNodeGui* context, bool expanded) override {
        if (!context || context->isExpanded() == expanded) return;
        const bool before = context->isExpanded();
        if (expanded) context->expand(); else context->shrink();
        record({[context, before]() { before ? context->expand() : context->shrink(); },
                [context, expanded]() { expanded ? context->expand() : context->shrink(); }});
    }

    inline Vec2d getOrigin() {
        if(auto context = dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
            auto gui = NodeEditor::toGui(context);
            return gui->get_absolute_position() + Vec2d{0, gui->getHeaderSize()[1]};
        }
        return {0, 0};
    }

private:
    struct HistoryEntry { std::function<void()> undo, redo; };

    void record(HistoryEntry entry) {
        if (m_replaying) return;
        m_history.resize(m_history_cursor);
        m_history.push_back(std::move(entry));
        m_history_cursor = m_history.size();
    }

    void undo() {
        if (!m_history_cursor) return;
        m_replaying = true;
        m_history[--m_history_cursor].undo();
        m_replaying = false;
    }

    void redo() {
        if (m_history_cursor >= m_history.size()) return;
        m_replaying = true;
        m_history[m_history_cursor++].redo();
        m_replaying = false;
    }

    static BaseSocket* socketFor(core::BaseConnectable* connectable, SocketType type) {
        auto* pin = NodeEditor::toPinGui(connectable);
        if (!pin) return nullptr;
        if (type == INPUT)
            if (auto* input = dynamic_cast<InputPin*>(pin)) return input->getInSocket();
        if (type == OUTPUT)
            if (auto* output = dynamic_cast<OutputPin*>(pin)) return output->getOutSocket();
        return nullptr;
    }

    static void connectEndpoints(core::BaseConnectable* a, SocketType at,
                                 core::BaseConnectable* b, SocketType bt) {
        auto* sa = socketFor(a, at); auto* sb = socketFor(b, bt);
        if (!sa || !sb) return;
        sa->connect(sb); sb->connect(sa);
    }

    static void disconnectEndpoints(core::BaseConnectable* a, SocketType at,
                                    core::BaseConnectable* b, SocketType bt) {
        auto* sa = socketFor(a, at); auto* sb = socketFor(b, bt);
        if (!sa || !sb) return;
        auto links = sa->get_raw_links();
        for (auto& link : links) {
            if ((link->getInputSocket() == sa && link->getOutputSocket() == sb)
                || (link->getInputSocket() == sb && link->getOutputSocket() == sa)) {
                link->disconnect(); return;
            }
        }
    }

    void recordConnection(BaseSocket* a, BaseSocket* b, bool creation) {
        if (!a || !b) return;
        auto* ac = a->getConnectable(); auto* bc = b->getConnectable();
        auto at = a->type(); auto bt = b->type();
        HistoryEntry entry{
            [=]() { creation ? disconnectEndpoints(ac, at, bc, bt) : connectEndpoints(ac, at, bc, bt); },
            [=]() { creation ? connectEndpoints(ac, at, bc, bt) : disconnectEndpoints(ac, at, bc, bt); }
        };
        record(std::move(entry));
    }

    void finishDragHistory() {
        if (!m_drag_active) return;
        std::vector<std::pair<BaseNodeGui*, std::pair<Vec2d, Vec2d>>> moved;
        for (auto& [gui, before] : m_drag_before) {
            auto after = gui->getPosition();
            if (before != after) moved.push_back({gui, {before, after}});
        }
        if (!moved.empty()) record({
                [moved]() { for (auto& e : moved) e.first->setPosition(e.second.first); },
                [moved]() { for (auto& e : moved) e.first->setPosition(e.second.second); }
            });
        m_drag_before.clear(); m_drag_active = false;
    }

    void finishResizeHistory() {
        if (!m_resize_gui) return;
        auto* gui = m_resize_gui;
        auto before = m_resize_before;
        auto after = gui->getSize();
        if (before != after) record({
                [gui, before]() { gui->resize(before[0], before[1]); },
                [gui, after]() { gui->resize(after[0], after[1]); }
            });
        m_resize_gui = nullptr;
    }

    BaseSocket * m_startLinkPin;
    BaseSocket * m_endLinkPin;
    bool m_change_context;

    ax::NodeEditor::EditorContext* m_Editor;

    unsigned m_reset_view_later;
    bool m_save_view;
    bool m_show_data_links;
    bool m_show_signals;
    bool m_show_tasks;
    bool m_show_widget;
    bool m_show_flow;
    std::unordered_set<LinkGui*> m_user_delete_link;

    Vec4f m_task_color;
    Vec4f m_data_color;
    Vec4f m_group_color;
    Vec4f m_block_color;

    float m_resizePadding;

    MenuNodeView m_menu;

    std::string m_buffer;

    ImVec2 openPopupPosition;
    ed::NodeId m_contextNodeId;
    ed::PinId m_contextPinId;

    ContextNodeGui * m_grouping_group;
    core::ContainerContext * m_context_view;
    GraphProjection m_projection;
    ImVec2 m_last_drag_pos = {0, 0};
    std::vector<HistoryEntry> m_history;
    std::size_t m_history_cursor = 0;
    bool m_replaying = false;
    bool m_drag_active = false;
    std::map<BaseNodeGui*, Vec2d> m_drag_before;
    BaseNodeGui* m_resize_gui = nullptr;
    Vec2d m_resize_before{0, 0};
    BaseNodeGui* m_tree_resize_gui = nullptr;
    bool m_tree_resize_active = false;
    ImVec2 m_tree_resize_mouse_down{0, 0};
    Vec2d m_tree_resize_before{0, 0};

    core::Allocator * m_tooltip;
    std::function<void()> m_draw_tool_tip;
    EditorFrameGraph m_frameGraph;
    std::unordered_set<std::uintptr_t> m_drawnNodeIds, m_drawnPinIds, m_drawnLinkIds;

    double m_menuaction_height = 0;
};



}

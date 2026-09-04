#pragma once

#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

class ContextNodeGui : public BaseNodeGui, public virtual ExpandableNodeGui {
public:

    ContextNodeGui(core::BaseNodeContext * node);

    void draw(BaseNodeViewer* fw) override;

    virtual void draw_nodes(BaseNodeViewer *fw, Vec2d offset = {0, 0});

    inline float drawHeader(BaseNodeViewer *fw, float size) {
        if (auto* interface = dynamic_cast<core::BaseInterfaceContainer*>(m_node)) {
            ImVec2 posc = ImGui::GetCursorPos();
            ImGui::SetCursorPosX(posc.x + size - PIN_ICON_SIZE - 10);
            auto pin = NodeEditor::toPinGui(interface->getDataInterface());
            pin->draw(fw,0);
            ImGui::SetCursorPos(posc);
        }

        return doDrawHeader(size, getName());
    }
    
    void renderWidget(int tabs_y, BaseNodeViewer * fw) override {
        if (!isExpanded()) return;
        for (auto node : getNodeContext()->getNodes()) {
            auto gui = NodeEditor::toGui(node);
            gui->renderWidget(tabs_y,fw);
        }
    }

    virtual Vec4f getColor(BaseNodeViewer * fw) = 0;

    void fit_size_to_childs(BaseNodeViewer * fw);

    void resizeAction(BaseNodeViewer * fw) override;

    void get_links(std::unordered_set<LinkGui*> & links) override;

    Iterable<BaseSocket> input_sockets() override;

    Iterable<BaseSocket> output_sockets() override;

    Iterable<BaseSocket> all_input_sockets();

    Iterable<BaseSocket> all_output_sockets();

    // provide a default behavior, override this function to disable the grouping capabilities or specifying filter.
    virtual ContextNodeGui * can_group(ax::NodeEditor::NodeId id, ImVec2 pos,  NodeView * fw) {
        if (getId() == id) return NULL;

        Vec2d const& size = p_size.getValue();

        auto ap = get_absolute_position();
        auto g_pos = ImVec2(ap[0], ap[1]);
        auto g_sz = ImVec2(size[0],size[1]);

        if (pos[0]<g_pos.x) return NULL;
        if (pos[0]>g_pos.x+g_sz.x) return NULL;
        if (pos[1]<g_pos.y) return NULL;
        if (pos[1]>g_pos.y+g_sz.y) return NULL;

        for (auto n : getNodeContext()->getNodes()) {
            auto gui = NodeEditor::toGui(n);
            if (ContextNodeGui* g = dynamic_cast<ContextNodeGui*>(gui)) {
                auto res = g->can_group(id, pos, fw);
                if (res) return res;
            }
        }

        return this;
    }

    inline core::BaseNodeContext * getNodeContext() const { return m_node; }
    
    inline bool was_double_clicked() { return m_was_double_clicked; }

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        m_was_double_clicked = true; 
        ed::DeselectNode(m_ID); 
    }

    void draw_context_input_pin_icons(BaseNodeViewer * fw, ImVec2 pos);
    void draw_context_input_pin_anchor(ImVec2 pos);
    void draw_context_output_pin_icons(BaseNodeViewer *fw, ImVec2 pos);
    void draw_context_output_pin_anchor(ImVec2 pos);

    std::pair<Vec2d, Vec2d> compute_child_bounding_box();

    ed::NodeId getId() const override { return m_ID; }

    const std::type_info & getOwnerType() override { return typeid(*m_node); }

    const char * getName() const override { return m_node->getName(); }

    core::ContainerContext * getContext() const override { return m_node->getParent(); }


private:

    void drawPins(BaseNodeViewer * fw);

    template<typename ProxyIterable>
    void draw_context_pin_icons(BaseNodeViewer * fw, ImVec2 & pos, ProxyIterable const& proxies) {
        constexpr float spacing_y = 25.0f; // espace vertical entre les nœuds

        for (auto node : proxies) {
            auto pin = NodeEditor::toPinGui<BaseExternalNodePin>(node);
            if (!pin) continue;
            // skip over proxies which are contained in a multiplexer, multiplexer are not BaseProxy
            if(auto prox = dynamic_cast<core::BaseProxy*>(node); prox && prox->isMultiplex()) continue;

            ImGui::SetCursorScreenPos(pos);

            ImGui::PushID((int)pos.x + (int)pos.y);
            ImGui::BeginChild("", ImVec2(24.f, 24.f), ImGuiChildFlags_None, ImGuiWindowFlags_NoInputs);
                pin->drawIcon();
            ImGui::EndChild();
            ImGui::PopID();

            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
                fw->draw_tool_tip(m_node,[node, pin](){
                    ImGui::Text("%s", pin->getName());

                    ImGui::SeparatorText("Connected outside this context");

                    if(auto prox = dynamic_cast<core::BaseMultiplexProxy*>(node)) {
                        ImGui::Text("External connection details are unavailable for multiplexed pins.");
                        return;
                    }

                    for(auto outside_node : pin->getExternalSocket()->getConnectable()->connectedTo()) {
                        ImGui::Text("%s", outside_node->getName());
                    }
                });
            }

            pos[1] += spacing_y;
        }
    }

    template<typename ProxyIterable>
    void draw_context_pin_anchor(ImVec2 & pos, ProxyIterable const& proxies, ed::PinKind const& pin_kind) {
        constexpr float spacing_y = 25.0f; // espace vertical entre les nœuds

        for (auto node : proxies) {
            auto pin = NodeEditor::toPinGui<BaseExternalNodePin>(node);
            if (!pin) continue;
            // skip over proxies which are contained in a multiplexer, multiplexer are not BaseProxy
            if(auto prox = dynamic_cast<core::BaseProxy*>(node); prox && prox->isMultiplex()) continue;

            ed::PushStyleVar(ed::StyleVar_NodePadding,ImVec4(0, 0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);

            int fake_id = pos.x + pos.y;
            ed::BeginNode(fake_id);
                auto np = ed::ScreenToCanvas(pos);
                ed::SetNodePosition(fake_id, np);
                
                ed::BeginPin(pin->getInternalSocket()->getId(), pin_kind);
                    ImGui::Dummy({1, 1});
                ed::EndPin();
            ed::EndNode();
            ImGui::PopStyleVar();
            ed::PopStyleVar(1);

            pos[1] += spacing_y;
        }
    }

    Vec2d draw_external_pins(BaseNodeViewer * fw);

    void drawExportedFakeNodes(BaseNodeViewer* fw);
    
    void doResizeAction(BaseNodeViewer *fw, Vec2d min_box, Vec2d max_box);

private:
    ed::NodeId m_ID;
    bool m_was_double_clicked;
    core::BaseNodeContext * m_node;
    ResizeAreaGui m_resize;
};

} // namespace assist::visual

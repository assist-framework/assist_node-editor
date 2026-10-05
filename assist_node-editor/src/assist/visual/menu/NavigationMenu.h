#pragma once
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <unordered_set>
#include <algorithm>
#include <utility>
#include <cmath>

#include <node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/nodes/BaseNodeContext.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/ImGuiCompat.h>
#include <assist/visual/menu/FrameNavigationTree.h>

namespace assist::visual::menu {

// Same save-status palette/semantics as the OpenGL inspector, kept in root
// InternalData so it remains configurable without coupling this plugin to GL.
class NodeEditorInsightDataStyle : public core::InternalData {
public:
    Params<Vec4f> d_saved_color;
    Params<Vec4f> d_not_saved_color;

    NodeEditorInsightDataStyle()
        : d_saved_color(_init(Vec4f(0.20f, 0.78f, 0.32f, 1.0f), "savedDataColor", "Saved Data status dot."))
        , d_not_saved_color(_init(Vec4f(0.85f, 0.20f, 0.20f, 1.0f), "notSavedDataColor", "NO_SAVE Data status dot."))
    {}
};

class NavigationMenu : public BaseMenuNodeEditor {
public:
    NavigationMenu()
        : m_show_debug(false), m_tree_height(360.0f), m_bottom_height(220.0f) {}

    void draw(BaseNodeViewer * view) override {
        bool b = view->get_show_external();
        if (ImGui::Checkbox("Show external pins", &b)) view->set_show_external(b);

        if (ImGui::Button("Fit all nodes")) ed::NavigateToContent();
        ImGui::SameLine();
        if (ImGui::Button("Fit selection")) ed::NavigateToSelection(true);

        auto* ctx = view->getContext();
        if (ImGui::Button("Automatic layout")) NodeEditor::update_layout(ctx);
        ImGui::SameLine();
        ImGui::Checkbox("Show diagnostics", &m_show_debug);
        ImGui::Separator();

        BaseNodeGui* selected = selectedGui();
        if (!selected) {
            ImGui::BeginChild("NodeNavigationTree", ImGui::GetContentRegionAvail(), true);
            drawNavigation(view);
            ImGui::EndChild();
            return;
        }

        const float available = ImGui::GetContentRegionAvail().y;
        if (available > 0.0f) {
            const float usable = std::max(0.0f, available - 5.0f);
            if (m_tree_height + m_bottom_height > usable && usable > 0.0f) {
                const float ratio = (m_tree_height + m_bottom_height) > 0.0f
                                  ? m_tree_height / (m_tree_height + m_bottom_height) : 0.62f;
                m_tree_height = usable * ratio;
                m_bottom_height = usable - m_tree_height;
            }
        }

        visual::Splitter("##NavigationInspectorSplitter", false, 4.0f,
                         &m_tree_height, &m_bottom_height, 140.0f, 100.0f);
        m_bottom_height = std::max(100.0f, ImGui::GetContentRegionAvail().y - m_tree_height - 5.0f);

        ImGui::BeginChild("NodeNavigationTree", ImVec2(ImGui::GetContentRegionAvail().x - 2.0f, m_tree_height), true,
                          ImGuiWindowFlags_HorizontalScrollbar);
        drawNavigation(view);
        ImGui::EndChild();

        ImGui::BeginChild("NodeNavigationInspector", ImVec2(ImGui::GetContentRegionAvail().x - 2.0f, m_bottom_height), true,
                          ImGuiWindowFlags_HorizontalScrollbar);
        drawSelection(view, selected);
        ImGui::EndChild();
    }

    const char * name() const override { return "Navigation"; }

private:
    std::string m_filter;
    bool m_show_debug;
    float m_tree_height;
    float m_bottom_height;

    static NodeEditorInsightDataStyle* dataStyle() {
        auto* root = core::RootContext::getRootContext();
        return root ? root->internalData().get_or_create<NodeEditorInsightDataStyle>() : nullptr;
    }

    static ImVec4 toImGuiColor(const Vec4f& c) { return ImVec4(c[0], c[1], c[2], c[3]); }
    static ImVec4 savedColor() { return dataStyle() ? toImGuiColor(dataStyle()->d_saved_color.getValue()) : ImVec4(.20f,.78f,.32f,1); }
    static ImVec4 notSavedColor() { return dataStyle() ? toImGuiColor(dataStyle()->d_not_saved_color.getValue()) : ImVec4(.85f,.20f,.20f,1); }

    static BaseNodeGui* selectedGui() {
        std::vector<ed::NodeId> ids(static_cast<std::size_t>(std::max(0, ed::GetSelectedObjectCount())));
        const int n = ids.empty() ? 0 : ed::GetSelectedNodes(ids.data(), static_cast<int>(ids.size()));
        for (int i = n - 1; i >= 0; --i) {
            const ed::NodeId id = ids[static_cast<std::size_t>(i)];
            ImRect liveBounds{};
            if (!ed::GetNodeBounds(id, &liveBounds)) continue;
            auto* action = id.AsPointer<NodeActionGui>();
            if (auto* gui = dynamic_cast<BaseNodeGui*>(action)) return gui;
        }
        return nullptr;
    }

    static core::BaseNode* modelForGui(BaseNodeGui* gui) {
        if (auto* general = dynamic_cast<GeneralNodeGui*>(gui)) return general->getNode();
        if (auto* context = dynamic_cast<ContextNodeGui*>(gui)) return context->getNodeContext();
        return nullptr;
    }

    static bool editVec2(const char* label, Params<Vec2d>& param, float speed = 1.0f) {
        const Vec2d value = param.getValue();
        float v[2] = {static_cast<float>(value[0]), static_cast<float>(value[1])};
        if (!ImGui::DragFloat2(label, v, speed)) return false;
        param.setValue(Vec2d(v[0], v[1]));
        return true;
    }

    static void drawFrameParameters(BaseNodeGui* gui) {
        if (!gui) return;
        bool visible = gui->p_visible.getValue();
        if (ImGui::Checkbox("Visible", &visible)) gui->p_visible.setValue(visible);
        editVec2("Position", gui->p_position);
        editVec2("Size", gui->p_size);
        std::string tag = gui->p_tag.getValue();
        if (ImGui::InputText("Tag", &tag)) gui->p_tag.setValue(tag);
        static const char* layouts[] = {"No layout", "Child canvas", "Tree root", "Tree branch", "Tree leaf"};
        int layout = static_cast<int>(std::min<unsigned>(gui->p_layout.getValue(), 4u));
        if (ImGui::Combo("Layout", &layout, layouts, 5)) gui->p_layout.setValue(static_cast<unsigned>(layout));
        if (auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui)) {
            bool expanded = expandable->isExpanded();
            if (ImGui::Checkbox("Expanded", &expanded)) { if (expanded) expandable->expand(); else expandable->shrink(); }
        }
        if (ImGui::TreeNodeEx("Projection positions", ImGuiTreeNodeFlags_DefaultOpen)) {
            bool dataInit = gui->p_data_position_initialized.getValue();
            if (ImGui::Checkbox("Data initialized", &dataInit)) gui->p_data_position_initialized.setValue(dataInit);
            editVec2("Data position", gui->p_data_position);
            bool signalInit = gui->p_signal_position_initialized.getValue();
            if (ImGui::Checkbox("Signals initialized", &signalInit)) gui->p_signal_position_initialized.setValue(signalInit);
            editVec2("Signals position", gui->p_signal_position);
            ImGui::TreePop();
        }
        const Vec2d absolute = gui->get_absolute_position();
        ImGui::TextDisabled("Absolute: %.1f, %.1f", absolute[0], absolute[1]);
        ImGui::TextDisabled("Header: %.1f x %.1f", gui->getHeaderSize()[0], gui->getHeaderSize()[1]);
    }

    static void toggleSaved(core::BaseData* data) {
        if (!data) return;
        if (data->hasFlag(core::BaseData::NO_SAVE)) data->delFlag(core::BaseData::NO_SAVE);
        else data->addFlag(core::BaseData::NO_SAVE);
    }

    static void drawData(core::BaseData* data) {
        if (!data) return;
        ImGui::PushID(data);
        bool opened = false;
        const float statusWidth = ImGui::GetFrameHeight();
        if (ImGui::BeginTable("##data_row", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings)) {
            ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##status", ImGuiTableColumnFlags_WidthFixed, statusWidth);
            ImGui::TableNextRow();

            const ImVec4 accent = ed::GetStyle().Colors[ed::StyleColor_SelNodeBorder];
            ImVec4 rowBg(accent.x * 0.20f + 0.08f,
                         accent.y * 0.20f + 0.09f,
                         accent.z * 0.20f + 0.12f,
                         0.30f);
            ImGui::TableSetBgColor(
                ImGuiTableBgTarget_RowBg0,
                ImGui::ColorConvertFloat4ToU32(rowBg));

            ImGui::TableSetColumnIndex(0);
            opened = ImGui::TreeNodeEx("##data", ImGuiTreeNodeFlags_OpenOnArrow |
                                                 ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                 ImGuiTreeNodeFlags_SpanAvailWidth |
                                                 ImGuiTreeNodeFlags_NoTreePushOnOpen,
                                       "%s", data->getName());
            ImGui::TableSetColumnIndex(1);
            const float diameter = std::max(8.0f, ImGui::GetFontSize() * 0.58f);
            const float hit = std::max(diameter + 6.0f, ImGui::GetTextLineHeight());
            const float x = ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x-hit)*0.5f);
            ImGui::SetCursorPosX(x);
            bool saved = !data->hasFlag(core::BaseData::NO_SAVE);
            if (ImGui::InvisibleButton("##save", ImVec2(hit, hit))) { toggleSaved(data); saved = !saved; }
            const ImVec4 c = saved ? savedColor() : notSavedColor();
            const ImVec2 mn=ImGui::GetItemRectMin(), mx=ImGui::GetItemRectMax();
            const ImVec2 center((mn.x+mx.x)*0.5f,(mn.y+mx.y)*0.5f);
            ImGui::GetWindowDrawList()->AddCircleFilled(center, diameter*0.5f, ImGui::ColorConvertFloat4ToU32(c), 16);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip(saved ? "Saved in scene - click to set NO_SAVE" : "NO_SAVE - click to save this Data");
            ImGui::EndTable();
        }
        if (opened) {
            ImGui::Indent(ImGui::GetTreeNodeToLabelSpacing());
            ImGui::PushItemWidth(-1.0f);
            if (auto* widget = visual::get_widget(data)) widget->draw();
            else { const std::string value=data->getValueString(); if (!value.empty()) ImGui::TextWrapped("%s",value.c_str()); else ImGui::TextDisabled("No widget/value available."); }
            ImGui::PopItemWidth();
            ImGui::Unindent(ImGui::GetTreeNodeToLabelSpacing());
        }
        ImGui::PopID();
    }

    static void drawDataTab(core::BaseNode* model) {
        if (!model) { ImGui::TextDisabled("No model selected."); return; }
        bool any=false;
        std::unordered_set<core::BaseData*> seen;
        auto add = [&](core::BaseData* data) {
            if (!data || !seen.insert(data).second) return;
            drawData(data);
            any = true;
        };

        add(dynamic_cast<core::BaseData*>(model));
        for (auto* p : model->getParams()) add(p);

        if (auto* links = dynamic_cast<core::BaseLinkContainer*>(model)) {
            for (auto* data : links->getDataIn()) add(data);
            for (auto* data : links->getDataOut()) add(data);
        }

        if (auto* context = dynamic_cast<core::BaseNodeContext*>(model)) {
            for (auto* proxy : context->inputProxies())
                if (proxy) add(dynamic_cast<core::BaseData*>(proxy->getConnectable()));
            for (auto* proxy : context->outputProxies())
                if (proxy) add(dynamic_cast<core::BaseData*>(proxy->getConnectable()));
        }

        if (!any) ImGui::TextDisabled("No Data/Params/DataIn/DataOut on this node.");
    }

    void drawSelection(BaseNodeViewer* view, BaseNodeGui* gui) {
        if (!gui) return;
        ImGui::TextUnformatted(gui->getName());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", core::helper::NameDecoder::decodeClassName(gui->getOwnerType()).c_str());
        ImGui::Separator();
        if (!ImGui::BeginTabBar("##NodeInspectorTabs")) return;
        if (ImGui::BeginTabItem("Data")) {
            if (auto* model = modelForGui(gui)) drawDataTab(model);
            else gui->drawTreeMenu(view);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Frame")) { drawFrameParameters(gui); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }

    bool match_filter(BaseNodeGui * node) {
        if (m_filter.empty()) return true;
        const auto filter = to_lower(m_filter);
        return to_lower(node->getName()).find(filter) != std::string::npos ||
               to_lower(node->getClassName()).find(filter) != std::string::npos;
    }

    bool nodeOrDescendantMatches(core::BaseNode* model) {
        if (!model) return false;
        if (auto* gui = NodeEditor::toGui(model); gui && match_filter(gui)) return true;
        if (auto* context = dynamic_cast<core::BaseNodeContext*>(model))
            for (auto* child : context->getNodes()) if (nodeOrDescendantMatches(child)) return true;
        return false;
    }

    bool frameOrDescendantMatches(FrameNode* frame) {
        return FrameNavigationTree::matches(frame, [this](BaseNodeGui* gui) {
            return gui && match_filter(gui);
        });
    }

    void drawNavigation(BaseNodeViewer* view) {
        ImGui::InputText("Filter", &m_filter);
        if (!m_filter.empty()) ImGui::SetNextItemOpen(true);
        if (!ImGui::BeginTable("##node_tree", 2, ImGuiTableFlags_NoSavedSettings)) return;
        ImGui::TableSetupColumn("##node", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("##eye", ImGuiTableColumnFlags_WidthFixed, 22.0f);

        auto* graph = NodeEditor::getActiveFrameGraph();
        if (auto* context = view ? view->getContext() : nullptr) {
            for (auto* model : context->getNodes()) {
                if (!model) continue;
                if (graph) {
                    if (FrameNode* frame = graph->findNode(model)) {
                        if (frameOrDescendantMatches(frame))
                            drawNavigationFrame(view, frame);
                        continue;
                    }
                }

                // Compatibility fallback for a model that has no presentation
                // record in the current frame. Normal navigation still works,
                // while SOFA uses the frame hierarchy above.
                if (nodeOrDescendantMatches(model))
                    drawNavigationNode(view, model);
            }
        }
        ImGui::EndTable();
    }

    void drawNavigationFrame(BaseNodeViewer* view, FrameNode* frame) {
        if (!frame || !frame->gui) return;
        BaseNodeGui* node = frame->gui;
        const auto match = [this](BaseNodeGui* gui) { return gui && match_filter(gui); };
        bool hasChildren = false;
        for (FrameNode* child : frame->children) {
            if (child && child->gui && FrameNavigationTree::matches(child, match)) {
                hasChildren = true;
                break;
            }
        }
        const bool visible = node->p_visible.getValue();
        const ed::NodeId id = FrameNavigationTree::displayId(frame);

        ImGui::PushID(node);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGuiTreeNodeFlags flags=ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                 ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (id && ed::IsNodeSelected(id)) flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        const bool open=ImGui::TreeNodeEx("##node",flags,"%s",node->getName());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            FrameNavigationTree::reveal(view, frame);

        ImGui::TableSetColumnIndex(1);
        if (drawEyeButton(visible)) node->p_visible.setValue(!visible);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip(visible ? "Hide node" : "Show node");

        if (hasChildren && open) {
            FrameNavigationTree::drawChildren(frame, match, [&](FrameNode* child) {
                drawNavigationFrame(view, child);
            });
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    void drawNavigationNode(BaseNodeViewer* view, core::BaseNode* model) {
        if (!model) return;
        auto* node=NodeEditor::toGui(model); if (!node) return;
        auto* context=dynamic_cast<core::BaseNodeContext*>(model);
        bool hasChildren=context && !context->getNodes().empty();
        bool visible=node->p_visible.getValue();

        ImGui::PushID(node);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGuiTreeNodeFlags flags=ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                 ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (ed::IsNodeSelected(node->getId())) flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        const bool open=ImGui::TreeNodeEx("##node",flags,"%s",node->getName());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
            if (view) view->revealNode(model);
        }

        ImGui::TableSetColumnIndex(1);
        if (drawEyeButton(visible)) node->p_visible.setValue(!visible);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip(visible ? "Hide node" : "Show node");

        if (hasChildren && open) {
            for (auto* child:context->getNodes())
                if (nodeOrDescendantMatches(child)) drawNavigationNode(view, child);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    static bool drawEyeButton(bool visible) {
        const float h=ImGui::GetTextLineHeight(); const ImVec2 size(18.0f,h+2.0f); const ImVec2 p=ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##visibility",size); const bool clicked=ImGui::IsItemClicked();
        ImDrawList* dl=ImGui::GetWindowDrawList(); const ImU32 col=ImGui::GetColorU32(visible?ImGuiCol_Text:ImGuiCol_TextDisabled);
        const ImVec2 c(p.x+size.x*.5f,p.y+size.y*.5f); const float rx=size.x*.38f,ry=size.y*.22f;
        dl->AddBezierCubic({c.x-rx,c.y},{c.x-rx*.45f,c.y-ry*1.6f},{c.x+rx*.45f,c.y-ry*1.6f},{c.x+rx,c.y},col,1.4f);
        dl->AddBezierCubic({c.x-rx,c.y},{c.x-rx*.45f,c.y+ry*1.6f},{c.x+rx*.45f,c.y+ry*1.6f},{c.x+rx,c.y},col,1.4f);
        if (visible) dl->AddCircleFilled(c,std::max(2.0f,ry*.55f),col,12); else dl->AddLine({c.x-rx*.9f,c.y+ry*1.5f},{c.x+rx*.9f,c.y-ry*1.5f},col,1.6f);
        return clicked;
    }

    void drawInNodeED(BaseNodeViewer * fw) override {
        if (m_show_debug)
            drawDebug(fw->getContext());
    }

    void drawDebug(core::ContainerContext* ctx) {
        if (!ctx) return;

        ImDrawList* dl = ImGui::GetWindowDrawList();;

        auto subgraphs = UpdateLayout::buildPreparedSubGraphs(ctx);

        for (const auto& sg : subgraphs)
        {
            for (auto* n : sg.nodes)
            {
                if (!n) continue;

                const auto pos = n->getPosition();
                const auto size = UpdateLayout::getNodeSize(n);
                const ImVec2 p0 = ed::CanvasToScreen(ImVec2(pos[0], pos[1]));
                const ImVec2 p1 = ed::CanvasToScreen(
                    ImVec2(pos[0] + size[0], pos[1] + size[1]));

                imgui_compat::addRect(
                    dl,
                    p0,
                    p1,
                    IM_COL32(255, 0, 0, 255),
                    0.0f,
                    ImDrawFlags_None,
                    2.0f);
            }

            for (auto& [src, dst] : sg.links)
            {
                if (!src || !dst) continue;

                const auto pA = src->getPosition();
                const auto pB = dst->getPosition();
                const auto sizeA = UpdateLayout::getNodeSize(src);
                const auto sizeB = UpdateLayout::getNodeSize(dst);

                const ImVec2 a = ed::CanvasToScreen(ImVec2(
                    pA[0] + sizeA[0] * 0.5f,
                    pA[1] + sizeA[1] * 0.5f));
                const ImVec2 b = ed::CanvasToScreen(ImVec2(
                    pB[0] + sizeB[0] * 0.5f,
                    pB[1] + sizeB[1] * 0.5f));

                dl->AddLine(
                            a,
                            b,
                            IM_COL32(255, 0, 0, 255),
                            2.0f
                            );

                ImVec2 dir(b.x - a.x, b.y - a.y);
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
                if (len > 0.0001f)
                {
                    dir.x /= len;
                    dir.y /= len;

                    ImVec2 perp(-dir.y, dir.x);

                    float arrowSize = 10.0f;

                    ImVec2 tip = b;
                    ImVec2 left = ImVec2(
                                b.x - dir.x * arrowSize + perp.x * arrowSize * 0.5f,
                                b.y - dir.y * arrowSize + perp.y * arrowSize * 0.5f
                                );
                    ImVec2 right = ImVec2(
                                b.x - dir.x * arrowSize - perp.x * arrowSize * 0.5f,
                                b.y - dir.y * arrowSize - perp.y * arrowSize * 0.5f
                                );

                    dl->AddTriangleFilled(tip, left, right, IM_COL32(255, 0, 0, 255));
                }
            }
        }
    }

};

}

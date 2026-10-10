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
#include <assist/visual/inspector/DataInspector.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/navigation/NavigationRow.h>

namespace assist::visual::menu {

class NavigationMenu : public BaseMenuNodeEditor {
public:
    NavigationMenu()
        : m_show_debug(false), m_tree_height(360.0f), m_bottom_height(220.0f),
          m_inspected_gui(nullptr), m_last_canvas_selection(ed::NodeId::Invalid) {}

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

        syncInspectionFromCanvas();
        BaseNodeGui* selected = inspectedGui();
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
    BaseNodeGui* m_inspected_gui;
    ed::NodeId m_last_canvas_selection;

    static std::string nodeTypeLabel(BaseNodeGui* node) {
        return node ? core::helper::NameDecoder::decodeClassName(node->getOwnerType()) : std::string();
    }

    static void drawNodeTypeLabel(BaseNodeGui* node, bool isBlock) {
        if (!node) return;
        const std::string type = nodeTypeLabel(node);
        visual::draw_navigation_type_label(node->getName(), type.c_str(), isBlock);
    }

    static std::pair<BaseNodeGui*, ed::NodeId> canvasSelectedGui() {
        std::vector<ed::NodeId> ids(static_cast<std::size_t>(std::max(0, ed::GetSelectedObjectCount())));
        const int n = ids.empty() ? 0 : ed::GetSelectedNodes(ids.data(), static_cast<int>(ids.size()));
        for (int i = n - 1; i >= 0; --i) {
            const ed::NodeId id = ids[static_cast<std::size_t>(i)];
            ImRect liveBounds{};
            if (!ed::GetNodeBounds(id, &liveBounds)) continue;
            auto* action = id.AsPointer<NodeActionGui>();
            if (auto* gui = dynamic_cast<BaseNodeGui*>(action)) return {gui, id};
        }
        return {nullptr, ed::NodeId::Invalid};
    }

    void syncInspectionFromCanvas() {
        auto [gui, id] = canvasSelectedGui();
        if (id == m_last_canvas_selection)
            return;

        // A genuine canvas selection change should continue to drive the lower
        // inspector. A menu-only inspection of a collapsed/non-rendered child
        // does not change the canvas selection, so it remains stable here.
        m_last_canvas_selection = id;
        m_inspected_gui = gui;
    }

    BaseNodeGui* inspectedGui() const {
        return m_inspected_gui;
    }

    void inspectGui(BaseNodeGui* gui, ed::NodeId id = ed::NodeId::Invalid) {
        if (!gui) return;
        m_inspected_gui = gui;
        if (!id) id = gui->getId();

        // The left navigation tree is an inspector, not a context navigator.
        // When the node already exists in the current canvas, keep the useful
        // focus behavior but preserve the exact zoom. If it is hidden behind a
        // collapsed group (or otherwise not rendered), show its values only.
        ImRect bounds{};
        if (!id || !ed::GetNodeBounds(id, &bounds))
            return;

        ed::ClearSelection();
        ed::SelectNode(id);
        m_last_canvas_selection = id;
        ed::SetCurrentView(bounds.GetCenter(), ed::GetCurrentZoom());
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

public:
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

private:
    void drawSelection(BaseNodeViewer* /*view*/, BaseNodeGui* gui) {
        if (!gui) return;
        visual::draw_inspector_tabs({modelForGui(gui), "node-editor", gui, {}, {}, {}, {}});
    }

    bool match_filter(BaseNodeGui* node) {
        if (!node) return false;
        const auto filter = to_lower(m_filter);
        return filter.empty() ||
               to_lower(node->hierarchyName()).find(filter) != std::string::npos ||
               to_lower(node->hierarchyType()).find(filter) != std::string::npos;
    }

    bool nodeOrDescendantMatches(core::BaseNode* model) {
        auto* gui = model ? NodeEditor::toGui(model) : nullptr;
        return gui && visual::hierarchy_matches(*gui, to_lower(m_filter));
    }

    bool frameOrDescendantMatches(FrameNode* frame) {
        return frame && frame->gui &&
               visual::hierarchy_matches(*frame->gui, to_lower(m_filter));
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
                // record in the current frame. Selection remains inspection-only:
                // it never enters the model's owning context.
                if (nodeOrDescendantMatches(model))
                    drawNavigationNode(view, model);
            }
        }
        ImGui::EndTable();
    }

    void drawNavigationFrame(BaseNodeViewer* view, FrameNode* frame) {
        if (!frame || !frame->gui) return;
        BaseNodeGui* node = frame->gui;
        // Children come from the node's polymorphic presentation contract.
        const auto children = node->hierarchyChildren();
        bool hasChildren = false;
        for (auto* child : children) {
            if (child && visual::hierarchy_matches(*child, to_lower(m_filter))) {
                hasChildren = true;
                break;
            }
        }
        const bool visible = node->hierarchyVisible();
        const ed::NodeId id = FrameNavigationTree::displayId(frame);

        ImGui::PushID(node);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGuiTreeNodeFlags flags=ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                 ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (node == m_inspected_gui || (id && ed::IsNodeSelected(id)))
            flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        const bool open=ImGui::TreeNodeEx("##node",flags,"%s",node->getName());
        // Expandable nodes are structural even when currently childless/filtered.
        drawNodeTypeLabel(node, node->hierarchyIsBlock());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            inspectGui(node, id);

        ImGui::TableSetColumnIndex(1);
        if (visual::draw_navigation_eye(visible)) node->setHierarchyVisible(!visible);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip(visible ? "Hide node" : "Show node");

        if (hasChildren && open) {
            for (auto* child : children) {
                auto* gui = dynamic_cast<BaseNodeGui*>(child);
                if (!gui || !visual::hierarchy_matches(*child, to_lower(m_filter)))
                    continue;
                // Keep the exact parent-specific presentation frame and id.
                for (auto* childFrame : frame->children) {
                    if (childFrame && childFrame->gui == gui) {
                        drawNavigationFrame(view, childFrame);
                        break;
                    }
                }
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    void drawNavigationNode(BaseNodeViewer* view, core::BaseNode* model) {
        if (!model) return;
        auto* node=NodeEditor::toGui(model); if (!node) return;
        const auto children = node->hierarchyChildren();
        bool hasChildren = !children.empty();
        bool visible = node->hierarchyVisible();

        ImGui::PushID(node);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGuiTreeNodeFlags flags=ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                 ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (node == m_inspected_gui || ed::IsNodeSelected(node->getId()))
            flags |= ImGuiTreeNodeFlags_Selected;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        const bool open=ImGui::TreeNodeEx("##node",flags,"%s",node->getName());
        // Expandable nodes are structural even when currently childless/filtered.
        drawNodeTypeLabel(node, node->hierarchyIsBlock());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            inspectGui(node, node->getId());

        ImGui::TableSetColumnIndex(1);
        if (visual::draw_navigation_eye(visible)) node->setHierarchyVisible(!visible);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip(visible ? "Hide node" : "Show node");

        if (hasChildren && open) {
            for (auto* child : children) {
                auto* gui = dynamic_cast<BaseNodeGui*>(child);
                if (!gui || !visual::hierarchy_matches(*child, to_lower(m_filter))) continue;
                if (auto* childModel = modelForGui(gui))
                    drawNavigationNode(view, childModel);
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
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

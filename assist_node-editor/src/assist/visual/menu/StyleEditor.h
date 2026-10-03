#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/BaseNodeViewer.h>

namespace assist::visual::menu {

class StyleEditor : public BaseMenuNodeEditor {
public:
    StyleEditor() = default;

    void draw(BaseNodeViewer* view) override {
        if (!view) return;
        auto& style = ed::GetStyle();

        ImGui::TextUnformatted("Node editor appearance");
        ImGui::TextDisabled("Presets keep canvas, nodes, groups and links coherent.");

        static int preset = 0;
        static const char* presets[] = {"ASSIST Dark", "Graphite", "Compact", "Soft"};
        ImGui::SetNextItemWidth(-90.0f);
        ImGui::Combo("##preset", &preset, presets, IM_ARRAYSIZE(presets));
        ImGui::SameLine();
        if (ImGui::Button("Apply")) applyPreset(preset, *view, style);

        ImGui::SeparatorText("Node families");
        ImGui::ColorEdit4("Task", view->get_task_color().data());
        ImGui::ColorEdit4("Data", view->get_data_color().data());
        ImGui::ColorEdit4("Group", view->get_group_color().data());
        ImGui::ColorEdit4("Block", view->get_block_color().data());

        ImGui::SeparatorText("Canvas");
        ImGui::ColorEdit4("Background", &style.Colors[ed::StyleColor_Bg].x);
        ImGui::ColorEdit4("Grid", &style.Colors[ed::StyleColor_Grid].x);
        ImGui::ColorEdit4("Selection", &style.Colors[ed::StyleColor_SelNodeBorder].x);
        ImGui::ColorEdit4("Node border", &style.Colors[ed::StyleColor_NodeBorder].x);
        ImGui::ColorEdit4("Group border", &style.Colors[ed::StyleColor_GroupBorder].x);

        ImGui::SeparatorText("Geometry");
        float padding[4] = {style.NodePadding.x, style.NodePadding.y,
                            style.NodePadding.z, style.NodePadding.w};
        if (ImGui::DragFloat4("Node padding", padding, 0.25f, 0.0f, 30.0f, "%.1f"))
            style.NodePadding = ImVec4(padding[0], padding[1], padding[2], padding[3]);
        ImGui::DragFloat("Node rounding", &style.NodeRounding, 0.25f, 0.0f, 24.0f, "%.1f");
        ImGui::DragFloat("Border width", &style.NodeBorderWidth, 0.05f, 0.0f, 6.0f, "%.2f");
        ImGui::DragFloat("Selected border", &style.SelectedNodeBorderWidth, 0.05f, 0.0f, 8.0f, "%.2f");
        ImGui::DragFloat("Group rounding", &style.GroupRounding, 0.25f, 0.0f, 24.0f, "%.1f");
        ImGui::DragFloat("Group border width", &style.GroupBorderWidth, 0.05f, 0.0f, 6.0f, "%.2f");
        ImGui::DragFloat("Link curvature", &style.LinkStrength, 1.0f, 20.0f, 240.0f, "%.0f");
        ImGui::DragFloat("Resize hit padding", &view->get_resizePadding(), 0.25f, 1.0f, 16.0f, "%.1f");
    }

    const char* name() const override { return "Style"; }

private:
    static void selectionPalette(ed::Style& style, const ImVec4& accent) {
        style.Colors[ed::StyleColor_SelNodeBorder] = accent;
        style.Colors[ed::StyleColor_SelLinkBorder] = accent;
        style.Colors[ed::StyleColor_NodeSelRect] = ImVec4(accent.x, accent.y, accent.z, 0.12f);
        style.Colors[ed::StyleColor_NodeSelRectBorder] = ImVec4(accent.x, accent.y, accent.z, 0.85f);
        style.Colors[ed::StyleColor_LinkSelRect] = ImVec4(accent.x, accent.y, accent.z, 0.12f);
        style.Colors[ed::StyleColor_LinkSelRectBorder] = ImVec4(accent.x, accent.y, accent.z, 0.85f);
    }

    static void applyPreset(int preset, BaseNodeViewer& view, ed::Style& style) {
        style = ed::Style();

        switch (preset) {
        default:
        case 0: // ASSIST Dark
            style.NodePadding = ImVec4(8, 7, 8, 7);
            style.NodeRounding = 7.0f;
            style.NodeBorderWidth = 1.2f;
            style.HoveredNodeBorderWidth = 1.8f;
            style.SelectedNodeBorderWidth = 2.6f;
            style.GroupRounding = 7.0f;
            style.GroupBorderWidth = 1.2f;
            style.LinkStrength = 88.0f;
            style.Colors[ed::StyleColor_Bg] = ImVec4(0.075f, 0.080f, 0.090f, 1.0f);
            style.Colors[ed::StyleColor_Grid] = ImVec4(0.34f, 0.37f, 0.43f, 0.22f);
            style.Colors[ed::StyleColor_NodeBorder] = ImVec4(0.55f, 0.58f, 0.64f, 0.48f);
            style.Colors[ed::StyleColor_HovNodeBorder] = ImVec4(0.78f, 0.82f, 0.90f, 0.82f);
            style.Colors[ed::StyleColor_GroupBorder] = ImVec4(0.60f, 0.64f, 0.72f, 0.62f);
            selectionPalette(style, ImVec4(0.28f, 0.66f, 1.0f, 1.0f));
            view.get_task_color() = Vec4f(0.16f, 0.17f, 0.20f, 1.0f);
            view.get_data_color() = Vec4f(0.34f, 0.10f, 0.12f, 1.0f);
            view.get_group_color() = Vec4f(0.15f, 0.32f, 0.18f, 1.0f);
            view.get_block_color() = Vec4f(0.16f, 0.10f, 0.30f, 1.0f);
            view.get_resizePadding() = 5.0f;
            break;

        case 1: // Graphite
            style.NodePadding = ImVec4(8, 7, 8, 7);
            style.NodeRounding = 5.0f;
            style.NodeBorderWidth = 1.0f;
            style.HoveredNodeBorderWidth = 1.8f;
            style.SelectedNodeBorderWidth = 2.4f;
            style.GroupRounding = 5.0f;
            style.GroupBorderWidth = 1.0f;
            style.LinkStrength = 78.0f;
            style.Colors[ed::StyleColor_Bg] = ImVec4(0.105f, 0.105f, 0.115f, 1.0f);
            style.Colors[ed::StyleColor_Grid] = ImVec4(0.55f, 0.55f, 0.58f, 0.13f);
            style.Colors[ed::StyleColor_NodeBorder] = ImVec4(0.64f, 0.64f, 0.67f, 0.42f);
            style.Colors[ed::StyleColor_HovNodeBorder] = ImVec4(0.88f, 0.88f, 0.90f, 0.78f);
            style.Colors[ed::StyleColor_GroupBorder] = ImVec4(0.68f, 0.68f, 0.72f, 0.52f);
            selectionPalette(style, ImVec4(0.35f, 0.72f, 0.98f, 1.0f));
            view.get_task_color() = Vec4f(0.19f, 0.19f, 0.21f, 1.0f);
            view.get_data_color() = Vec4f(0.28f, 0.20f, 0.21f, 1.0f);
            view.get_group_color() = Vec4f(0.20f, 0.27f, 0.22f, 1.0f);
            view.get_block_color() = Vec4f(0.22f, 0.20f, 0.30f, 1.0f);
            view.get_resizePadding() = 5.0f;
            break;

        case 2: // Compact
            style.NodePadding = ImVec4(6, 5, 6, 5);
            style.NodeRounding = 4.0f;
            style.NodeBorderWidth = 1.0f;
            style.HoveredNodeBorderWidth = 1.5f;
            style.SelectedNodeBorderWidth = 2.2f;
            style.GroupRounding = 4.0f;
            style.GroupBorderWidth = 1.0f;
            style.LinkStrength = 68.0f;
            style.Colors[ed::StyleColor_Bg] = ImVec4(0.075f, 0.078f, 0.085f, 1.0f);
            style.Colors[ed::StyleColor_Grid] = ImVec4(0.40f, 0.43f, 0.48f, 0.18f);
            style.Colors[ed::StyleColor_NodeBorder] = ImVec4(0.58f, 0.60f, 0.65f, 0.42f);
            style.Colors[ed::StyleColor_HovNodeBorder] = ImVec4(0.82f, 0.84f, 0.90f, 0.78f);
            style.Colors[ed::StyleColor_GroupBorder] = ImVec4(0.60f, 0.64f, 0.70f, 0.55f);
            selectionPalette(style, ImVec4(0.30f, 0.70f, 1.0f, 1.0f));
            view.get_task_color() = Vec4f(0.14f, 0.15f, 0.18f, 1.0f);
            view.get_data_color() = Vec4f(0.33f, 0.09f, 0.11f, 1.0f);
            view.get_group_color() = Vec4f(0.13f, 0.30f, 0.17f, 1.0f);
            view.get_block_color() = Vec4f(0.14f, 0.08f, 0.27f, 1.0f);
            view.get_resizePadding() = 4.0f;
            break;

        case 3: // Soft
            style.NodePadding = ImVec4(10, 9, 10, 9);
            style.NodeRounding = 11.0f;
            style.NodeBorderWidth = 1.0f;
            style.HoveredNodeBorderWidth = 2.0f;
            style.SelectedNodeBorderWidth = 2.8f;
            style.GroupRounding = 11.0f;
            style.GroupBorderWidth = 1.2f;
            style.LinkStrength = 105.0f;
            style.Colors[ed::StyleColor_Bg] = ImVec4(0.095f, 0.102f, 0.112f, 1.0f);
            style.Colors[ed::StyleColor_Grid] = ImVec4(0.55f, 0.60f, 0.68f, 0.11f);
            style.Colors[ed::StyleColor_NodeBorder] = ImVec4(0.60f, 0.64f, 0.71f, 0.35f);
            style.Colors[ed::StyleColor_HovNodeBorder] = ImVec4(0.83f, 0.88f, 0.96f, 0.72f);
            style.Colors[ed::StyleColor_GroupBorder] = ImVec4(0.67f, 0.72f, 0.80f, 0.48f);
            selectionPalette(style, ImVec4(0.38f, 0.72f, 1.0f, 1.0f));
            view.get_task_color() = Vec4f(0.18f, 0.20f, 0.24f, 1.0f);
            view.get_data_color() = Vec4f(0.34f, 0.14f, 0.16f, 1.0f);
            view.get_group_color() = Vec4f(0.17f, 0.32f, 0.22f, 1.0f);
            view.get_block_color() = Vec4f(0.20f, 0.14f, 0.33f, 1.0f);
            view.get_resizePadding() = 6.0f;
            break;
        }
    }
};

}

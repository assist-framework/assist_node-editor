#pragma once

#include <memory>
#include <string>
#include <vector>
#include <set>
#include <iostream>
#include <sstream>

#include <assist/visual/imgui.h>
#include <TextEditor.h>

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/CppParser.h>

namespace assist::visual::imgui {

extern std::map<std::string, CppParser::NamespaceInfo> & getMap();

class BlockGenerationGUI : public visual::BaseCustomGUI {
public:

    BlockGenerationGUI() {
        m_selectedGroupIndex = 0;
        m_blockName = "MyBlock";
        m_namespace = "assist::generated";

        m_includeEditor.SetText(
            "#include <assist/core/model/nodes/BlockNode.h>\n"
        );

        m_selected_group = nullptr;
        m_width = 800;
    }

    void draw(visual::MainWindow* /*wnd*/) override {
        float left_w=ImGui::GetContentRegionAvail().x - m_width;
        visual::Splitter("##Selection_Splitter", true, 4.0f, &m_width, &left_w, 200.0f, 100.0f);

        // === LEFT PANEL ===
        ImGui::BeginChild("LeftPanel", ImVec2(m_width, 0), true);
        drawGroupSelection();
        if (m_selected_group) {
            drawGroupParams();
            ImGui::Separator();
            drawIncludeEditor();
            ImGui::Separator();
            drawCodePreview();
        }
        ImGui::EndChild();

        ImGui::SameLine();
        // === RIGHT PANEL ===
        ImGui::BeginChild("RightPanel", ImVec2(left_w, 0), true);
        drawMapPanel();
        ImGui::EndChild();
    }

private:

    // =============================
    // DATA
    // =============================
    visual::GroupNodeGui::SPtr m_selected_group;
    int m_selectedGroupIndex = 0;

    std::string m_blockName;
    std::string m_namespace;

    TextEditor m_editor;          // preview code
    TextEditor m_includeEditor;   // includes raw text

    char m_blockNameBuffer[256] = "MyBlock";
    char m_namespaceBuffer[256] = "assist::generated";

    bool m_autoGenerate = true;

    float m_width;

    // =============================
    // GROUP SELECTION
    // =============================
    void drawGroupSelection()
    {
        using namespace assist::visual;

        std::vector<visual::GroupNodeGui::SPtr> groups;
        std::vector<std::string> group_entries;
        group_entries.push_back("");

        for (auto it = NodeEditor::getContext()->getGroups().cbegin();
             it != NodeEditor::getContext()->getGroups().cend();
             ++it)
        {
            auto gui = (*it);
            if (!gui) continue;
            groups.push_back(gui);
            group_entries.push_back(gui->getName());
        }

        ImGui::PushItemWidth(250);
        if (visual::comboSelection(group_entries,
                                   reinterpret_cast<unsigned&>(m_selectedGroupIndex),
                                   "Select Group"))
        {
            if (m_selectedGroupIndex > 0 && m_selectedGroupIndex - 1 < (int)groups.size())
                m_selected_group = groups[m_selectedGroupIndex - 1];
            else
                m_selected_group = nullptr;
        }
        ImGui::PopItemWidth();
    }

    // =============================
    // BLOCK PARAMETERS
    // =============================
    void drawGroupParams() {
        ImGui::PushItemWidth(300);

        ImGui::InputText("Block Name", m_blockNameBuffer, 256);
        m_blockName = m_blockNameBuffer;

        ImGui::SameLine();
        ImGui::InputText("Namespace", m_namespaceBuffer, 256);
        m_namespace = m_namespaceBuffer;

        ImGui::PopItemWidth();

        if (!m_autoGenerate) {
            ImGui::SameLine();
            if (ImGui::Button("Regenerate")) {
                m_autoGenerate = true;
                generateCodePreview();
            }
        } else {
            generateCodePreview();
        }
    }

    // =============================
    // INCLUDE EDITOR
    // =============================
    void drawIncludeEditor() {
        if (ImGui::TreeNode("Includes")) {
            ImGui::Text("Paste your includes here:");
            m_includeEditor.Render("IncludeEditor", ImVec2(400, 150));
            ImGui::TreePop();
        }
    }

    // =============================
    // CODE PREVIEW
    // =============================
    void drawCodePreview() {
        ImGui::Text("Generated Code");

        if (m_autoGenerate)
            generateCodePreview();

        ImVec2 size = ImGui::GetContentRegionAvail();
        m_editor.Render("CodeEditor", size);

        if (m_editor.IsTextChanged()) {
            m_autoGenerate = false;
        }

        if (!m_autoGenerate) {
            ImGui::SameLine();
            if (ImGui::Button("Regenerate")) {
                m_autoGenerate = true;
                generateCodePreview();
            }
        }
    }

    // =============================
    // MAP PANEL
    // =============================
    void drawMapPanel() {
        auto& map = getMap();
        ImGui::Text("Namespace Map:");

        for (auto& [nsName, nsInfo] : map) {
            drawNamespace(nsName, nsInfo);
        }
    }

    void drawNamespace(const std::string& name, CppParser::NamespaceInfo& nsInfo) {
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 149, 237, 255)); // bleu
        bool open = ImGui::TreeNode(name.c_str());
        ImGui::PopStyleColor();

        if (open) {
            for (auto& [clsName, clsInfo] : nsInfo.classes) {
                if (ImGui::TreeNode(clsName.c_str())) {
                    ImGui::Text("Module: %s", clsInfo.module.c_str());
                    ImGui::Text("Include: %s", clsInfo.includePath.c_str());
                    ImGui::Text("File: %s", clsInfo.filePath.c_str());
                    ImGui::Separator();

                    if (!clsInfo.bases.empty() && ImGui::TreeNode("Bases")) {
                        for (auto& b : clsInfo.bases) ImGui::BulletText("%s", b.c_str());
                        ImGui::TreePop();
                    }
                    if (!clsInfo.members.empty() && ImGui::TreeNode("Members")) {
                        for (auto& [mName, mInfo] : clsInfo.members) {
                            if (ImGui::TreeNode(mName.c_str())) {
                                ImGui::Text("Type: %s", mInfo.type.c_str());
                                if (!mInfo.initializers.empty()) {
                                    ImGui::Text("Initializers:");
                                    for (auto& init : mInfo.initializers)
                                        ImGui::BulletText("%s", init.c_str());
                                }
                                ImGui::TreePop();
                            }
                        }
                        ImGui::TreePop();
                    }
                    if (!clsInfo.methods.empty() && ImGui::TreeNode("Methods")) {
                        for (auto& m : clsInfo.methods) ImGui::BulletText("%s", m.c_str());
                        ImGui::TreePop();
                    }
                    ImGui::TreePop();
                }
            }

            for (auto& [subName, subNs] : nsInfo.subNamespaces) {
                drawNamespace(subName, subNs);
            }

            ImGui::TreePop();
        }
    }

    // =============================
    // CODE GENERATION
    // =============================
    void generateCodePreview() {
        if (!m_selected_group) return;

        std::vector<GeneralNodeGui*> general_nodes;
        std::vector<CppParser::ClassInfo*> parsed_classes;

        for (auto* child : m_selected_group->getChilds()) {
            if (!child) continue;
            auto node = dynamic_cast<GeneralNodeGui*>(child);
            if (!node) continue;

            general_nodes.push_back(node);

            const std::type_info& typeInfo = node->getNode()->getTypeInfo();
            std::string class_name = assist::core::helper::NameDecoder::decodeClassName(typeInfo);
            std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(typeInfo);


            CppParser::ClassInfo* classPtr = CppParser::findClassInNamespace(getMap(), namespace_name, class_name);
            parsed_classes.push_back(classPtr);
        }

        std::stringstream ss;
        ss << "#pragma once\n\n";

        std::set<std::string> includes;
        for (size_t i = 0; i < general_nodes.size(); ++i) {
            auto* classPtr = parsed_classes[i];
            if (!classPtr) continue;
            const std::string& filePath = classPtr->includePath;
            if (!filePath.empty()) includes.insert(filePath);
        }

        for (auto& p : includes) ss << "#include \"" << p << "\"\n";
        ss << m_includeEditor.GetText();

        ss << "namespace " << m_namespace << " {\n\n";
        ss << "class " << m_blockName << " : public core::BlockNode {\n";
        ss << "public:\n\n";

        for (auto* child : general_nodes) {
            std::string varName = child->getName();
            const std::type_info& typeInfo = child->getNode()->getTypeInfo();
            std::string fullClassName = assist::core::helper::NameDecoder::decodeFullClassName(typeInfo);
            ss << "    " << fullClassName << " & " << varName << ";\n";
        }

        ss << "\n    " << m_blockName << "()\n        : ";

        bool first = true;
        for (auto* child : general_nodes) {
            if (!child) continue;
            std::string varName = child->getName();
            if (!first) ss << ",\n          ";
            first = false;
            ss << varName << "(add_node(\"" << varName << "\"))";
        }

        ss << "\n    {\n";
        ss << "        // =============================\n";
        ss << "        // Expose DATA (input/output)\n";
        ss << "        // =============================\n";
        ss << "    }\n\n};\n\n";
        ss << "} // namespace " << m_namespace << "\n";

        m_editor.SetText(ss.str());
    }


};

} // namespace assist::visual::imgui

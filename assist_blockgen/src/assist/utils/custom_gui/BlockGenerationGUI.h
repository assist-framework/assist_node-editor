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

extern std::map<std::string, cppparser::CppParser::NamespaceInfo> & getMap();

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
    core::GroupNode * m_selected_group;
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

        std::vector<core::GroupNode*> groups;
        std::vector<std::string> group_entries;
        group_entries.push_back("");

        for (auto g : core::Context::getRootContext()->getGroups()) {
            groups.push_back(g);
            group_entries.push_back(g->getName());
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

        // if (!m_autoGenerate) {
        //     ImGui::SameLine();
        //     if (ImGui::Button("Regenerate")) {
        //         m_autoGenerate = true;
        //         generateCodePreview();
        //     }
        // } else {
        //     generateCodePreview();
        // }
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

        ImVec2 size = ImGui::GetContentRegionAvail();
        m_editor.Render("CodeEditor", size);

        if (m_editor.IsTextChanged()) {
            m_autoGenerate = false;
        }

        if (!m_autoGenerate) {
            ImGui::SameLine();
            if (ImGui::Button("Regenerate"))
                m_autoGenerate = true;
        }

        if (m_autoGenerate) {
            fill_structures();
            generate_code();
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

    void drawClassWithAllBases(cppparser::CppParser::ClassInfo& clsInfo) {
        if (ImGui::TreeNode(clsInfo.name.c_str())) {
            ImGui::Text("Module: %s", clsInfo.module.c_str());
            ImGui::Text("Include: %s", clsInfo.includePath.c_str());
            ImGui::Text("File: %s", clsInfo.filePath.c_str());
            ImGui::Separator();

            // Bases récursives
            if (!clsInfo.bases.empty() && ImGui::TreeNode("Bases")) {
                std::vector<cppparser::CppParser::ClassInfo*> bases = cppparser::CppParser::getAllBases(getMap(), &clsInfo);

                for (auto& baseName : bases) {
                    ImGui::BulletText("%s", baseName->name.c_str());
                }
                ImGui::TreePop();
            }

            // Tous les membres (inclut hérités)
            auto allMembers = cppparser::CppParser::getAllMembers(getMap(), &clsInfo);
            if (!allMembers.empty() && ImGui::TreeNode("Members")) {
                for (auto& [mName, mInfo] : allMembers) {
                    auto initializers = cppparser::CppParser::memberFindInitializer(getMap(), &clsInfo, mName);

                    if (initializers.empty())
                        continue;

                    if (ImGui::TreeNode(mName.c_str())) {
                        ImGui::Text("Type: %s", mInfo.type.c_str());
                        ImGui::Text("Initializers:");
                        for (auto& i : initializers) {
                            ImGui::BulletText("%s (%s)", i.name.c_str(), i.description.c_str());
                        }

                        ImGui::TreePop();
                    }
                }
                ImGui::TreePop();
            }

            // Méthodes
            if (!clsInfo.methods.empty() && ImGui::TreeNode("Methods")) {
                for (auto& m : clsInfo.methods)
                    ImGui::BulletText("%s", m.c_str());
                ImGui::TreePop();
            }

            ImGui::TreePop();
        }
    }

    void drawNamespace(const std::string& name, cppparser::CppParser::NamespaceInfo& nsInfo) {
        if (!namespaceHasFactoryClass(nsInfo))
            return;

        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 149, 237, 255)); // bleu
        std::string n = name + "##" + std::to_string((size_t)name.c_str()); // prevent empty name to crash the program
        bool open = ImGui::TreeNode(n.c_str());
        ImGui::PopStyleColor();

        if (!open) return;

        for (auto& [clsName, clsInfo] : nsInfo.classes) {
            if (!cppparser::CppParser::isFactoryObject(clsInfo) &&
                !cppparser::CppParser::isFactoryData(clsInfo))
                continue;

            drawClassWithAllBases(clsInfo);
        }

        for (auto& [subName, subNs] : nsInfo.subNamespaces) {
            drawNamespace(subName, subNs);
        }

        ImGui::TreePop();
    }

    bool namespaceHasFactoryClass(cppparser::CppParser::NamespaceInfo& nsInfo)
    {
        // classes locales
        for (auto& [clsName, clsInfo] : nsInfo.classes)
        {
            if (cppparser::CppParser::isFactoryObject(clsInfo) ||
                cppparser::CppParser::isFactoryData(clsInfo))
                return true;
        }

        // sous namespaces
        for (auto& [subName, subNs] : nsInfo.subNamespaces)
        {
            if (namespaceHasFactoryClass(subNs))
                return true;
        }

        return false;
    }

/*
    // std::string findCppMemberForSocket(visual::BaseSocket* socket,CppParser::ClassInfo* classInfo) {
    //     if (!socket || !classInfo) return "";

    //     std::string pinName = socket->getPinName();

    //     // std::cout << "// Searching match for pin: " << pinName << "\n";

    //     for (auto& [memberName, memberInfo] : classInfo->members)
    //     {
    //         // std::cout << "//   Checking member: " << memberName << "\n";

    //         for (auto& init : memberInfo.initializers)
    //         {
    //             // std::cout << "//     initializer: " << init << "\n";

    //             if (init.find("_init") == std::string::npos)
    //                 continue;

    //             auto start = init.find("(");
    //             auto end   = init.rfind(")");
    //             if (start == std::string::npos || end == std::string::npos)
    //                 continue;

    //             std::string args = init.substr(start + 1, end - start - 1);

    //             // Extraire toutes les strings entre guillemets
    //             std::vector<std::string> extractedStrings;
    //             size_t pos = 0;
    //             while ((pos = args.find('"', pos)) != std::string::npos)
    //             {
    //                 size_t endQuote = args.find('"', pos + 1);
    //                 if (endQuote == std::string::npos)
    //                     break;

    //                 extractedStrings.push_back(
    //                     args.substr(pos + 1, endQuote - pos - 1)
    //                 );

    //                 pos = endQuote + 1;
    //             }

    //             // std::cout << "//       extracted strings: ";
    //             // for (auto& s : extractedStrings)
    //             //     std::cout << "[" << s << "] ";
    //             // std::cout << "\n";

    //             if (extractedStrings.empty())
    //                 continue;

    //             std::string candidateName;

    //             if (extractedStrings.size() == 1) {
    //                 candidateName = extractedStrings[0];
    //             } else if (extractedStrings.size() == 2) {
    //                 candidateName = extractedStrings[0];
    //             } else if (extractedStrings.size() == 3) {
    //                 candidateName = extractedStrings[1];
    //             }

    //             // std::cout << "//       candidateName: " << candidateName << "\n";

    //             if (candidateName == pinName)
    //             {
    //                 // std::cout << "//       >>> MATCH FOUND\n";
    //                 // return nodeVarName + "." + memberName;
    //                 return memberName;
    //             }
    //         }
    //     }

    //     // std::cout << "//   >>> NO MATCH\n";
    //     return "";
    // }
*/
    std::string findCppMemberForSocket(visual::BaseSocket* socket,
                                       cppparser::CppParser::ClassInfo* classInfo)
    {
        if (!socket || !classInfo)
            return "";

        std::string pinName = socket->getName();

        // Parcours des constructeurs
        for (const auto& ctor : classInfo->constructors)
        {
            for (const auto& init : ctor.initializers)
            {
                // Exemple :
                // d_targetPos(_init("targetPos", "Desired target end-effector pose"))

                auto memberEnd = init.find('(');
                if (memberEnd == std::string::npos)
                    continue;

                std::string memberName = cppparser::CppParser::trim(init.substr(0, memberEnd));

                if (init.find("_init") == std::string::npos)
                    continue;

                auto start = init.find('(', memberEnd);
                auto end   = init.rfind(')');
                if (start == std::string::npos || end == std::string::npos || end <= start)
                    continue;

                std::string args = init.substr(start + 1, end - start - 1);

                std::vector<std::string> extractedStrings;
                size_t pos = 0;

                while ((pos = args.find('"', pos)) != std::string::npos)
                {
                    size_t endQuote = args.find('"', pos + 1);
                    if (endQuote == std::string::npos)
                        break;

                    extractedStrings.push_back(
                        args.substr(pos + 1, endQuote - pos - 1)
                    );

                    pos = endQuote + 1;
                }

                if (extractedStrings.empty())
                    continue;

                std::string candidateName;

                if (extractedStrings.size() == 1)
                {
                    candidateName = extractedStrings[0];
                }
                else if (extractedStrings.size() == 2)
                {
                    // _init("name", "description")
                    candidateName = extractedStrings[0];
                }
                else if (extractedStrings.size() == 3)
                {
                    // _init(value, "name", "description")
                    candidateName = extractedStrings[1];
                }

                if (candidateName == pinName)
                {
                    return memberName;  // ex: d_targetPos
                }
            }
        }

        return "";
    }

    struct SocketBinding
    {
        std::string nodeVarName;
        std::string memberName; // cpp variable accessor
        std::string generatedName; // nom exposé
        bool generated;
    };

    std::string makeUniqueName(const std::string& base, std::unordered_set<std::string>& used) {
        if (!used.count(base))
        {
            used.insert(base);
            return base;
        }

        int i = 1;
        while (true)
        {
            std::string candidate = base + "_" + std::to_string(i);
            if (!used.count(candidate))
            {
                used.insert(candidate);
                return candidate;
            }
            ++i;
        }
    }

    struct NodeInfo {
        std::string type_name, var_name;
    };
    using NodeIdx = core::BaseNode*;
    std::unordered_map<NodeIdx, NodeInfo> m_nodes;

    struct Connection {
        NodeIdx src, dst;
        bool found_src_pin_name, found_dst_pin_name;
        std::string src_pin_name, dst_pin_name;
    };
    std::vector<Connection> m_connections;

    std::unordered_set<std::string> m_includes;

    /// @returns bool : if the variable name has been found, std::string&& : the name of the variable, or the fallback if not found
    std::pair<bool, std::string> get_pin_info(NodeIdx node, const char* connectable_name, std::unordered_set<std::string> & used_var_names) {
        auto const& type_info = node->getTypeInfo();
        std::string type_name = assist::core::helper::NameDecoder::decodeClassName(type_info);
        std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(type_info);
        cppparser::CppParser::ClassInfo* class_info = cppparser::CppParser::findClassInNamespace(getMap(), namespace_name, type_name);
        
        auto it = class_info->members.find(connectable_name);
        bool var_found = (it != class_info->members.end());
        std::string name;
        
        if(var_found) {
            name = it->first;
        } else {
            name = m_nodes.at(node).var_name + "_" + connectable_name; // TODO Noah : Handle when node is the selected group
            name = makeUniqueName(name, used_var_names);
        }
        return {var_found, name};
    }

    void fill_structures() {
        m_nodes.clear();
        m_connections.clear();

        std::unordered_set<std::string> used_var_names;

        for (auto child : m_selected_group->getNodes()) {
            auto const& type_info = child->getTypeInfo();
            std::string type_name = assist::core::helper::NameDecoder::decodeClassName(type_info);
            std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(type_info);
            cppparser::CppParser::ClassInfo* class_info = cppparser::CppParser::findClassInNamespace(getMap(), namespace_name, type_name);

            m_includes.emplace(class_info->includePath);

            m_nodes.insert({
                child,
                NodeInfo{std::move(type_name), makeUniqueName(child->getName(), used_var_names)}
            });
        }
        
        for (auto child : m_selected_group->getNodes()) {
            auto const& type_info = child->getTypeInfo();
            std::string type_name = assist::core::helper::NameDecoder::decodeClassName(type_info);

            for(auto connectable : child->getConnectable()) {
                Connection c;

                auto [src_var_found, src_var_name] = get_pin_info(child, connectable->getName(), used_var_names);

                for(auto other_connectable : connectable->connectedTo()) {
                    auto dst_owner = dynamic_cast<core::BaseNode*>(other_connectable->getConnectableOwner());
                    if(!dst_owner) continue;

                    auto [dst_var_found, dst_var_name] = get_pin_info(dst_owner, other_connectable->getName(), used_var_names);

                    m_connections.push_back({
                        child, dst_owner,
                        src_var_found, dst_var_found,
                        src_var_name, dst_var_name
                    });
                }
            }
        }
    }

    // ========= helpers to format code ==========
    struct newline_t {
        newline_t& operator()(size_t linebreak = 1) {
            m_line_break = linebreak;
            return *this;
        }

        size_t line_break_count() const {
            size_t res = m_line_break;
            m_line_break = 1;
            return res;
        }

    private:
        mutable size_t m_line_break;
    } newline;

    struct indenter;

    struct CodeFormatter {
        CodeFormatter& operator<<(std::string const& text) { 
            if(m_new_line) {
                m_ss << m_indent;
                m_new_line = false;
            }
            m_ss << text; 
            return *this; 
        }
        CodeFormatter& operator<<(newline_t const& newline) {
            size_t breaks = newline.line_break_count();
            for(size_t i = 0; i < breaks; ++i)
                m_ss << "\n";
            m_new_line = true;
            return *this;
        }

        inline std::string str() { return m_ss.str(); }
        void indent() { m_indent += "    "; }
        void unindent() { if(m_indent.size() >= 4) m_indent.erase(m_indent.size() - 4, m_indent.size()); }

    private:
        std::stringstream m_ss;
        std::string m_indent;
        bool m_new_line = true;
    };

    // ===========================================

    void generate_code() {
        CodeFormatter code;
        code << "#pragma once" << newline(2);

        for (auto& p : m_includes) code << "#include \"" << p << "\"" << newline;
        code << m_includeEditor.GetText();

        code << "namespace " << m_namespace << " {" << newline(2);
        code << "class " << m_blockName << " : public core::BlockNode {" << newline;
        code << "public:" << newline(2);

        { code.indent(); 

            // Declare all node as member variable
            for (auto [_, node_info] : m_nodes)
                code << node_info.type_name << " & " << node_info.var_name << ";" << newline;

            // Begin constructor
            code << m_blockName << "()";
            { code.indent();

                bool first = true;
                for (auto [_, node_info] : m_nodes) {
                    if (first) code << ": ";
                    else code << ", ";
                    first = false;

                    code << node_info.var_name << "(add_node(\"" << node_info.var_name << "\"))" << newline;
                }
            code.unindent(); }
            code << "{" << newline(2);
            { code.indent();
                // Enumerates unfound pins
                for(auto const& connection : m_connections) {
                    if(!connection.found_src_pin_name)
                        code << connection.src_pin_name << " TODO : go through getConnectable and store the right one" << newline;
                    if(!connection.found_dst_pin_name)
                        code << connection.dst_pin_name << " TODO : go through getConnectable and store the right one" << newline;
                }

                // Enumerates connections
                for(auto const& connection : m_connections) {
                    if(connection.found_src_pin_name)
                        code << m_nodes.at(connection.src).var_name << "." << connection.src_pin_name;
                    else
                        code << connection.src_pin_name;
                    code << ".connect(";
                    if(connection.found_dst_pin_name)
                        code << m_nodes.at(connection.dst).var_name << "." << connection.dst_pin_name;
                    else
                        code << connection.dst_pin_name;
                    code << ");" << newline;
                }
            code.unindent(); }
            code << "}" << newline;

        code.unindent(); }
        code << "};" << newline(2);
        code << "} // namespace " << m_namespace << newline;

        if (code.str() != m_editor.GetText())
            m_editor.SetText(code.str());
    }

    bool isConnected(const BaseSocket * socket) {
        for (unsigned i=0;i<NodeEditor::getContext()->getLinks().size();i++) {
            auto link = NodeEditor::getContext()->getLinks()[i];
            if (link->getInputSocket() == socket) return true;
            if (link->getOutputSocket() == socket) return true;
        }
        return false;
    }

    // =============================
    // CODE GENERATION
    // =============================
    void generateCodePreview() {
        if (!m_selected_group) return;
        if (!need_recompute()) return;


        std::vector<cppparser::CppParser::ClassInfo*> parsed_classes;
        for (auto* node : m_cached_nodes) {
            const std::type_info& typeInfo = node->getTypeInfo();
            std::string class_name = assist::core::helper::NameDecoder::decodeClassName(typeInfo);
            std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(typeInfo);

            cppparser::CppParser::ClassInfo* classPtr = cppparser::CppParser::findClassInNamespace(getMap(), namespace_name, class_name);
            parsed_classes.push_back(classPtr);
        }

        std::set<std::string> includes;
        for (size_t i = 0; i < m_cached_nodes.size(); ++i) {
            auto* classPtr = parsed_classes[i];
            if (!classPtr) continue;
            const std::string& filePath = classPtr->includePath;
            if (!filePath.empty()) includes.insert(filePath);
        }

        // =======================================================
        // Build socket -> C++ variable mapping
        // =======================================================
        std::map<visual::BaseSocket*, SocketBinding> bindings;
        std::unordered_set<std::string> used_names;
        for (size_t i = 0; i < m_cached_nodes.size(); ++i) {
            auto* node = m_cached_nodes[i];
            auto* classInfo = parsed_classes[i];

            std::string nodeVarName = node->getName();

            auto nodeSockets = core::makeMultiIterable<BaseSocket>();
            auto gui = NodeEditor::toGui(node);
            if (gui) {
                nodeSockets.add(gui->input_sockets());
                nodeSockets.add(gui->output_sockets());
            }

            for (auto socket : nodeSockets.build()) {
                std::string base = socket->getName();
                SocketBinding binding;
                binding.nodeVarName = nodeVarName;
                binding.generatedName = makeUniqueName(base, used_names);


                if (dynamic_cast<core::TaskInput_BaseConnectable*>(socket->getConnectable())) {
                    binding.memberName = nodeVarName + "->signal<>()";
                    binding.generated = false;
                } else {
                    std::string cppMember = findCppMemberForSocket(socket, classInfo);
                    if (cppMember.empty()) {
                        if (dynamic_cast<core::BaseDataNode*>(node)) {
                            binding.memberName = nodeVarName;
                            binding.generated = false;
                        } else {
                            binding.memberName = nodeVarName + "_" + base;
                            binding.generated = true;
                        }
                    } else {
                        binding.memberName = "&" + nodeVarName + "." + cppMember;
                        binding.generated= false;
                    }
                }

                bindings[socket] = binding;
            }
        }

        // Résultats
        std::vector<std::pair<visual::BaseSocket*, visual::BaseSocket*>> internal_socket_pairs;
        std::vector<visual::BaseSocket*> external_connected_sockets;

        for (auto* link : visual::NodeEditor::getContext()->getLinks()) {
            auto* in_socket  = link->getInputSocket();
            auto* out_socket = link->getOutputSocket();

            bool in_is_internal  = bindings.count(in_socket);
            bool out_is_internal = bindings.count(out_socket);

            if (in_is_internal && out_is_internal) {
                // lien entièrement interne
                internal_socket_pairs.emplace_back(in_socket, out_socket);
            } else if (in_is_internal ^ out_is_internal) {
                // une seule socket est interne → connexion externe
                visual::BaseSocket* internal_socket = in_is_internal ? in_socket : out_socket;

                external_connected_sockets.push_back(internal_socket);
            }
            // sinon : les deux sockets sont externes → on ignore
        }



        std::stringstream ss;
        ss << "#pragma once\n\n";

        for (auto& p : includes) ss << "#include \"" << p << "\"\n";
        ss << m_includeEditor.GetText();

        ss << "namespace " << m_namespace << " {\n\n";
        ss << "class " << m_blockName << " : public core::BlockNode {\n";
        ss << "public:\n\n";

        for (auto* child : m_cached_nodes) {
            std::string varName = child->getName();
            const std::type_info& typeInfo = child->getTypeInfo();
            std::string fullClassName = assist::core::helper::NameDecoder::decodeFullClassName(typeInfo);

            if (dynamic_cast<core::BaseDataNode*>(child)) {
                ss << "    DataNode<" << fullClassName << "> & " << varName << ";\n";
            } else {
                ss << "    " << fullClassName << " & " << varName << ";\n";
            }
        }

        ss << "\n    " << m_blockName << "()";

        bool first = true;
        for (auto* child : m_cached_nodes) {
            if (!child) continue;
            std::string varName = child->getName();
            if (first) ss << "\n    : ";
            else ss << "\n    , ";
            first = false;

            ss << varName << "(add_node(\"" << varName << "\"))";
        }
        ss << "\n    {\n\n";

        std::set<visual::NodePinGui*> parsed_pins;
        for (auto& [socket, binding] : bindings) {
            if (! binding.generated) continue;
            if (! isConnected(socket)) continue;
            if (parsed_pins.count(socket->get_pin())) continue;

            if (parsed_pins.empty()) {
                ss << "        // =====================================================\n";
                ss << "        // Generated variable (cpp member not fount) \n";
                ss << "        // =====================================================\n\n";
            }
            parsed_pins.insert(socket->get_pin());
            ss << "        auto * " << binding.memberName << " = " << binding.nodeVarName << ".getConnectable(\"" << socket->getName() << "\")\n";
        }

        if (!external_connected_sockets.empty()) {
            ss << "\n\n";
            ss << "        // =====================================================\n";
            ss << "        // External links \n";
            ss << "        // =====================================================\n\n";

            for (auto* socket : external_connected_sockets)
            {
               auto& binding = bindings[socket];

               if (! socket->type()) {
                   ss << "        expose_input(" << binding.memberName << ", \"" << binding.generatedName << "\");\n";
               } else {
                   ss << "        expose_output(" << binding.memberName << ", \"" << binding.generatedName << "\");\n";
               }
            }
        }

        if (! internal_socket_pairs.empty()) {
           ss << "\n";
           ss << "        // =====================================================\n";
           ss << "        // Internal connections\n";
           ss << "        // =====================================================\n\n";

           for (auto& pair : internal_socket_pairs) {
               auto& A = bindings[pair.first];
               auto& B = bindings[pair.second];

               ss << "        connect(" << A.memberName << ",\n                " << B.memberName << ");\n\n";
           }
        }

        ss << "    }\n};\n\n";
        ss << "} // namespace " << m_namespace << "\n";

        if (ss.str() != m_editor.GetText())
            m_editor.SetText(ss.str());
    }

private:

    std::vector<core::BaseNode*> m_cached_nodes;
    std::vector<Connection> m_cached_connection;
    // std::vector<visual::BaseSocket*>     m_cached_sockets;

    template<typename T>
    bool isSamePointerSet(const std::vector<T*>& a,const std::vector<T*>& b) {
        if (a.size() != b.size())
            return false;

        std::set<T*> sa(a.begin(), a.end());
        std::set<T*> sb(b.begin(), b.end());

        return sa == sb;
    }

    bool need_recompute() {
        std::vector<core::BaseNode*> general_nodes;
        // std::vector<visual::BaseSocket*> sockets;

        for (auto child : m_selected_group->getNodes()) {
            general_nodes.push_back(child);
        }

        // for (unsigned i = 0; i < general_nodes.size(); i++) {
        //     auto gui = NodeEditor::toGui(general_nodes[i]);
        //     if (gui) gui->gather_sockets(sockets);
        // }

//        bool same = isSamePointerSet(general_nodes,m_cached_nodes) &&
//                    isSamePointerSet(sockets,m_cached_sockets) &&
//                    isSamePointerSet(NodeEditor::getContext()->getLinks(),m_cached_links);

//        if (same) return false;

        m_cached_nodes = general_nodes;
        // m_cached_sockets = sockets;
//        m_cached_links = NodeEditor::getContext()->getLinks();

        return true;
    }

};

} // namespace assist::visual::imgui

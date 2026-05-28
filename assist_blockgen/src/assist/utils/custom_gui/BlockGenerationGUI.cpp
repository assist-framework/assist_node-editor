#include <assist/utils/custom_gui/BlockGenerationGUI.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual::imgui {

int BlockGenerationGUIInt = visual::CustomGUIFactory::RegisterClass()
.add<BlockGenerationGUI>("Custom gui to inspect registered factories")
;

void BlockGenerationGUI::fill_structures() {
    m_nodes.clear();
    m_connections.clear();
    m_exports.clear();
    m_multiplex.clear();
    m_used_var_names.clear();

    for (auto child : m_selected_group->getNodes()) {
        auto const& type_info = typeid(*child);
        std::string type_name = assist::core::helper::NameDecoder::decodeClassName(type_info);
        std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(type_info);
        cppparser::CppParser::ClassInfo* class_info = cppparser::CppParser::findClassInNamespace(getMap(), namespace_name, type_name);
        std::string templates = assist::core::helper::NameDecoder::decodeTemplateName(type_info); // TODO : decodeFullClassName seems not to reliably work
        m_includes.emplace(class_info->includePath);
        
        m_nodes.insert({
            child,
            NodeInfo{type_name  + "<" + templates + ">", makeUniqueName(child->getName(), m_used_var_names)}
        });
    }

    for (auto child : m_selected_group->getNodes()) {

        for(auto connectable : child->getConnectable()) {
            Connection c;

            auto src_var_name = get_pin_var_name(child, connectable);

            if(auto proxy = m_selected_group->findExportedAsInput(connectable)) fill_exports(proxy, true, src_var_name);
            if(auto proxy = m_selected_group->findExportedAsOutput(connectable)) fill_exports(proxy, false, src_var_name);

            for(auto other_connectable : connectable->connectedTo()) {
                if(!m_selected_group->isChild(other_connectable->getConnectableOwner()))
                    continue; // external connection, thus exported, thus already handled

                auto dst_owner = dynamic_cast<core::BaseNode*>(other_connectable->getConnectableOwner());
                if(!dst_owner) continue;

                auto dst_var_name = get_pin_var_name(dst_owner, other_connectable);
                m_connections.push_back({
                    child, dst_owner,
                    src_var_name, dst_var_name
                });
            }
        }
    }
}

void BlockGenerationGUI::fill_exports(core::BaseProxy* proxy, bool is_input, std::string var_name)
{
    if(proxy->isMultiplex()) {
        auto multiplex = proxy->getMultiplex();

        auto it = std::find_if(m_multiplex.begin(), m_multiplex.end(), [&](auto const& mult){
            return mult.name == multiplex->getName();
        });
        if(it == m_multiplex.end()) { // new multiplex, create it
            std::string mul_type;
            std::string inner_type_name;

            auto multiplexer = proxy->getMultiplex();
            auto const& inner_type = multiplexer->getOwnerTypeInfo();
            inner_type_name = core::helper::NameDecoder::decodeClassName(inner_type) + "<" + core::helper::NameDecoder::decodeTemplateName(inner_type) + ">"; // TODO : decodeFullClassName seems not to reliably work

            if(dynamic_cast<core::LinkInputMultiplexor*>(multiplexer))
                mul_type = "InputLink";
            if(dynamic_cast<core::SignalInputMultiplexor*>(multiplexer))
                mul_type = "InputSignal";
            if(dynamic_cast<core::LinkOutputMultiplexor*>(multiplexer))
                mul_type = "OutputLink";
            if(dynamic_cast<core::SignalOutputMultiplexor*>(multiplexer))
                mul_type = "OutputSignal";

            m_multiplex.push_back({
                mul_type,
                multiplex->getName(),
                inner_type_name,
                {},
                0
            });
            it = m_multiplex.end() - 1;
        }
        it->exports_var_name[it->export_count] = var_name,
        it->export_count++;

    } else { // export are handled elsewhere
        m_exports.push_back({
            is_input,
            var_name,
            proxy->getName()
        });
    }
}

void BlockGenerationGUI::generate_code() {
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
        
        code << newline;
    
        // Begin constructor
        code << m_blockName << "()";
        { code.indent();
            code << newline;
            bool first = true;
            for (auto [_, node_info] : m_nodes) {
                if (first) code << ": ";
                else code << ", ";
                first = false;

                code << node_info.var_name << "(init_node(\"" << node_info.var_name << "\"))" << newline;
            }
        code.unindent(); }
        code << "{" << newline(2);
        { code.indent();
            // Enumerates connections
            for(auto const& connection : m_connections)
                code << connection.src_pin_name << ".connect(" << connection.dst_pin_name << ");" << newline;

            //exports
            code << newline(3);
            auto split = std::partition(m_exports.begin(), m_exports.end(), [](auto const& A){
                return A.as_input;
            });
            
            for(auto export_ = m_exports.begin(); export_ != split; ++export_)
                code << "expose_input(&" << export_->var_name << ", \"" << export_->name << "\");" << newline;
            code << newline;
            for(auto export_ = split; export_ != m_exports.end(); ++export_)
                code << "expose_output(&" << export_->var_name << ", \"" << export_->name << "\");" << newline;

            code << newline(2);
            for(auto const& multiplex : m_multiplex) {
                code << "create_multiplex_" << multiplex.multiplex_type 
                        << "<" << multiplex.type_name << ">"
                        << "(\"" << multiplex.name << "\", {" << newline;
                code.indent();
                uint8_t i;
                for(i = 0; i < multiplex.export_count; ++i) {
                    code << "&" << multiplex.exports_var_name[i];
                    if(i < multiplex.export_count)
                        code << ",";
                    code << newline;
                }
                code.unindent();
                code << "});" << newline;
            }

        code.unindent(); }
        code << "}" << newline;

    code.unindent(); }
    code << "};" << newline(2);
    code << "} // namespace " << m_namespace << newline;

    if (code.str() != m_editor.GetText())
        m_editor.SetText(code.str());
}

std::string BlockGenerationGUI::get_pin_var_name(core::BaseNode* node, core::BaseConnectable* connectable) {
    auto const& type_info = typeid(*node);
    std::string type_name = assist::core::helper::NameDecoder::decodeClassName(type_info);
    std::string namespace_name = assist::core::helper::NameDecoder::decodeNamespaceName(type_info);
    cppparser::CppParser::ClassInfo* class_info = cppparser::CppParser::findClassInNamespace(getMap(), namespace_name, type_name);
    
    std::string var_name;
    if(auto sig = dynamic_cast<core::TaskInput_BaseConnectable*>(connectable)) {
        var_name = m_nodes.at(node).var_name + ".signal_";
        if(dynamic_cast<core::TaskInput_OnAnySignal*>(sig))
            var_name += "onAnySignal";
        else 
            var_name += "onSignal";
    } else {
        auto initializers = cppparser::CppParser::memberFindInitializer_byName(getMap(), class_info, connectable->getName());
        if(initializers.empty())
            var_name = m_nodes.at(node).var_name + "." + connectable->getName() + "_NOT_FOUND";
        else if(initializers.size() == 1)
            var_name = m_nodes.at(node).var_name + "." + initializers[0].cpp_name;
        else 
            var_name = m_nodes.at(node).var_name + "." + initializers[0].cpp_name + "_AMBIGUOUS";
    }
    return var_name;
}


BlockGenerationGUI::newline_t& BlockGenerationGUI::newline_t::operator()(size_t linebreak) {
    m_line_break = linebreak;
    return *this;
}

size_t BlockGenerationGUI::newline_t::line_break_count() const {
    size_t res = m_line_break;
    m_line_break = 1;
    return res;
}

}

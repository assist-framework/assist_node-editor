#include <assist/visual/imgui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/ExportedPins.h>



namespace assist::visual {

void GroupNodeGui::drawTreeMenu(NodeView * ) {
    if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TreePop();
    }
}

void GroupNodeGui::deleteNode() {
    m_group->setContainerContext(NULL);
}


// inline std::vector<std::shared_ptr<core::BlockOutput>>::iterator findOutputExported(BaseSocket * s,std::vector<std::shared_ptr<core::BlockOutput>> & vec) {
//     for (auto it = vec.begin();it!=vec.end();it++) {
//         if (s->getConnectable() == (*it)->getOutput()) {
//             return it;
//         }
//     }
//     return vec.end();
// }

class GroupMultiplexorCreator {
public:
    template<class MULTIPLEX, class... SOCKET_TYPE>
    static inline void draw_creation_socket(const char * name,GroupNodeGui * group) {
        if (ImGui::BeginMenu(name)) {
            if (group->m_mux_menu_type != &typeid(MULTIPLEX)) {
                group->m_mux_selected_sockets.clear();
                group->m_mux_creation_name.clear();
                group->m_mux_selected_type = NULL;
            }
            group->m_mux_menu_type = &typeid(MULTIPLEX);

            // === Étape 1 : collecter tous les LinkInput ===
            // std::map<std::type_index, std::vector<BaseSocket*>> linkInputByType;
            std::map<BaseSocket*,std::string> display_name;

            for (auto node : group->getGroup()->getNodes()) {
                auto child = NodeEditor::toGui(node);
                if (! child) continue;

                std::vector<BaseSocket*> sockets;
                for (auto s : child->input_sockets()) sockets.push_back(s);
                for (auto s : child->output_sockets()) sockets.push_back(s);

                // helper : vérifie si s est de type SOCKET_TYPE... (dynamiquement)
                auto isAcceptedType = [](BaseSocket* s) {
                    return (dynamic_cast<SOCKET_TYPE*>(s) || ...);
                };

                for (auto* s : sockets) {
                    if (isAcceptedType(s)) {
                        display_name[s] = std::string(child->getName()) + "::" + s->getName();
                    }
                }
            }

            // reset name and type
            if (group->m_mux_creation_name.empty())
                group->m_mux_creation_name = group->getGroup()->makeUniqueName("multiplex_in");
            if (group->m_mux_selected_sockets.empty())
                group->m_mux_selected_type = NULL;

            // === Étape 2 : afficher les checkboxes par type ===
            for (auto& [s, name] : display_name) {
                bool checked = group->m_mux_selected_sockets.count(s);

                // Si aucun n'est sélectionné encore, tout est enabled
                bool disabled = (!checked) && (group->m_mux_selected_type != NULL);
                if (disabled) {
                    // désactiver si un autre type est déjà sélectionné
                    disabled = &s->getTypeInfo() != group->m_mux_selected_type;
                    // for (auto& type : selected_types) {
                    //     if (core::helper::AbiCast::can_dynamic_cast())
                    // }
                }

                if (disabled) ImGui::BeginDisabled();
                if (ImGui::Checkbox(name.c_str(), &checked)) {
                    if (checked) {
                        group->m_mux_selected_sockets.insert(s);
                        group->m_mux_selected_type = &s->getTypeInfo();
                    } else group->m_mux_selected_sockets.erase(s);
                }
                if (disabled) ImGui::EndDisabled();
            }

            // === Étape 3 : bouton Create ===
            ImGui::Separator();

            ImGui::InputText("##muxname", &group->m_mux_creation_name);

            if (group->m_mux_selected_type && ImGui::Button("Create Multiplexer")) {
                // récupérer les types cochés
                auto pin = std::make_shared<MULTIPLEX>(group->getGroup(), group->m_mux_creation_name.c_str(), *group->m_mux_selected_type);

                for (auto & s : group->m_mux_selected_sockets) {
                    if (display_name.count(s)) {
                        pin->add_connectable(s->getConnectable());
                    }
                }

                if constexpr(std::is_same_v<MULTIPLEX, core::GroupNode::GroupLinkInputMultiplexor>) {
                    group->getGroup()->addMultiplexInput(pin);
                } else if constexpr (std::is_same_v<MULTIPLEX, core::GroupNode::GroupSignalInputMultiplexor>) {
                    group->getGroup()->addMultiplexInput(pin);
                } else if constexpr (std::is_same_v<MULTIPLEX, core::GroupNode::GroupLinkOutputMultiplexor>) {
                    group->getGroup()->addMultiplexOutput(pin);
                } else if constexpr (std::is_same_v<MULTIPLEX, core::GroupNode::GroupSignalOutputMultiplexor>) {
                    group->getGroup()->addMultiplexOutput(pin);
                }
                // // réinitialiser la sélection
                group->m_mux_selected_sockets.clear();
                group->m_mux_creation_name.clear();
                group->m_mux_selected_type = NULL;
            }

            ImGui::EndMenu();
        }
    }

    // ------------------------------------------------------------
    // Check if a name already exists among exported pins + mux
    // ------------------------------------------------------------
    template<class ITERABLE>
    static NodeExportedContainer * findExportedSocket(BaseSocket * s,ITERABLE vec) {
        for (auto it = vec.begin();it!=vec.end();++it) {
            if (auto acc = dynamic_cast<core::InputProxy*>(*it)) {
                if (s->getConnectable() == acc->getConnectable()) {
                    return NodeEditor::toPinGui<ExportedPinInput>(acc)->getNode();
                }
            } else if (auto acc = dynamic_cast<core::OutputProxy*>(*it)) {
                if (s->getConnectable() == acc->getConnectable()) {
                    return NodeEditor::toPinGui<ExportedPinOutput>(acc)->getNode();
                }
            }
        }
        return NULL;
    }

    static inline void draw_external_pins_menu(GroupNodeGui * group) {
        // =====================================================
        // EXPORT PINS
        // =====================================================

        const float arrowWidth  = ImGui::GetFrameHeight();

        for (auto node : group->getGroup()->getNodes()) {
            auto child = NodeEditor::toGui(node);
            if (! child) continue;

            if (!ImGui::BeginMenu(child->getName())) continue;

            std::vector<BaseSocket*> sockets;
            for (auto s : child->input_sockets()) sockets.push_back(s);
            for (auto s : child->output_sockets()) sockets.push_back(s);

            float maxNameWidth = 0.0f;
            for (auto s : sockets) {
                float w = ImGui::CalcTextSize(s->getName()).x + 10;
                if (w > maxNameWidth) maxNameWidth = w;
            }

            std::map<NodePinGui*,std::pair<BaseSocket*,BaseSocket*>> pins;
            for (auto s : sockets) {
                if (! s->type()) pins[s->get_pin()].first = s;
                else pins[s->get_pin()].second = s;
            }


            for (auto & [pin, pair] : pins) {
                ImGui::PushID(pin);

                if (pair.first) {
                    auto s = pair.first;
                    auto input = group->getGroup()->inputProxies();
                    NodeExportedContainer * node_export = findExportedSocket(s,input);
                    bool exported = node_export != NULL;

                    ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
                    if (ImGui::ArrowButton("##in", dir)) {
                        if (exported) ed::DeleteNode(node_export->getId());
                        else s->getConnectable()->exportInput(group->getGroup());
                    }
                } else {
                    ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
                }


                ImGui::SameLine();
                ImGui::PushItemWidth(maxNameWidth);

                ImGui::BeginDisabled();
                std::string originalName = pin->getName();
                ImGui::InputText("##readonly", &originalName,ImGuiInputTextFlags_ReadOnly);
                ImGui::EndDisabled();

                ImGui::PopItemWidth();
                ImGui::SameLine();

                if (pair.second) {
                    auto s = pair.second;
                    ImGui::PushID(s);
                    auto output = group->getGroup()->outputProxies();
                    NodeExportedContainer * node_export = findExportedSocket(s,output);
                    bool exported = node_export != NULL;

                    ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
                    if (ImGui::ArrowButton("##out", dir)) {
                        if (exported) ed::DeleteNode(node_export->getId());
                        else s->getConnectable()->exportOutput(group->getGroup());
                    }
                    ImGui::PopID();
                } else {
                    ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
                }

                ImGui::PopID();
            }

            ImGui::EndMenu();
        }
    }

    static inline void draw_link_in_menu(GroupNodeGui * group) {
        draw_creation_socket<core::GroupNode::GroupLinkInputMultiplexor,SocketLink_In,SocketData_In,SocketList>("Link Input",group);
    }

    static inline void draw_link_out_menu(GroupNodeGui * group) {
        draw_creation_socket<core::GroupNode::GroupLinkOutputMultiplexor,SocketLink_Out>("Link Output",group);
    }

    static inline void draw_signal_in_menu(GroupNodeGui * group) {
        draw_creation_socket<core::GroupNode::GroupSignalInputMultiplexor,SocketSignal_In>("Signal Input",group);
    }

    static inline void draw_signal_out_menu(GroupNodeGui * group) {
        draw_creation_socket<core::GroupNode::GroupSignalOutputMultiplexor,SocketSignal_Out>("Signal Output",group);
    }
};



void GroupNodeGui::menuAction(NodeView* /*fw*/)
{
    if (!ImGui::BeginPopup("Node Menu"))
        return;

    if (ImGui::BeginMenu("Export Pins")) {
        GroupMultiplexorCreator::draw_external_pins_menu(this);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Create Multiplexer")) {
        GroupMultiplexorCreator::draw_link_in_menu(this);
        GroupMultiplexorCreator::draw_link_out_menu(this);
        GroupMultiplexorCreator::draw_signal_in_menu(this);
        GroupMultiplexorCreator::draw_signal_out_menu(this);
        ImGui::EndMenu();
    } else m_mux_menu_type = 0;

    ImGui::EndPopup();
}

// void GroupNodeGui::exposePin(BaseSocket* s) {
//     s->setExternalized(true); // marque que ce pin est exposé
//     m_exposed_sockets.insert(s); // m_exposed_sockets = std::set<BaseSocket*>
//     fit_size_to_childs(nullptr); // recalculer la taille pour afficher le pin
// }

// void GroupNodeGui::createMultiplexer(const std::vector<BaseSocket*>& sockets) {
//     MultiplexerSocket* mux = new MultiplexerSocket(sockets);
//     m_exposed_sockets.insert(mux);
//     fit_size_to_childs(nullptr);
// }

void GroupNodeGui::doubleClickAction(NodeView * /*fw*/) {
    is_expanded.setValue(! isExpanded());
}

Vec4f GroupNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_group_color();
}


GroupNodeGui * GroupNodeGui::can_group(ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (getId() == id) return NULL;

    ContextParam const& node_param = p_params.getValue();

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto ap = get_absolute_position();
    auto g_pos = ImVec2(ap[0], ap[1] - getHeaderSize()[1]);
    auto g_sz = ImVec2(node_param.size[0],node_param.size[1]);

    if (pos[0]<g_pos.x) return NULL;
    if (pos[0]>g_pos.x+g_sz.x) return NULL;
    if (pos[1]<g_pos.y) return NULL;
    if (pos[1]>g_pos.y+g_sz.y) return NULL;

    for (auto n : getGroup()->getNodes()) {
        auto gui = NodeEditor::toGui(n);
        if (GroupNodeGui* g = dynamic_cast<GroupNodeGui*>(gui)) {
            auto res = g->can_group(id,fw);
            if (res) return res;
        }
    }

    return this;
}

void GroupNodeGui::renderWidget(int tabs_y, NodeView * fw) {
    if (!isExpanded()) return;
    for (auto node : m_group->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        gui->renderWidget(tabs_y,fw);
    }
}

Iterable<BaseSocket> GroupNodeGui::input_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto node : m_group->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        res.add(gui->input_sockets());
    }

    for (auto a : m_group->inputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->input_sockets());
    }

    return res;
}

Iterable<BaseSocket> GroupNodeGui::output_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto node : m_group->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        res.add(gui->output_sockets());
    }

    for (auto a : m_group->outputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->output_sockets());
    }

    return res;
}

void GroupNodeGui::get_links(std::vector<LinkGui*> & links) {
    for (auto node : m_group->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        gui->get_links(links);
    }

    for (auto a : m_group->inputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : m_group->outputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }
}

float GroupNodeGui::drawHeader(float size) {
    return doDrawHeader(size, getName());
}

}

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

GroupNodeGui::GroupNodeGui()
    : p_name(_init(std::string("group"),"name",""))
    , m_group_id((size_t) this)
    , m_ID(this)
{}

GroupNodeGui::~GroupNodeGui() {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->setGroup(0);
    }
}

void GroupNodeGui::drawTreeMenu(NodeView * ) {
    if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TreePop();
    }
}

void GroupNodeGui::deleteNode() {
    NodeEditor::getContext()->deleteGroup(this);
}

// ------------------------------------------------------------
// Check if a name already exists among exported pins + mux
// ------------------------------------------------------------
bool GroupNodeGui::nameExists(const std::string& name) const
{
    for (auto& n : m_exported_inputs)
        if (n->getName() == name) return true;

    for (auto& n : m_exported_outputs)
        if (n->getName() == name) return true;

    return false;
}

inline std::vector<std::shared_ptr<core::BlockNode::BaseBlockAccessor>>::iterator findExportedSocket(BaseSocket * s,std::vector<std::shared_ptr<core::BlockNode::BaseBlockAccessor>> & vec) {
    for (auto it = vec.begin();it!=vec.end();it++) {
        if (auto acc = std::dynamic_pointer_cast<core::BlockNode::BlockInput>(*it)) {
            if (s->getConnectable() == acc->getInput()) {
                return it;
            }
        } else if (auto acc = std::dynamic_pointer_cast<core::BlockNode::BlockOutput>(*it)) {
            if (s->getConnectable() == acc->getOutput()) {
                return it;
            }
        }
    }
    return vec.end();
}

// inline std::vector<std::shared_ptr<core::BlockNode::BlockOutput>>::iterator findOutputExported(BaseSocket * s,std::vector<std::shared_ptr<core::BlockNode::BlockOutput>> & vec) {
//     for (auto it = vec.begin();it!=vec.end();it++) {
//         if (s->getConnectable() == (*it)->getOutput()) {
//             return it;
//         }
//     }
//     return vec.end();
// }

struct GroupMultiplexorCreator {


    class GroupLinkInputMultiplexor : public core::BlockNode::BaseMultiplexorLinkInputAccessor {
    public:

        using LinkVariant = std::variant<core::BaseDataLinkIn*, core::BaseDataSignal*>;

        GroupLinkInputMultiplexor(GroupNodeGui * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorLinkInputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_data)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_list)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->connect(s);
            for (auto l : m_multiplex_data) l->connect(s);
            for (auto l : m_multiplex_list) l->connect(s);
        }

        void disconnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
            for (auto l : m_multiplex_data) l->disconnect(s);
            for (auto l : m_multiplex_list) l->disconnect(s);
        }

        void add_socket(BaseSocket * s) {
            if (auto socket = dynamic_cast<SocketLink_In*>(s)) {
                m_multiplex_link.insert(socket->getOwner());
            } else if (auto socket = dynamic_cast<SocketData_In*>(s)) {
                m_multiplex_data.insert(socket->getOwner());
            } else if (auto socket = dynamic_cast<SocketList*>(s)) {
                m_multiplex_list.insert(socket->getOwner());
            }
        }

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        core::Iterable<BaseConnectable>::AnyIterable getConnectable() override {
            return core::makeMultiIterable<BaseConnectable>(m_multiplex_link,m_multiplex_data);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<core::BaseDataLinkIn*> m_multiplex_link;
        std::unordered_set<core::BaseDataSignal*> m_multiplex_data;
        std::unordered_set<core::BaseDataListInput*> m_multiplex_list;
    };





    template<class MULTIPLEX, class... SOCKET_TYPE>
    static inline void draw_creation_socket(const char * name,GroupNodeGui * group,unsigned menu_type) {
        if (ImGui::BeginMenu(name)) {
            if (group->m_mux_menu_type != menu_type) {
                group->m_mux_selected_sockets.clear();
                group->m_mux_creation_name.clear();
                group->m_mux_selected_type = NULL;
            }
            group->m_mux_menu_type = menu_type;

            // === Étape 1 : collecter tous les LinkInput ===
            // std::map<std::type_index, std::vector<BaseSocket*>> linkInputByType;
            std::map<BaseSocket*,std::string> display_name;

            for (auto* child : group->getChilds()) {
                std::vector<BaseSocket*> sockets;
                child->gather_sockets(sockets);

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
                group->m_mux_creation_name = group->makeUniqueName("multiplex_in");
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
                auto pin = std::make_shared<MULTIPLEX>(group, group->m_mux_creation_name.c_str(), *group->m_mux_selected_type);

                for (auto & s : group->m_mux_selected_sockets) {
                    if (display_name.count(s))
                        pin->add_socket(s);
                }

                group->m_exported_inputs.push_back(pin);

                // // réinitialiser la sélection
                group->m_mux_selected_sockets.clear();
                group->m_mux_creation_name.clear();
                group->m_mux_selected_type = NULL;
            }

            ImGui::EndMenu();
        }
    }


    static inline void draw_link_in_menu(GroupNodeGui * group) {
        draw_creation_socket<GroupLinkInputMultiplexor,SocketLink_In,SocketData_In,SocketList>("Link Input",group,1);
    }

    static inline void draw_link_out_menu(GroupNodeGui * group) {
        draw_creation_socket<GroupLinkInputMultiplexor,SocketLink_Out>("Link Output",group,2);
    }

    static inline void draw_signal_in_menu(GroupNodeGui * group) {
        draw_creation_socket<GroupLinkInputMultiplexor,SocketSignal_In>("Signal Input",group,3);
    }

    static inline void draw_signal_out_menu(GroupNodeGui * group) {
        draw_creation_socket<GroupLinkInputMultiplexor,SocketSignal_Out>("Signal Output",group,4);
    }
};



void GroupNodeGui::menuAction(NodeView* /*fw*/)
{
    if (!ImGui::BeginPopup("Node Menu"))
        return;

    // =====================================================
    // EXPORT PINS
    // =====================================================
    if (ImGui::BeginMenu("Export Pins"))
    {
        const float arrowWidth  = ImGui::GetFrameHeight();

        for (auto* child : getChilds())
        {
            if (!ImGui::BeginMenu(child->getName())) continue;

            std::vector<BaseSocket*> sockets;
            child->gather_sockets(sockets);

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
                    auto it = findExportedSocket(s,m_exported_inputs);
                    bool exported = it != m_exported_inputs.end();

                    ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
                    if (ImGui::ArrowButton("##in", dir)) {
                        if (exported) m_exported_inputs.erase(it);
                        else {
                            core::BaseConnectable & c = *s->getConnectable();
                            std::string name = makeUniqueName(c.getName());
                            std::shared_ptr<core::BlockNode::BlockInput> wrapper(new core::BlockNode::BlockInput(c,this,name));
                            m_exported_inputs.push_back(wrapper);
                        }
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
                    auto it = findExportedSocket(s,m_exported_outputs);
                    bool exported = it != m_exported_outputs.end();

                    ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
                    if (ImGui::ArrowButton("##out", dir)) {
                        if (exported) m_exported_outputs.erase(it);
                        else {
                            core::BaseConnectable & c = *s->getConnectable();
                            std::string name = makeUniqueName(c.getName());
                            std::shared_ptr<core::BlockNode::BlockOutput> wrapper(new core::BlockNode::BlockOutput(c,this,name));
                            m_exported_outputs.push_back(wrapper);
                        }
                    }
                    ImGui::PopID();
                } else {
                    ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
                }

                ImGui::PopID();
            }

            ImGui::EndMenu();
        }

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

void GroupNodeGui::fit_size_to_childs(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    // node_param.size = m_header_size;

    float border_left = /*ed::GetNodeSize(m_input.getId()).x + */size_padding_x();
    float border_right = /*ed::GetNodeSize(m_output.getId()).x + */size_padding_x();

    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-border_left) g_pos[0] = pos[0]-border_left;
        if (g_pos[1]>pos[1]-m_header_size[1]-15) g_pos[1] = pos[1] - m_header_size[1] -15;
        if (max_pos[0] < pos[0]+sz[0]+border_right) max_pos[0] = pos[0]+sz[0]+border_right;
        if (max_pos[1] < pos[1]+sz[1]+15) max_pos[1] = pos[1]+sz[1]+15;
    }

    node_param.position = g_pos;
    if (isExpanded()) node_param.size = max_pos - g_pos;
    // node_param.size[0] += 40;

    if (node_param.size[0] < m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1] < m_header_size[1]) node_param.size[1] = m_header_size[1];
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
    auto & params = m_params[cid];
    params.position += t;

    auto model_grouped_nodes = getChilds();
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->translate(cid,t);
    }

}

Vec4f GroupNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_group_color();
}

void GroupNodeGui::draw_external_pins(NodeView * fw) {
    std::vector<BaseSocket*> sockets;
    for (auto child : getChilds())
        child->gather_sockets(sockets);

    std::unordered_set<BaseSocket*> socket_set(sockets.begin(), sockets.end());

    std::unordered_set<BaseSocket*> external_socket_in;
    std::unordered_set<BaseSocket*> external_socket_out;

    for (auto* link : visual::NodeEditor::getContext()->getLinks()) {
        auto* in_socket  = link->getInputSocket();
        auto* out_socket = link->getOutputSocket();

        bool in_is_internal  = socket_set.count(in_socket);
        bool out_is_internal = socket_set.count(out_socket);

        if (in_is_internal ^ out_is_internal) {
            // une seule socket est interne → connexion externe
            visual::BaseSocket* internal_socket = in_is_internal ? in_socket : out_socket;

            if (! internal_socket->type()) external_socket_in.insert(internal_socket);
            else external_socket_out.insert(internal_socket);
        }
    }

    double sz_in = 0;
    for (auto s : external_socket_in) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        sz_in = std::max(sz_in,name_size + 40);
    }

    double sz_out = 0;
    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        sz_out = std::max(sz_out,name_size + 40);
    }

    if (external_socket_in.size() || external_socket_out.size()) {
        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(sz_in+sz_out, 0),
                    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    auto p = ImGui::GetCursorPos();
    for (auto s : external_socket_in) {
        s->draw(fw);
        ImGui::SameLine();
        ImGui::Text("%s",s->getName());
    }
    ImGui::SetCursorPosY(p.y);

    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        ImGui::SetCursorPosX(p.x + sz_in + sz_out - 40 - name_size);
        ImGui::Text("%s",s->getName());
        ImGui::SameLine();
        s->draw(fw);
    }

    ImGui::Dummy(ImVec2(0,0));
}

void GroupNodeGui::drawExportedFakeNodes(NodeView* fw) {
    if (!isExpanded()) return;

    ContextParam & node_param = m_params[fw->getContextId()];
    float x0 = node_param.position[0] + size_padding_x(); // bord gauche du groupe
    float y0 = node_param.position[1] + m_header_size[1] + 5; // juste sous le header

    float spacing_y = 25.0f; // espace vertical entre les nœuds

    // --- Inputs exportés (à gauche) ---
    float y = y0;
    for (auto& node : m_exported_inputs) {
        auto pin = NodeEditor::toPinGui<BaseExportedPin>(node.get());
        if (pin) pin->draw_expanded(fw,x0,y);
        y += spacing_y;
    }

    // --- Outputs exportés (à droite) ---
    y = y0;
    for (auto& node : m_exported_outputs) {
        auto pin = NodeEditor::toPinGui<BaseExportedPin>(node.get());
        if (pin) pin->draw_expanded(fw,x0+node_param.size[0]-55,y);
        y += spacing_y;
    }
}

void GroupNodeGui::do_draw(NodeView * fw) {
    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if (!isExpanded()) {
        draw_external_pins(fw);
        node_param.size = { m_header_size[0], m_header_size[1]};
    } else {
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            fit_size_to_childs(fw);
        }
        ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
    }

    ImVec2 p0 = ImVec2(node_param.position[0],node_param.position[1]);
    ImVec2 p1 = p0 + ImVec2(node_param.size[0],node_param.size[1]);
    ImGui::GetWindowDrawList()->AddRectFilled(
                p0,p1,
                ImColor(c[0],c[1],c[2],0.2), ImGui::GetTextLineHeight() * 1.0,ImDrawFlags_RoundCornersAll);

    ed::EndNode();

    ed::PopStyleColor();

    if (isExpanded()) {
        show_nodes(fw);
        drawExportedFakeNodes(fw);
    }
}

GroupNodeGui * GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (! isInContext(cid)) return NULL;
    if (getId() == id) return NULL;

    ContextParam & node_param = m_params[fw->getContextId()];

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto g_pos = ImVec2(node_param.position[0],node_param.position[1]);
    auto g_sz = ImVec2(node_param.size[0],node_param.size[1]);

    if (pos[0]<g_pos.x) return NULL;
    if (pos[0]>g_pos.x+g_sz.x) return NULL;
    if (pos[1]<g_pos.y) return NULL;
    if (pos[1]>g_pos.y+g_sz.y) return NULL;

    auto c = getChilds();
    for (auto it=c.cbegin();it!=c.cend();it++) {
        if (GroupNodeGui * g = dynamic_cast<GroupNodeGui*>(*it)) {
            auto res = g->can_group(cid,id,fw);
            if (res) return res;
        }
    }

    return this;
}

const std::set<BaseNodeGui *> &GroupNodeGui::getChilds() const {
    return m_childs;
}

void GroupNodeGui::setGroup(NodeView * fw, const std::set<BaseNodeGui*> & selectedNodes) {
    for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
        BaseNodeGui* gui = (*it);
        
        auto current_group = NodeEditor::getContext()->getGroup(gui);
        if (current_group) current_group->ungroup(fw,gui);

        gui->setGroup(getGroupId());
    }
    fit_size_to_childs(fw);
}

void GroupNodeGui::show_nodes(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    auto model_grouped_nodes = getChilds();
    auto z_group = ed::GetNodeZPosition(getId());

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        if (!gui->hasParam(fw->getContextId())) {
            //Automatic created nodes !
            gui->setPosition(fw->getContextId(),Vec2d(node_param.position[0]+10,
                             node_param.position[1]+m_header_size[1]+20));

        }

        if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            ed::SetNodeZPosition(gui->getId(),z_group+1);

            auto c = this->getColor(fw);
            ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(c[0],c[1],c[2],255));
            ed::PushStyleVar(ed::StyleVar_NodeBorderWidth,3);
            gui->do_draw(fw);
            ed::PopStyleColor();
            ed::PopStyleVar();
        }
    }
}

float GroupNodeGui::drawHeader(float size) {
    return doDrawHeader(size, p_name.getValue().c_str());
}

}

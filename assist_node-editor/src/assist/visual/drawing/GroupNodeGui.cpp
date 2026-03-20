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
    getNode()->setContainerContext(NULL);
}

// ------------------------------------------------------------
// Check if a name already exists among exported pins + mux
// ------------------------------------------------------------
template<class ITERABLE>
static BaseExternalNodePin * findExportedSocket(BaseSocket * s,ITERABLE vec) {
    for (auto it = vec.begin();it!=vec.end();++it) {
        if (auto acc = dynamic_cast<core::InputProxy*>(*it)) {
            if (s->getConnectable() == acc->getConnectable()) {
                return NodeEditor::toPinGui<BaseExternalNodePin>(acc);
            }
        } else if (auto acc = dynamic_cast<core::OutputProxy*>(*it)) {
            if (s->getConnectable() == acc->getConnectable()) {
                return NodeEditor::toPinGui<BaseExternalNodePin>(acc);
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

    for (auto node : group->getNodeContext()->getNodes()) {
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
                auto input = group->getNodeContext()->inputProxies();
                BaseExternalNodePin * node_export = findExportedSocket(s,input);
                bool exported = node_export != NULL;

                ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
                if (ImGui::ArrowButton("##in", dir)) {
                    if (exported) node_export->querry_deletePin();
                    else s->getConnectable()->exportInput(group->getNodeContext());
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
                auto output = group->getNodeContext()->outputProxies();
                BaseExternalNodePin * node_export = findExportedSocket(s,output);
                bool exported = node_export != NULL;

                ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
                if (ImGui::ArrowButton("##out", dir)) {
                    if (exported) node_export->querry_deletePin();
                    else s->getConnectable()->exportOutput(group->getNodeContext());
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

void GroupNodeGui::menuAction(NodeView* /*fw*/)
{
    if (!ImGui::BeginPopup("Node Menu"))
        return;

    if (ImGui::BeginMenu("Export Pins")) {
        draw_external_pins_menu(this);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Create Multiplexer")) {
        auto context = getNodeContext();
        ImGui::InputText("##muxname", &m_mux_creation_name);

        if (m_mux_creation_name.empty())
            ImGui::BeginDisabled();

        if (ImGui::MenuItem("Input Link")) {
            context->addMultiplexInput(std::make_shared<core::LinkInputMultiplexor>(context, m_mux_creation_name.c_str()));
            m_mux_creation_name = "multiplex";
        }

        if (ImGui::MenuItem("Input Signal")) {
            context->addMultiplexInput(std::make_shared<core::SignalInputMultiplexor>(context, m_mux_creation_name.c_str()));
            m_mux_creation_name = "multiplex";
        }

        if (ImGui::MenuItem("Output Link")) {
            context->addMultiplexOutput(std::make_shared<core::LinkOutputMultiplexor>(context, m_mux_creation_name.c_str()));
            m_mux_creation_name = "multiplex";
        }

        if (ImGui::MenuItem("Output Signal")) {
            context->addMultiplexOutput(std::make_shared<core::SignalOutputMultiplexor>(context, m_mux_creation_name.c_str()));
            m_mux_creation_name = "multiplex";
        }

        if (m_mux_creation_name.empty())
            ImGui::EndDisabled();

        ImGui::EndMenu();
    }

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


ContextNodeGui * GroupNodeGui::can_group(ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (getId() == id) return NULL;

    Vec2d const& size = p_size.getValue();

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto ap = ed::GetNodePosition(m_ID);
    auto g_pos = ImVec2(ap[0], ap[1]);
    auto g_sz = ImVec2(size[0],size[1]);

    if (pos[0] < g_pos.x
     || pos[0] > g_pos.x+g_sz.x
     || pos[1] < g_pos.y
     || pos[1] > g_pos.y+g_sz.y)
        return NULL;

    for (auto n : getNodeContext()->getNodes()) {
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
    for (auto node : getNodeContext()->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        gui->renderWidget(tabs_y,fw);
    }
}

Iterable<BaseSocket> GroupNodeGui::input_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();

    for (auto a : getNodeContext()->inputProxies()) {
        if (a->isMultiplex()) continue;
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->input_sockets());
    }

    for (auto a : getNodeContext()->inputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->input_sockets());
    }

    return res;
}

Iterable<BaseSocket> GroupNodeGui::output_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();

    for (auto a : getNodeContext()->outputProxies()) {
        if (a->isMultiplex()) continue;
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->output_sockets());
    }

    for (auto a : getNodeContext()->outputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->output_sockets());
    }

    return res;
}

Iterable<BaseSocket> GroupNodeGui::all_input_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto node : getNodeContext()->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        res.add(gui->input_sockets());
    }

    res.add(input_sockets());

    return res;
}

Iterable<BaseSocket> GroupNodeGui::all_output_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto node : getNodeContext()->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        res.add(gui->output_sockets());
    }

    res.add(output_sockets());

    return res;
}


void GroupNodeGui::get_links(std::vector<LinkGui*> & links) {
    auto context = getNodeContext();
    for (auto node : context->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        gui->get_links(links);
    }

    for (auto a : context->inputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->outputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->inputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->outputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

}

float GroupNodeGui::drawHeader(float size) {
    return doDrawHeader(size, getName());
}

}

#include "imgui.h"
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

//class GroupSocketIn : public BaseSocket {
//public:
//    GroupSocketIn(BaseSocket * owner, NodePinGui * pin)
//    : BaseSocket(pin)
//    , m_owner(owner)
//    , m_selected(false)
//    {}

//    const char * getPinName() override { return m_owner->getPinName(); }

//    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

//    void drawIcon() const override {
//        m_owner->drawIcon();
//        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
//            m_selected = ImGui::IsItemHovered();
//        }
//    }

//    bool canConnect(BaseSocket * ) override { return false; }

//    void connect(BaseSocket * ) override {}

//    void disconnect(BaseSocket * ) override {}

//    void update_links() override {}

//    SocketType type() const override { return INPUT; }

//    unsigned getNbEvent() override { return 0; }

//    void print_insight() override {
//        ImGui::Text("Link to : ~%s",m_owner->getPinName());
//        ImGui::Separator();
//        m_owner->print_insight();
//    }

//    bool isSelected() { return m_selected; }

//private:
//    BaseSocket * m_owner;
//    mutable bool m_selected;
//};

//class GroupSocketOut : public BaseSocket {
//public:
//    GroupSocketOut(BaseSocket * owner, NodePinGui * pin)
//    : BaseSocket(pin)
//    , m_owner(owner)
//    , m_selected(false)
//    {}

//    const char * getPinName() override { return m_owner->getPinName(); }

//    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

//    void drawIcon() const override {
//        m_owner->drawIcon();
//        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
//            m_selected = ImGui::IsItemHovered() ;
//        }
//    }

//    bool canConnect(BaseSocket * ) override { return false; }

//    void connect(BaseSocket * ) override {}

//    void disconnect(BaseSocket * ) override {}

//    void update_links() override {}

//    SocketType type() const override { return OUTPUT; }

//    unsigned getNbEvent() override { return 0; }

//    void print_insight() override {
//        ImGui::Text("Link to : ~%s",m_owner->getPinName());
//        ImGui::Separator();
//        m_owner->print_insight();
//    }

//    bool isSelected() { return m_selected; }

//private:
//    BaseSocket * m_owner;
//    mutable bool m_selected;
//};

//class GroupNodePinGui : public NodePinGui {
//public:

//    struct OrderedGroupPin {
//        BaseSocket* pin_initial;
//        BaseSocket* pin_group;
//        float y_connection;
//    } ;

//    bool isVisible() const override { return true; }

//    void setVisible(bool ) override {}

//    const std::type_info& getTypeInfo() const override {
//        return typeid(*this);
//    }

//    void get_links(std::vector<LinkGui*> & /*links*/) override {
//        // m_socket->get_links(links);
//    }

//    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
//        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();) {
//            sockets.push_back(it->second.get());
//        }
//        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();) {
//            sockets.push_back(it->second.get());
//        }
//    }


//    float compute_y_connected(BaseSocket* internal,const std::vector<LinkGui*>& links) {
//        auto* ctx =
//            reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(
//                ed::GetCurrentEditor());

//        float sum = 0.0;
//        int count = 0;

//        for (LinkGui* link : links)
//        {
//            // internal -> external
//            if (link->getInputSocket() == internal &&
//                is_internal_socket(link->getOutputSocket()) == -1)
//            {
//                auto* pin = ctx->FindPin(link->getOutputSocket()->getId());
//                if (!pin) continue;

//                ImRect b = pin->GetBounds();
//                sum += (b.Min.y + b.Max.y) * 0.5;
//                ++count;
//            }

//            // external -> internal
//            if (link->getOutputSocket() == internal &&
//                is_internal_socket(link->getInputSocket()) == -1)
//            {
//                auto* pin = ctx->FindPin(link->getInputSocket()->getId());
//                if (!pin) continue;

//                ImRect b = pin->GetBounds();
//                sum += (b.Min.y + b.Max.y) * 0.5;
//                ++count;
//            }
//        }

//        // aucun lien externe → on le pousse en bas
//        return count ? (sum / count) : DBL_MAX;
//    }

//    void clean_links(BaseSocket * s) {
//        for (auto it=m_redirect_links.begin();it!=m_redirect_links.end();) {
//            LinkGui * l = it->second.get();
//            if (l->getInputSocket() == s || l->getOutputSocket() == s) it = m_redirect_links.erase(it);
//            else it++;
//        }
//    }

//    void sync_external_pins(const std::vector<LinkGui*> & links) {
//        std::set<BaseSocket*> external_sockets_in;
//        std::set<BaseSocket*> external_sockets_out;

//        for (unsigned i=0;i<links.size();i++) {
//            auto * link = links[i];

//            auto it_in = is_internal_socket(link->getInputSocket());
//            auto it_out = is_internal_socket(link->getOutputSocket());
//            const bool is_external_in = it_in == -1;
//            const bool is_external_out = it_out == -1;

//            if (! is_external_in && is_external_out) {
//                if (! link->getInputSocket()->type()) external_sockets_in.insert(link->getInputSocket());
//                else external_sockets_out.insert(link->getInputSocket());
//            } else if (is_external_in && ! is_external_out) {
//                if (! link->getOutputSocket()->type()) external_sockets_in.insert(link->getOutputSocket());
//                else external_sockets_out.insert(link->getOutputSocket());
//            }
//        }

//        for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();) {
//            if (external_sockets_in.find(it->first) == external_sockets_in.cend()) {
//                clean_links(it->second.get());
//                it = m_external_pins_in.erase(it);
//            } else it++;
//        }

//        for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();) {
//            if (external_sockets_out.find(it->first) == external_sockets_out.cend()) {
//                clean_links(it->second.get());
//                it = m_external_pins_out.erase(it);
//            } else it++;
//        }

//        for (auto it = external_sockets_in.begin();it!=external_sockets_in.end();it++) {
//            if (m_external_pins_in.find(*it) == m_external_pins_in.cend()) {
//                m_external_pins_in[*it] = std::shared_ptr<GroupSocketIn>(new GroupSocketIn(*it,this));;
//            }
//        }

//        for (auto it = external_sockets_out.begin();it!=external_sockets_out.end();it++) {
//            if (m_external_pins_out.find(*it) == m_external_pins_out.cend()) {
//                m_external_pins_out[*it] = std::shared_ptr<GroupSocketOut>(new GroupSocketOut(*it,this));
//            }
//        }

//        m_external_in_order.clear();
//        m_external_out_order.clear();

//        for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();it++) {
//            m_external_in_order.push_back({it->first, it->second.get(),compute_y_connected(it->first,links)});
//        }

//        for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();it++) {
//            m_external_out_order.push_back({it->first, it->second.get(),compute_y_connected(it->first,links)});
//        }

//        // sort inputs
//        std::sort(m_external_in_order.begin(), m_external_in_order.end(),
//          [&](const OrderedGroupPin & a, const OrderedGroupPin & b) { return a.y_connection < b.y_connection; });

//        // sort outputs
//        std::sort(m_external_out_order.begin(), m_external_out_order.end(),
//          [&](const OrderedGroupPin & a, const OrderedGroupPin & b) { return a.y_connection < b.y_connection; });
//    }

//    void draw_link_redirect(ed::PinId pid1,ed::PinId pid2,const ImColor & c) {
//        auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(pid1);
//        auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(pid2);
//        if (pin1 == NULL || pin2==NULL) return;

//        ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
//        ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
//        ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
//        ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

//        // Contrôle pour une courbe Bezier
//        float dx = (p1.x - p0.x) * 0.5f; // distance horizontale pour les tangentes
//        ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
//        ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

//        ImDrawList* drawList = ImGui::GetWindowDrawList();
//        drawList->AddBezierCubic(
//            p0, p0_ctrl, p1_ctrl, p1,
//            c,
//            3.0f,
//            32 // segments
//        );
//    }

//    void draw_redirect() {
//        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//            if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId() || it->second->isSelected()) {
//                draw_link_redirect(it->first->getId(),it->second->getId(),ImColor(255,0,0,255));
//            }
//        }

//        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//            if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId() || it->second->isSelected()) {
//                draw_link_redirect(it->second->getId(),it->first->getId(),ImColor(255,0,0,255));
//            }
//        }
//    }

//    bool is_alive_link(LinkGui* link, const std::vector<LinkGui*>& links) {
//        return std::find(links.begin(), links.end(), link) != links.end();
//    }

//    int is_internal_socket(BaseSocket* s) {
//        for (unsigned i=0;i<m_internal_sockets.size();i++) {
//            if (m_internal_sockets[i] == s) return i;
//        }
//        return -1;
//    }

//    void redirect_links(std::vector<LinkGui*> & links) {
//        for (auto it = m_redirect_links.begin(); it != m_redirect_links.end(); ) {
//            if (! is_alive_link(it->first,links)) it = m_redirect_links.erase(it);
//            else ++it;
//        }

//        for (unsigned i=0;i<links.size();i++) {
//            auto * link = links[i];

//            auto it_in = is_internal_socket(link->getInputSocket());
//            auto it_out = is_internal_socket(link->getOutputSocket());
//            const bool is_external_in = it_in == -1;
//            const bool is_external_out = it_out == -1;

//            if (! is_external_in && is_external_out) {
//                auto it = m_redirect_links.find(link);

//                if (it == m_redirect_links.end()) {
//                    BaseSocket * in = m_external_pins_in[m_internal_sockets[it_in]].get();
//                    BaseSocket * out = link->getOutputSocket();

//                    std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                    m_redirect_links[link] = l;
//                    links[i] = l.get();
//                } else {
//                    if (m_external_pins_in.find(m_internal_sockets[it_in]) == m_external_pins_in.cend()) m_redirect_links.erase(it);
//                    else links[i] = it->second.get();
//                }
//            } else if (is_external_in && ! is_external_out) {
//                auto it = m_redirect_links.find(link);

//                if (it == m_redirect_links.end()) {
//                    BaseSocket * in = link->getInputSocket();
//                    BaseSocket * out = m_external_pins_out[m_internal_sockets[it_out]].get();

//                    std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                    m_redirect_links[link] = l;
//                    links[i] = l.get();
//                } else {
//                    if (m_external_pins_out.find(m_internal_sockets[it_out]) == m_external_pins_out.cend())  m_redirect_links.erase(it);
//                    else links[i] = it->second.get();
//                }
//            }
//        }
//    }

//    std::vector<BaseSocket *> & getInternalSockets() { return m_internal_sockets; }

//    float calc_input_size() {
//        float res = 0.0;
//        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//            float sz = ImGui::CalcTextSize(it->first->getPinName()).x;
//            res = std::max(res,sz);
//        }
//        return res + 40;
//    }

//    float calc_output_size() {
//        float res = 0.0;
//        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//            float sz = ImGui::CalcTextSize(it->first->getPinName()).x;
//            res = std::max(res,sz);
//        }
//        return res + 40;
//    }

//    void draw_input(NodeView * fw) {
//        if (m_external_in_order.empty()) {
//            ImGui::Dummy(ImVec2(40,0));
//            return;
//        }

//        for (auto it = m_external_in_order.cbegin();it!=m_external_in_order.cend();it++) {
//            (*it).pin_initial->draw(fw);
//            ImGui::SameLine();
//            ImGui::Text("%s",(*it).pin_initial->getPinName());
//        }

//    }

//    void draw_output(NodeView * fw, float sz_x) {
//        if (m_external_out_order.empty()) {
//            ImGui::Dummy(ImVec2(40,0));
//            return;
//        }

//        float px = ImGui::GetCursorPosX();
//        for (auto it = m_external_out_order.cbegin();it!=m_external_out_order.cend();it++) {
//            float sz = ImGui::CalcTextSize((*it).pin_initial->getPinName()).x;
//            ImGui::SetCursorPosX(px + sz_x - sz - 40);
//            ImGui::Text("%s",(*it).pin_initial->getPinName());
//            ImGui::SameLine();
//            (*it).pin_initial->draw(fw);
//        }
//    }

//    void draw_input_redirect(NodeView * fw,float sz_y,bool draw) {
//        if (m_external_in_order.empty()) return;

//        auto py = ImGui::GetCursorPosY();
//        double inc = sz_y / (double) (m_external_in_order.size());
//        for (auto it = m_external_in_order.cbegin();it!=m_external_in_order.cend();it++) {
//            // ImGui::SetCursorPosY(py);
//            (*it).pin_group->draw(fw);
//            ImGui::SameLine();
//            ImGui::Text("%s",(*it).pin_initial->getPinName());
//            py+=inc;

//            if (draw) {
//                draw_link_redirect((*it).pin_group->getId(),
//                                   (it)->pin_initial->getId(),
//                                   ImColor(255,0,0,255));
//            }
//        }
//    }


//    void draw_output_redirect(NodeView * fw, float sz_x,float sz_y,bool draw) {
//        if (m_external_out_order.empty()) return;

//        auto py = ImGui::GetCursorPosY();
//        double inc = sz_y / (double) (m_external_out_order.size());

//        float px = ImGui::GetCursorPosX();
//        for (auto it = m_external_out_order.cbegin();it!=m_external_out_order.cend();it++) {
//            // ImGui::SetCursorPosY(py);
//            float sz = ImGui::CalcTextSize((*it).pin_initial->getPinName()).x;
//            ImGui::SetCursorPosX(px + sz_x - sz - 40);
//            ImGui::Text("%s",(*it).pin_initial->getPinName());
//            ImGui::SameLine();
//            (*it).pin_group->draw(fw);
//            py+=inc;

//            if (draw) {
//                draw_link_redirect((it)->pin_initial->getId(),
//                                   (*it).pin_group->getId(),
//                                   ImColor(255,0,0,255));
//            }
//        }
//    }

//    inline bool has_input() { return m_external_pins_in.size(); }
//    inline bool has_output() { return m_external_pins_out.size(); }




//private:
//    std::map<BaseSocket *, std::shared_ptr<GroupSocketIn> > m_external_pins_in;
//    std::map<BaseSocket *, std::shared_ptr<GroupSocketOut> > m_external_pins_out;
//    std::map<LinkGui *,std::shared_ptr<LinkGui>> m_redirect_links;
//    std::vector<BaseSocket *> m_internal_sockets;

//    std::vector<OrderedGroupPin> m_external_in_order;
//    std::vector<OrderedGroupPin> m_external_out_order;

//    float do_draw(NodeView * ,unsigned ) override {
//        // m_socket->draw(fw);
//        return PIN_ICON_SIZE;
//    }

//};


// class GroupNodePinGui : public NodePinGui {
// public:

//     const std::type_info& getTypeInfo() const override {
//         return typeid(*this);
//     }

//     void get_links(std::vector<LinkGui*> & links) override {
//         // m_socket->get_links(links);
//     }

//     void gather_sockets(std::vector<BaseSocket*> & sockets) {
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();) {
//             sockets.push_back(it->second.get());
//         }
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();) {
//             sockets.push_back(it->second.get());
//         }
//     }

//     void sync_external_pins(const std::vector<LinkGui*> & links) {
//         std::set<BaseSocket*> external_sockets_in;
//         std::set<BaseSocket*> external_sockets_out;

//         for (unsigned i=0;i<links.size();i++) {
//             auto * link = links[i];

//             auto it_in = is_internal_socket(link->getInputSocket());
//             auto it_out = is_internal_socket(link->getOutputSocket());
//             const bool is_external_in = it_in == -1;
//             const bool is_external_out = it_out == -1;

//             if (! is_external_in && is_external_out) {
//                 if (link->getOutputSocket()->type()) external_sockets_out.insert(link->getOutputSocket());
//                 else external_sockets_in.insert(link->getOutputSocket());
//             } else if (is_external_in && ! is_external_out) {
//                 if (link->getInputSocket()->type()) external_sockets_out.insert(link->getInputSocket());
//                 else external_sockets_in.insert(link->getInputSocket());
//             }
//         }

//         for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();) {
//             if (external_sockets_in.find(it->first) == external_sockets_in.cend()) it = m_external_pins_in.erase(it);
//             else it++;
//         }

//         for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();) {
//             if (external_sockets_out.find(it->first) == external_sockets_out.cend()) it = m_external_pins_out.erase(it);
//             else it++;
//         }

//         for (auto it = external_sockets_in.begin();it!=external_sockets_in.end();it++) {
//             if (m_external_pins_in.find(*it) == m_external_pins_in.cend()) {
//                 std::shared_ptr<GroupSocketIn> pin(new GroupSocketIn(*it,this));
//                 m_external_pins_in[*it] = pin;
//             }
//         }

//         for (auto it = external_sockets_out.begin();it!=external_sockets_out.end();it++) {
//             if (m_external_pins_out.find(*it) == m_external_pins_out.cend()) {
//                 std::shared_ptr<GroupSocketOut> pin(new GroupSocketOut(*it,this));
//                 m_external_pins_out[*it] = pin;
//             }
//         }
//     }

//     float draw_pins(NodeView * fw, float sz) {
//         float px = ImGui::GetCursorPosX();
//         float py = ImGui::GetCursorPosY();
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//             it->first->draw(fw);
//         }

//         ImGui::SetCursorPosY(py);
//         ImGui::Dummy(ImVec2(0,0));
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//             ImGui::SetCursorPosX(px + sz - 40);
//             it->first->draw(fw);
//         }

//         return 0.0;
//     }


//     float draw_redirect(NodeView * fw, float sz) {
//         float px = ImGui::GetCursorPosX();
//         float py = ImGui::GetCursorPosY();
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//             it->second->draw(fw);

//             // // if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId()) {
//             //     auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->first->getId());
//             //     auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->second->getId());
//             //     if (pin1 == NULL || pin2==NULL) continue;

//             //     ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
//             //     ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
//             //     ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
//             //     ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

//             //     // Contrôle pour une courbe Bezier
//             //     float dx = (p1.x - p0.x) * 0.3f; // distance horizontale pour les tangentes
//             //     if (dx<0) dx*=-1;
//             //     ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
//             //     ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

//             //     ImDrawList* drawList = ImGui::GetWindowDrawList();
//             //     drawList->AddBezierCubic(
//             //         p0, p0_ctrl, p1_ctrl, p1,
//             //         ImColor(255,255,255,50),
//             //         1.0f,
//             //         32 // segments
//             //     );
//             // // }
//         }

//         ImGui::SetCursorPosY(py);
//         ImGui::Dummy(ImVec2(0,0));
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//             ImGui::SetCursorPosX(px + sz - 40);
//             it->second->draw(fw);

//             // // if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId()) {
//             //     auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->first->getId());
//             //     auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->second->getId());
//             //     if (pin1 == NULL || pin2==NULL) continue;

//             //     ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
//             //     ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
//             //     ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
//             //     ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

//             //     // Contrôle pour une courbe Bezier
//             //     float dx = (p1.x - p0.x) * 0.3f; // distance horizontale pour les tangentes
//             //     if (dx>0) dx*=-1;
//             //     ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
//             //     ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

//             //     ImDrawList* drawList = ImGui::GetWindowDrawList();
//             //     drawList->AddBezierCubic(
//             //         p0, p0_ctrl, p1_ctrl, p1,
//             //         ImColor(255,255,255,50),
//             //         1.0f,
//             //         32 // segments
//             //     );
//             // // }
//         }



//         return 0.0;
//     }

//     bool is_alive_link(LinkGui* link, const std::vector<LinkGui*>& links) {
//         return std::find(links.begin(), links.end(), link) != links.end();
//     }

//     int is_internal_socket(BaseSocket* s) {
//         for (unsigned i=0;i<m_internal_sockets.size();i++) {
//             if (m_internal_sockets[i] == s) return i;
//         }
//         return -1;
//     }

//     void redirect_links(std::vector<LinkGui*> & links) {

//         for (auto it = m_redirect_links.begin(); it != m_redirect_links.end(); ) {
//             if (! is_alive_link(it->first,links)) it = m_redirect_links.erase(it);
//             else ++it;
//         }

//         for (unsigned i=0;i<links.size();i++) {
//             auto * link = links[i];

//             auto it_in = is_internal_socket(link->getInputSocket());
//             auto it_out = is_internal_socket(link->getOutputSocket());
//             const bool is_external_in = it_in == -1;
//             const bool is_external_out = it_out == -1;

//             if (! is_external_in && is_external_out) {
//                 auto it = m_redirect_links.find(link);

//                 if (it == m_redirect_links.end()) {
//                     BaseSocket * in = link->getOutputSocket();
//                     BaseSocket * out = m_external_pins_out[link->getOutputSocket()].get();

//                     std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                     m_redirect_links[link] = l;
//                     links[i] = l.get();
//                 } else {
//                     links[i] = it->second.get();
//                 }
//             } else if (is_external_in && ! is_external_out) {
//                 auto it = m_redirect_links.find(link);

//                 if (it == m_redirect_links.end()) {
//                     BaseSocket * in = m_external_pins_in[link->getInputSocket()].get();
//                     BaseSocket * out = link->getInputSocket();

//                     std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                     m_redirect_links[link] = l;
//                     links[i] = l.get();
//                 } else {
//                     links[i] = it->second.get();
//                 }
//             }
//         }
//     }

//     std::vector<BaseSocket *> & getInternalSockets() { return m_internal_sockets; }


//     float draw_input(NodeView * fw, float sz) {
//         return 0.0;
//     }

//     float draw_output(NodeView * fw, float sz) {
//         return 0.0;
//     }

// private:
//     std::map<BaseSocket *, std::shared_ptr<GroupSocketIn> > m_external_pins_in;
//     std::map<BaseSocket *, std::shared_ptr<GroupSocketOut> > m_external_pins_out;
//     std::map<LinkGui *,std::shared_ptr<LinkGui>> m_redirect_links;
//     std::vector<BaseSocket *> m_internal_sockets;
//     std::vector<std::shared_ptr<LinkGui>> m_pin_links;

//     float do_draw(NodeView * fw,unsigned ) const override {
//         // m_socket->draw(fw);
//         return PIN_ICON_SIZE;
//     }

// };


GroupNodeGui::GroupNodeGui()
    : p_name(_init(std::string("group"),"name",""))
    // , p_expanded(_init(false,"expanded",""))
    , m_group_id((size_t) this)
    , m_ID(this)
{
//    m_groups_pin = std::shared_ptr<GroupNodePinGui>(new GroupNodePinGui());
}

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

void GroupNodeGui::menuAction(NodeView * /*fw*/) {
     if (ImGui::BeginPopup("Node Menu")) {
         ImGui::MenuItem("Add extern Input");
//         ImGui::Text("%s",m_node.lock()->getName().c_str());
//         ImGui::Separator();

//         ActionMenuFactory::draw_as_tree(m_node);

         ImGui::EndPopup();
     }
}

void GroupNodeGui::doubleClickAction(NodeView * /*fw*/) {
// //    if (isExpanded()) group();
// //    else expand();
//     auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
//     BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
//     backend->getActiveWindow()->addPopupWidget(widget,getNode().lock()->getName());
}

void GroupNodeGui::resizeAction(NodeView * /*fw*/) {
//    ImGuiIO& io = ImGui::GetIO();

//    auto it=m_params.find(fw->getContextId());
//    if (it == m_params.cend()) return;
//    ContextParam & params = it->second;

//    Vec2d & pos = params.position;
//    Vec2d & size = params.size;
//    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

//    if (m_click_time!=io.MouseClickedTime[0]) {
//        ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
//        const int CLICK_THRESHOLD = 5;

//        ed::NodeId resize_id(&m_resize);
//        ImVec2 nodePos = ed::GetNodePosition(resize_id);
//        ImVec2 nodeSize = ed::GetNodeSize(resize_id);

//        m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
//        m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
//        m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
//        m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
//        m_click_time = io.MouseClickedTime[0];
//    }

//    if (m_resizing[0]) {
//        size[0] = pos[0] - mouse_pos[0]  + size[0];
//        pos = Vec2d(mouse_pos[0],pos[1]);
//    }

//    if (m_resizing[1]) {
//        size[1] = pos[1] - mouse_pos[1] + size[1];
//        pos = Vec2d(pos[0],mouse_pos[1]);
//    }

//    if (m_resizing[2]) {
//        size[0] = mouse_pos[0] - pos[0];
//    }

//    if (m_resizing[3]) {
//        size[1] = mouse_pos[1] - pos[1];
//    }

//    if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
//    if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];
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
    gather_sockets(sockets);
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
        double name_size = ImGui::CalcTextSize(s->getPinName()).x;
        sz_in = std::max(sz_in,name_size + 40);
    }

    double sz_out = 0;
    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getPinName()).x;
        sz_out = std::max(sz_out,name_size + 40);
    }

    if (external_socket_in.size() || external_socket_out.size()) {
        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sz_in+sz_out-size_padding_x(), 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    auto p = ImGui::GetCursorPos();
    for (auto s : external_socket_in) {
        s->draw(fw);
        ImGui::SameLine();
        ImGui::Text("%s",s->getPinName());
    }
    ImGui::SetCursorPosY(p.y);

    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getPinName()).x;
        ImGui::SetCursorPosX(p.x + sz_in + sz_out - 40 - name_size);
        ImGui::Text("%s",s->getPinName());
        ImGui::SameLine();
        s->draw(fw);
    }

    ImGui::Dummy(ImVec2(0,0));
}

void GroupNodeGui::draw(NodeView * fw) {
//    m_childs.clear();
//    const auto & nodes = core::Context::getRootContext()->getNodes();
//    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
//        auto n = NodeEditor::toGui(*it);
//        if (n == NULL) continue;
//        if (n->getGroup() == getGroupId()) {
//            m_childs.insert(n.get());
//        }
//    }

    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    // ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if (!isExpanded()) {
        draw_external_pins(fw);
//        float sz_in = m_groups_pin->calc_input_size();
//        float sz_out = m_groups_pin->calc_output_size();

//        auto py = ImGui::GetCursorPosY();
//        m_groups_pin->draw_input(fw);

//        ImGui::SetCursorPosX(posc.x + sz_in);
//        ImGui::SetCursorPosY(py);
//        m_groups_pin->draw_output(fw,sz_out);

        // node_param.size[0] = std::max(m_header_size[0], sz_in + 40 + sz_out + size_padding_x());
        node_param.size = { m_header_size[0], m_header_size[1]};
//        node_param.size = {ed::GetNodeSize(getId()).x, ed::GetNodeSize(getId()).y};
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

//    if (isExpanded()) {
//        auto sz_y = node_param.size[1]-m_header_size[1] - size_padding_y();

//        // float sz_in = m_groups_pin->calc_input_size() + space;

//        if(m_groups_pin->has_input()) {
//            ed::BeginNode(m_input.getId());
//                ed::SetNodePosition(m_input.getId(), ImVec2(node_param.position[0],node_param.position[1]+m_header_size[1]));
//                // auto p1 = ImGui::GetCursorPos();
//                // ImGui::Dummy(ImVec2(0,sz_y));
//                // ImGui::SetCursorPos(p1);
//                m_groups_pin->draw_input_redirect(fw,sz_y,ed::IsNodeSelected(m_input.getId()));
//            ed::EndNode();
//        }

//        if(m_groups_pin->has_output()) {
//            auto sz_output = ed::GetNodeSize(m_output.getId());
//            ed::BeginNode(m_output.getId());
//                ed::SetNodePosition(m_output.getId(), ImVec2(node_param.position[0]+node_param.size[0]-sz_output.x,node_param.position[1]+m_header_size[1]));
//                // auto p2 = ImGui::GetCursorPos();
//                // ImGui::Dummy(ImVec2(0,sz_y));
//                // ImGui::SetCursorPos(p2);

//                float sz_out = m_groups_pin->calc_output_size();
//                m_groups_pin->draw_output_redirect(fw,sz_out,sz_y,ed::IsNodeSelected(m_output.getId()));
//            ed::EndNode();
//        }

//        m_groups_pin->draw_redirect();
//    }

    // ImGui::PopStyleVar();
    ed::PopStyleColor();

    if (isExpanded()) {
        show_nodes(fw);
    }

//
//        m_minimum_size = m_header_size;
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


std::set<BaseNodeGui *> GroupNodeGui::getChilds() const {
    std::set<BaseNodeGui *> res;

    for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
        auto gui = (*it);
        if (gui==NULL) continue;

        if (gui->getGroup()==getGroupId())
            res.insert(gui.get());
    }

    const auto & nodes = core::Context::getRootContext()->getNodes();
    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
        auto gui = NodeEditor::toGui((*it).get());
        if (gui==NULL) continue;
        gui->fillGrouped(getGroupId(),res);
            // getGroup()==getGroupId())
            // res.insert(gui.get());
    }

    // // return res;
    // std::vector<ed::NodeId> nodes;
    // nodes.resize(ed::GetNodeCount());
    // unsigned n = ed::GetOrderedNodeIds(nodes.data(),nodes.size());

    // std::cout << "N nodes = " << n << std::endl;
    // for (unsigned i=0;i<nodes.size();i++) {
    //     auto action = nodes[i].AsPointer<NodeActionGui>();
    //     if (auto bgui = dynamic_cast<BaseNodeGui*>(action)) {
    //         if (bgui->p_group.getValue() == getGroupId()) {
    //             res.insert(bgui);
    //         }
    //     }
    // }

    return res;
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
            gui->draw(fw);
            ed::PopStyleColor();
            ed::PopStyleVar();
        }
    }
}


void GroupNodeGui::update_links(std::vector<LinkGui*> & links) {
//    m_groups_pin->getInternalSockets().clear();
//    gather_sockets(m_groups_pin->getInternalSockets());
//    m_groups_pin->sync_external_pins(links);

//    if (isExpanded())
//        m_groups_pin->redirect_links(links);
}


void GroupNodeGui::get_links(std::vector<LinkGui*> & /*links*/) {
    // auto model_grouped_nodes = getChilds();

    // if(isExpanded()) {
    //     // for (BaseNodeGui* gui : model_grouped_nodes)
    //         // gui->get_links(links);
    // } else {
    //     for (BaseNodeGui* gui : model_grouped_nodes)
    //         gui->get_links(links);
    // }
}

float GroupNodeGui::drawHeader(float size) {
    return doDrawHeader(size, p_name.getValue().c_str());
    // double name_size = ImGui::CalcTextSize(p_name.getValue().c_str()).x;

    // double posx = ImGui::GetCursorPosX();
    // ImGui::PushID(&p_expanded);
    // if (isExpanded()) {
    //     if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
    // } else {
    //     if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
    // }
    // ImGui::PopID();

    // ImGui::SameLine();

    // ImGui::SetCursorPosX(posx + (size - name_size) * 0.5);
    // ImGui::TextUnformatted(p_name.getValue().c_str());

    // return name_size;
}

void GroupNodeGui::gather_sockets(std::vector<BaseSocket*> & sockets) const {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->gather_sockets(sockets);
    }
}

}

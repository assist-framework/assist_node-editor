#pragma once

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace ax {
namespace NodeEditor {
// Surcharge de l'opérateur <
// Définition externe de l'opérateur <
inline bool operator<(const ax::NodeEditor::NodeId& a, const ax::NodeEditor::NodeId& b) {
    return a.Get() < b.Get(); // ou tout autre critère
}
}
}

namespace assist::visual {

class GroupPinIn : public GuiPinData {
public:

    GroupPinIn(ConnectablePin * c)
    : GuiPinData(c) {}

    void draw(NodeView * /*fw*/, bool /*callBack*/ = true, int alpha = 255) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, m_hide_all, color, ImColor(32, 32, 32, 255));

        ed::EndPin();
    }

    float draw_child_pins(NodeView * fw,float x,float y,float /*sz*/) {
        if (m_hide_all) {
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                ImGui::SetCursorPosX(x+10);
                ImGui::SetCursorPosY(y+12);

                ed::BeginPin((*it)->getPinDataIn()->getId(), ed::PinKind::Input);
                ImGui::Dummy(ImVec2(1,1));
                ed::EndPin();
            }
            ImGui::SetCursorPosY(y);
            ImGui::Dummy(ImVec2(0,24));
            return 0.0;
        } else {
            float sz_in=0;
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;

                ImGui::SetCursorPosX(x);
                (*it)->getPinDataIn()->draw(fw);
                ImGui::SameLine();
                ImGui::Text("%s",(*it)->getName());

                sz_in=std::max(sz_in,name_size+40);
            }
            return sz_in;
        }
    }

    virtual void menuAction(NodeView * ) override {
         if (ImGui::BeginPopup("Pin Menu")) {
             if (m_hide_all) {
                 if (ImGui::Button("Hide")) {
                     m_hide_all = false;
                     ImGui::CloseCurrentPopup();
                 }
             } else {
                 if (ImGui::Button("Show")) {
                     m_hide_all = true;
                     ImGui::CloseCurrentPopup();
                 }
             }

             ImGui::EndPopup();
         }
    }

    void clear_pins() {
        m_pins.clear();
    }

    void insert(NodePinGui* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return INPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

private:
    std::set<NodePinGui*> m_pins;
    bool m_hide_all;
};

class GroupPinOut : public GuiPinData {
public:

    GroupPinOut(ConnectablePin * c)
    : GuiPinData(c) {}

    void draw(NodeView * /*fw*/, bool /*callBack*/ = true, int alpha = 255) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, m_hide_all, color, ImColor(32, 32, 32, 255));

        ed::EndPin();

    }

    float draw_child_pins(NodeView * fw,float x,float y,float sz) {
        if (m_hide_all) {
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                ImGui::SetCursorPosX(x+sz-20);
                ImGui::SetCursorPosY(y+12);
                ed::BeginPin((*it)->getPinDataOut()->getId(), ed::PinKind::Output);
                ImGui::Dummy(ImVec2(1,1));
                ed::EndPin();
            }
            ImGui::SetCursorPosY(y);
            ImGui::Dummy(ImVec2(0,24));
            return 0.0;
        } else {
            float sz_out=0;
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;

                ImGui::SetCursorPosX(x+sz-name_size-40);
                ImGui::Text("%s",(*it)->getName());
                ImGui::SameLine();
                (*it)->getPinDataOut()->draw(fw);

                sz_out=std::max(sz_out,name_size+40);
            }
            return sz_out;
        }
    }

    virtual void menuAction(NodeView * ) override {
         if (ImGui::BeginPopup("Pin Menu")) {

             if (m_hide_all) {
                 if (ImGui::Button("Hide")) m_hide_all = false;
             } else {
                 if (ImGui::Button("Show")) m_hide_all = true;
             }

             ImGui::EndPopup();
         }
    }

    void clear_pins() {
        m_pins.clear();
    }

    void insert(NodePinGui* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return OUTPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

private:
    std::set<NodePinGui*> m_pins;
    bool m_hide_all;
};

class GroupNodePinGui : public NodePinGui {
public:

    GroupNodePinGui(const std::string & n)
    : m_name(n)
    , m_pin_in(this)
    , m_pin_out(this) {}

    float draw(NodeView * fw,unsigned sz) override {
        auto posc = ImGui::GetCursorPos();

        float name_size = ImGui::CalcTextSize(m_name.c_str()).x;
        ImGui::SetCursorPosX(posc.x + (sz - name_size) * 0.5);
        ImGui::SetCursorPosY(posc.y + 5);
        ImGui::Text("%s",m_name.c_str());

        //fake visible pins
        float sz_in = 0.0;
        if (!m_pin_in.empty()) {
            ImGui::SetCursorPosX(posc.x);
            ImGui::SetCursorPosY(posc.y);
            m_pin_in.draw(fw);
            sz_in = m_pin_in.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_in = ImGui::GetCursorPosY();

        float sz_out = 0.0;
        if (!m_pin_out.empty()) {
            ImGui::SetCursorPosX(posc.x + sz - 30);
            ImGui::SetCursorPosY(posc.y);
            m_pin_out.draw(fw);
            sz_out = m_pin_out.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(py_in,py_out));
        ImGui::Dummy(ImVec2(0,0));

        return std::max(sz_in+sz_out,name_size+55);
    }

    GuiPinData * getPinDataIn() override { return &m_pin_in; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

    virtual core::BaseConnectable::WPtr getBaseConnectable(PinType /*type*/) override {
        return core::BaseConnectable::WPtr();
    }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void clear_pins() {
        m_pin_in.clear_pins();
        m_pin_out.clear_pins();
    }

    void addPinInput(NodePinGui* p) {
        m_pin_in.insert(p);
    }

    void addPinOut(NodePinGui*p) {
        m_pin_out.insert(p);
    }

    bool empty() const {
        return m_pin_in.empty() && m_pin_out.empty();
    }

    const char * getName() override {
        return m_name.c_str();
    }

    void setName(const std::string & n) {
        m_name = n;
    }

private:
    std::string m_name;
    GroupPinIn m_pin_in;
    GroupPinOut m_pin_out;
};

class GroupNodeGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Params<std::string> p_name;
    Params<bool> p_expanded;

    GroupNodeGui()
    : p_name(initParams(&p_name,std::string("group"),"name",""))
    , p_expanded(initParams(&p_expanded,false,"expanded",""))
    , m_ID(this)
    {}

    virtual ~GroupNodeGui() { }

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void drawPins(NodeView * fw,float sz);

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    bool isExpanded() const { return p_expanded.getValue(); }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override { return p_name.getValue().c_str(); }

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & /*parentMap*/) override {}

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const override{ return m_ID; }

    void translate(const std::string & cid,const Vec2d & t) override;

    void resize(const std::string & cid,double w,double h) {
        if (w<m_header_size[0]) w = m_header_size[0];
        if (h<m_header_size[1]) h = m_header_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    void draw_resize(NodeView * fw);

    GroupNodeGui * can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
        if (! isInContext(cid)) return NULL;
        if (getId() == id) return NULL;

        auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
        auto g_pos = ed::GetNodePosition(getId());
        auto g_sz = ed::GetNodeSize(getId());

        if (pos[0]<g_pos.x) return NULL;
        if (pos[0]>g_pos.x+g_sz.x) return NULL;
        if (pos[1]<g_pos.y) return NULL;
        if (pos[1]>g_pos.y+g_sz.y) return NULL;

//        auto & c = getChilds();
        for (auto it=m_global_pin.cbegin();it!=m_global_pin.cend();it++) {
            if (GroupNodeGui * g = dynamic_cast<GroupNodeGui*>(it->first)) {
                auto res = g->can_group(cid,id,fw);
                if (res) return res;
            }
        }

        return this;
    }

    size_t getGroupId() { return m_ID.Get(); }

    void fit_size_to_childs(NodeView *fw);

    inline void renderWidget(int /*tabs_y*/, NodeView * /*fw*/) override {}

//    std::set<BaseNodeGui*> & getChilds() { return m_childs; }

    void getPins(std::set<NodePinGui *> &pins) override;

    void setGroup(const std::set<BaseNodeGui*> selectedNodes) {
        for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
            BaseNodeGui* gui = (*it);

            if (m_global_pin.find(gui) == m_global_pin.cend()) {
                // construit l'objet directement
                m_global_pin.emplace(std::piecewise_construct,
                                     std::forward_as_tuple(gui),
                                     std::forward_as_tuple(gui->getName()));

//                m_global_pin[gui] = std::move(GroupNodePinGui(gui->getName()));
                gui->p_group.setValue(getGroupId());
            }
        }
    }

    bool hasChild(BaseNodeGui * gui) {
        return gui->p_group.getValue() == getGroupId();
    }

    void ungroup(BaseNodeGui * gui) {
        gui->p_group.setValue(0);
        m_global_pin.erase(gui);
    }

private:
    ed::NodeId m_ID;
//    std::set<BaseNodeGui*> m_childs;
    std::map<BaseNodeGui*,GroupNodePinGui> m_global_pin;
//    std::map<BaseNodeGui*,GroupPinOut> m_pin_out;

protected:

    //Pin IN
    void find_pins(const std::vector<LinkGui* > & links, std::set<GuiPinData*>  & rendered_in, std::set<GuiPinData*>  & rendered_out, const std::set<NodePinGui *> &pin_in_nodes);

};

}


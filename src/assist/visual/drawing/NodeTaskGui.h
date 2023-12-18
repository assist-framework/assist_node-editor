#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>


namespace assist::visual {


class TaskPinGui : public core::InternalDataContainer::InternalData, public virtual Connectable {
public :

    typedef std::shared_ptr<TaskPinGui> SPtr;

    virtual ~TaskPinGui() {}

    virtual float draw(NodeView * fw,unsigned size) = 0;

    virtual void draw_links(NodeView * ) = 0;

    virtual std::string getInternalDataName() { return "TaskPinGui"; }
};


class NodeTaskGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    NodeTaskGui(core::TaskNode::WPtr node)
    : m_node(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(unsigned cid,NodeView * fw) override;

    void draw_links(unsigned cid,NodeView * fw) override;

    void show_terminal() {
        if (!ImGui::Begin("Terminal", &m_show_temrinal)) {
            ImGui::End();
            return;
        }

        ImGui::End();
    }

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            auto view_node = core::helper::TreeElement::create("NodeTaskGui");
            view_node->setAttribute("context",it->first);
            view_node->setAttribute("position",it->second);
            currXmlElem->insertEndChild(view_node);
        }
    }

    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
        unsigned cid = 0;
        Vec2d pos;

        loadedInternalData->getAttribute("context",cid);
        loadedInternalData->getAttribute("position",pos);

        m_params[cid] = pos;
    }

    void dragAction(unsigned cid,NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

    Vec2d getSize(unsigned cid) const override {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();

        auto sz = ed::GetNodeSize(this->getId());
        return Vec2d(sz.x,sz.y);
    }

    Vec2d getPosition(unsigned cid) const override {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second;
    }

    inline void setPosition(unsigned cid,double x,double y) override {
        m_params[cid] = Vec2d(x,y);
    }

    inline void setPosition(unsigned cid,const Vec2d & size) {
        setPosition(cid,size[0],size[1]);
    }

    core::BaseNode::WPtr getNode() override { return m_node; }

    inline bool isInContext(unsigned cid) const {
        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    inline void addToContext(unsigned cid) override {
        if (isInContext(cid)) return;
        m_params[cid] = m_params[0];
    }

    inline void delToContext(unsigned cid) override {
        if (cid == 0) return;
        m_params.erase(cid);
    }

    void getActiveContexts(std::set<unsigned> & ctx) {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            ctx.insert(it->first);
        }
    }

private:
    core::TaskNode::WPtr m_node;
    std::map<unsigned,Vec2d > m_params;
    float m_right_column;
    bool m_show_temrinal;
};

}


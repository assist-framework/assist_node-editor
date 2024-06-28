#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    NodeTaskGui(core::TaskNode::WPtr node)
    : m_node(node)
    , m_task_hovered(NULL)
    , m_resize(this) {
        auto n = m_node.lock();
        for (auto it=n->getParams().cbegin();it!=n->getParams().cend();it++) {
            if (dynamic_cast<core::BaseDataOut*>((*it).get())) {
                (*it)->internalData().get_or_create<ParamExportOut>();
            }
        }

        for (auto it=n->getInputSignals().cbegin();it!=n->getInputSignals().cend();it++) {
            if (dynamic_cast<core::BaseSignalIn*>((*it).get())) {
                (*it)->internalData().get_or_create<ParamExportIn>();
            }
        }

        for (auto it=n->getOutputSignals().cbegin();it!=n->getOutputSignals().cend();it++) {
            if ((*it).get() == &n->signal_disconnection) continue;
            if ((*it).get() == &n->signal_connection) continue;

            if (dynamic_cast<core::BaseSignalOut*>((*it).get())) {
                (*it)->internalData().get_or_create<ParamExportOut>();
            }
        }

    }

    virtual ~NodeTaskGui() { }

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    void draw(NodeView * fw) override;

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode::WPtr getNode() override { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(NodeView * fw);

    void renderWidget(int , NodeView * ) override;

    core::TaskNode::WPtr getTask() { return m_node; }

private:
    core::TaskNode::WPtr m_node;
    float m_right_column;
    core::LocalTask * m_task_hovered;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<NodeTaskGui> m_resize;

};

}


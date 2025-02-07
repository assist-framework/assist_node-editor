#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

class NodeLayout : public BaseMenuNodeEditor {
    friend class MenuNodeView;
public:

    NodeLayout();

    void draw(NodeView * view) override;

    void showGraphEdit(NodeView *);

    void doGraphPlanar(NodeView *);

    void postDraw(NodeView * view) override;

    const char * name() const override { return "layout"; }

private:

    double m_min_x,m_min_y;
    double m_max_x,m_max_y;
    double m_size_x,m_size_y;
    double m_max_node_size_x,m_max_node_size_y;

    float m_attraction;
    int   m_attractionPower;
    float m_repulsion;
    int   m_repulsionPower;
    int m_coolingIterations;
    double m_coolingTemp;

    bool m_drawing;
    bool m_recompute_center;
};

}

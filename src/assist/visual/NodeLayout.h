#pragma once

#include <assist/core/model/TaskNode.h>

namespace assist::visual {

class NodeView;

class NodeLayout {
public:

    NodeLayout(NodeView *);

    void draw(NodeView * );

    void showGraphEdit(NodeView *);

    void doGraphPlanar(NodeView *);

    void node_draw(NodeView * view);

private:
    bool m_showGraphEdit;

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


    bool m_recompute_center;
};

}

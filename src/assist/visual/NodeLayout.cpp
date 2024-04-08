#include <assist/visual/NodeLayout.h>
#include <assist/visual/NodeView.h>

#include <boost/graph/properties.hpp>
#include <boost/graph/graph_traits.hpp>
#include <boost/graph/planar_canonical_ordering.hpp>
#include <boost/graph/make_connected.hpp>
#include <boost/graph/make_maximal_planar.hpp>
#include <boost/graph/fruchterman_reingold.hpp>
#include <boost/graph/random_layout.hpp>
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/topology.hpp>
#include <boost/random/linear_congruential.hpp>
#include <boost/shared_ptr.hpp>

using namespace boost;

namespace assist::visual {

NodeLayout::NodeLayout(NodeView *)
: m_min_x(0.0)
, m_min_y(0.0)
, m_max_x(0.0)
, m_max_y(0.0)
, m_size_x(500.0)
, m_size_y(500.0)
, m_max_node_size_x(0.0)
, m_max_node_size_y(0.0)
, m_attraction(10.0)
, m_attractionPower(2)
, m_repulsion(0.1)
, m_repulsionPower(2)
, m_coolingIterations(100)
, m_coolingTemp(5.0)
, m_recompute_center(true)
{
    m_showGraphEdit = false;
}


void NodeLayout::draw(NodeView * view) {
    if(ImGui::Button("Graph Layout")) {
        m_showGraphEdit = true;
        m_recompute_center = true;
    }


    showGraphEdit(view);
}

void NodeLayout::node_draw(NodeView * view) {
    if (!m_showGraphEdit) return;

    if (ed::GetSelectedObjectCount() == 0) {
        m_recompute_center = true;
        return;
    }

    if (m_recompute_center) {
        Vec2d G = Vec2d();

        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        selectedNodes.resize(nodeCount);

        m_max_node_size_x = std::numeric_limits<double>::min();
        m_max_node_size_y = std::numeric_limits<double>::min();
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;


            G+=nodegui->getPosition(view->getContextId());

            auto sz = ed::GetNodeSize(node);
            if (sz.x>m_max_node_size_x) m_max_node_size_x = sz.x;
            if (sz.y>m_max_node_size_y) m_max_node_size_y = sz.y;
        }
        G*=1.0/nodeCount;

        m_min_x = G[0] - m_size_x;
        m_min_y = G[1] - m_size_y;
        m_max_x = G[0] + m_size_x;
        m_max_y = G[1] + m_size_y; // real dimenstion in boost
    }

    ImVec2 p0(m_min_x,m_min_y);
    ImVec2 p1(m_max_x + m_max_node_size_x,m_max_y + m_max_node_size_y);

    if (p0.x<view->getClipRect().Min.x) p0.x = view->getClipRect().Min.x;
    if (p0.y<view->getClipRect().Min.y) p0.y = view->getClipRect().Min.y;
    if (p1.x>view->getClipRect().Max.x) p1.x = view->getClipRect().Max.x;
    if (p1.y>view->getClipRect().Max.y) p1.y = view->getClipRect().Max.x;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRect(p0, p1, IM_COL32(90, 90, 120, 255),1.0,0,5.0);
}

void NodeLayout::showGraphEdit(NodeView * view) {
    if (!m_showGraphEdit) return;

    if (!ImGui::Begin("GraphEdit", &m_showGraphEdit))
    {
        ImGui::End();
        return;
    }

    if (ImGui::InputDouble("SizeX",&m_size_x)) m_recompute_center = true;
    if (ImGui::InputDouble("SizeY",&m_size_y)) m_recompute_center = true;

    ImGui::InputFloat("attraction",&m_attraction);
    ImGui::InputInt("attractionPower",&m_attractionPower);
    ImGui::InputFloat("repulsion",&m_repulsion);
    ImGui::InputInt("repulsionPower",&m_repulsionPower);
    ImGui::InputInt("coolingIterations",&m_coolingIterations);
    ImGui::InputDouble("coolingTemp",&m_coolingTemp);

    if(ImGui::Button("Compute Graph Position")) {
        doGraphPlanar(view);
        m_recompute_center = false;
    }

    ImGui::End();
}

inline void addDataNodeInGraph(DataNodeGui * gui,
                        std::map<unsigned,BaseNodeGui*> & map_graph_nodes_id,
                        std::map<Connectable*,unsigned> & map_graph_pin_owner,
                        std::vector<LinkGui*> & links,
                        unsigned & global_id) {

    unsigned my_id = global_id++;

    map_graph_nodes_id[my_id] = gui;
    map_graph_pin_owner[gui] = my_id;

    gui->getLinks(links);
}

inline void addTaskNodeInGraph(NodeTaskGui * gui,
                        std::map<unsigned,BaseNodeGui*> & map_graph_nodes_id,
                        std::map<Connectable*,unsigned> & map_graph_pin_owner,
                        std::vector<LinkGui*> & links,
                        unsigned & global_id) {

    auto basenode = gui->getNode().lock();
    if (! basenode) return;

    auto node = std::dynamic_pointer_cast<core::TaskNode>(basenode);
    if (! node) return;

    unsigned my_id = global_id++;

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }

//    for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
//        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>().lock();
//        if (! data_link) continue;
//        map_graph_nodes_id[my_id] = gui;
//        map_graph_pin_owner[data_link.get()] = my_id;
//        data_link->getLinks(links);
//    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        NodePinGui::SPtr data_link = (*it)->internalData().get<NodePinGui>();
        if (! data_link) continue;
        map_graph_nodes_id[my_id] = gui;
        map_graph_pin_owner[data_link.get()] = my_id;
        data_link->getLinks(links);
    }
}

void NodeLayout::doGraphPlanar(NodeView * view) {
    std::map<unsigned,BaseNodeGui*> map_graph_nodes_id;
    std::map<Connectable*,unsigned> map_graph_pin_owner;
    std::vector<LinkGui*> m_links;

    unsigned global_id = 0;

#if 0
    for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
        DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();
        if (! gui) continue;
        addDataNodeInGraph(gui,map_graph_nodes_id,map_graph_pin_owner,m_links,global_id);
    }

    for (auto it_task=core::Context::getRootContext()->getTasks().cbegin();it_task!=core::Context::getRootContext()->getTasks().cend();it_task++) {
        NodeTaskGui * gui = (*it_task)->internalData().get<BaseNodeGui,NodeTaskGui>();
        if (! gui) continue;
        addTaskNodeInGraph(gui,map_graph_nodes_id,map_graph_pin_owner,m_links,global_id);
    }
#else
    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        NodeActionGui * actiongui = (*it).AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) continue;

        if (DataNodeGui * data = dynamic_cast<DataNodeGui*>(nodegui)) {
            addDataNodeInGraph(data,map_graph_nodes_id,map_graph_pin_owner,m_links,global_id);
        } else if (NodeTaskGui * task = dynamic_cast<NodeTaskGui*>(nodegui)) {
            addTaskNodeInGraph(task,map_graph_nodes_id,map_graph_pin_owner,m_links,global_id);
        }
    }
#endif

    // Create the graph - a maximal planar graph on 7 vertices. The functions
    // planar_canonical_ordering and chrobak_payne_straight_line_drawing both
    // require a maximal planar graph. If you start with a graph that isn't
    // maximal planar (or you're not sure), you can use the functions
    // make_connected, make_biconnected_planar, and make_maximal_planar in
    // sequence to add a set of edges to any undirected planar graph to make
    // it maximal planar.

    typedef boost::rectangle_topology<> topology_type;
    typedef topology_type::point_type point_type;

    typedef adjacency_list< listS, vecS, undirectedS,property< vertex_name_t, std::string > > Graph;

    Graph g(global_id);
    for (unsigned i=0;i<m_links.size();i++) {
        auto pin_in = m_links[i]->getPinIn();
        auto pin_out = m_links[i]->getPinOut();

        if (pin_in == NULL) continue;
        if (pin_out == NULL) continue;

        auto it1 = map_graph_pin_owner.find(pin_in->getOwner());
        auto it2 = map_graph_pin_owner.find(pin_out->getOwner());

        if (it1 == map_graph_pin_owner.cend()) continue;
        if (it2 == map_graph_pin_owner.cend()) continue;

        unsigned id1 = it1->second;
        unsigned id2 = it2->second;

        add_edge(id1,id2,g);
    }

    typedef std::vector< point_type > PositionVec;
    PositionVec position_vec(num_vertices(g));

    typedef iterator_property_map< PositionVec::iterator, property_map< Graph, vertex_index_t >::type > PositionMap;

    PositionMap position(position_vec.begin(), get(vertex_index, g));

//    double width = m_scale_x;
//    double height = m_scale_y;

    minstd_rand gen;

#if 0
    topology_type topo(gen, 0, 0, m_scale_x, m_scale_y);
    random_graph_layout(g, position, topo);
#else
    double min_x = std::numeric_limits<double>::max();
    double min_y = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double max_y = std::numeric_limits<double>::min();
    graph_traits< Graph >::vertex_iterator vip, vi_endp;
    for (boost::tie(vip, vi_endp) = vertices(g); vip != vi_endp; ++vip) {
        unsigned nodeid = *vip;
        auto it = map_graph_nodes_id.find(nodeid);
        if (it==map_graph_nodes_id.cend()) continue;

        BaseNodeGui * node = it->second;
        auto pos = node->getPosition(view->getContextId());
        auto size = node->getSize(view->getContextId());
//        pos[0];
//        pos[1];

        position[*vip][0] = pos[0] + size[0] * 0.5;
        position[*vip][1] = pos[1] + size[1] * 0.5;

        if (pos[0] < min_x) min_x=pos[0];
        if (pos[0] > max_x) max_x=pos[0];

        if (pos[1] < min_y) min_y=pos[1];
        if (pos[1] > max_y) max_y=pos[1];
    }
    topology_type topo(gen, m_min_x, m_min_y, m_max_x, m_max_y);
#endif
//    topology_type topo(gen, 0, 0, m_scale_x, m_scale_y);

    const auto attraction =
        [=](auto /*e*/, double k, double d, const auto& ) -> double {
        return m_attraction * std::pow(d, m_attractionPower) / k;
    };
    const auto repulsion =
        [=](auto /*v1*/, auto /*v2*/, double k, double d, const auto&) -> double {
        return m_repulsion * std::pow(k, m_repulsionPower) / d;
    };

    const auto force_pairs = all_force_pairs();
    const auto cooling = linear_cooling<double>(m_coolingIterations, m_coolingTemp);

    auto displacements = std::vector<typename topology_type::point_difference_type>(global_id);

    fruchterman_reingold_force_directed_layout(g, position, topo,
                                               attraction,
                                               repulsion,
                                               force_pairs,
                                               cooling,
                                               make_iterator_property_map(displacements.begin(),
                                                                          boost::identity_property_map{}));

//    fruchterman_reingold_force_directed_layout(g, position, topo,
//                                               attraction,
//                                                   repulsion,
//                                                   force_pairs,
//                                                   cooling,
//                                               make_iterator_property_map(displacements.begin(),
//                                                                          boost::identity_property_map{}));

    graph_traits< Graph >::vertex_iterator vi, vi_end;
    for (boost::tie(vi, vi_end) = vertices(g); vi != vi_end; ++vi)
    {
        unsigned nodeid = *vi;
        auto it = map_graph_nodes_id.find(nodeid);
        if (it==map_graph_nodes_id.cend()) continue;

        BaseNodeGui * node = it->second;
//        node->setPosition(view->getContextId(),
//                          position[*vi][0] * ,
//                          position[*vi][1] * m_scale_y);

        node->setPosition(view->getContextId(),
                          position[*vi][0],
                          position[*vi][1]);
    }
}

}

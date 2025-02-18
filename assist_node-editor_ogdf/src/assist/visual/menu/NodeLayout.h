#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>
#include <ogdf/basic/Graph.h>
#include <ogdf/energybased/FMMMLayout.h>
#include <ogdf/basic/GraphAttributes.h>
#include <iostream>
#include <ogdf/basic/Graph.h>
#include <ogdf/basic/GraphAttributes.h>
#include <ogdf/energybased/SpringForceModel.h>
#include <ogdf/fileformats/GraphIO.h>
#include <ogdf/energybased/DavidsonHarelLayout.h>
#include <ogdf/energybased/MultilevelLayout.h>
#include <ogdf/energybased/NodeRespecterLayout.h>
#include <ogdf/energybased/FMMMLayout.h>
#include <ogdf/energybased/GEMLayout.h>
#include <ogdf/energybased/TutteLayout.h>
#include <ogdf/planarlayout/BiconnectedShellingOrder.h>
#include <ogdf/misclayout/BertaultLayout.h>

namespace assist::visual::menu {

class OgdfNodeLayout : public BaseMenuNodeEditor {
    friend class MenuNodeView;
public:


    OgdfNodeLayout() {
        m_layout_selection.push_back("NodeRespecterLayout");
        m_layout_selection.push_back("MultilevelLayout");
        m_layout_selection.push_back("DavidsonHarelLayout");
        m_layout_selection.push_back("FMMMLayout");
        m_layout_selection.push_back("GEMLayout");
        m_layout_selection.push_back("TutteLayout");
        m_layout_selection.push_back("BertaultLayout");

        m_selected_layout = 0;
        m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::NodeRespecterLayout());
    }

    void menu_Layout(ogdf::NodeRespecterLayout * l) {
        // Récupération des valeurs initiales
        double bendNormalizationAngle = l->getBendNormalizationAngle();
        double desiredMinEdgeLength = l->getDesiredMinEdgeLength();
        double dummyInsertionThreshold = l->getDummyInsertionThreshold();
        double gravitation = l->getGravitation();
        double dummiesPerEdge = l->getInitDummiesPerEdge();
        double initialTemperature = l->getInitialTemperature();
        double maxDisturbance = l->getMaxDisturbance();
        double maxDummiesPerEdge = l->getMaxDummiesPerEdge();
        double minDistCC = l->getMinDistCC();
        double minimalTemperature = l->getMinimalTemperature();
        double numberOfIterations = l->getNumberOfIterations();
        double oscillationAngle = l->getOscillationAngle();
        double pageRatio = l->getPageRatio();
        auto postProcessing = l->getPostProcessing();
        double randomInitialPlacement = l->getRandomInitialPlacement();
        double repulsionDistance = l->getRepulsionDistance();
        double temperatureDecreaseOffset = l->getTemperatureDecreaseOffset();

        // Interface ImGui pour ajuster les paramètres
        if (ImGui::InputDouble("Bend Normalization Angle", &bendNormalizationAngle))
            l->setBendNormalizationAngle(bendNormalizationAngle);

        if (ImGui::InputDouble("Desired Min Edge Length", &desiredMinEdgeLength))
            l->setDesiredMinEdgeLength(desiredMinEdgeLength);

        if (ImGui::InputDouble("Dummy Insertion Threshold", &dummyInsertionThreshold))
            l->setDummyInsertionThreshold(dummyInsertionThreshold);

        if (ImGui::InputDouble("Gravitation", &gravitation))
            l->setGravitation(gravitation);

        if (ImGui::InputDouble("Dummies Per Edge", &dummiesPerEdge))
            l->setInitDummiesPerEdge(dummiesPerEdge);

        if (ImGui::InputDouble("Initial Temperature", &initialTemperature))
            l->setInitialTemperature(initialTemperature);

        if (ImGui::InputDouble("Max Disturbance", &maxDisturbance))
            l->setMaxDisturbance(maxDisturbance);

        if (ImGui::InputDouble("Max Dummies Per Edge", &maxDummiesPerEdge))
            l->setMaxDummiesPerEdge(maxDummiesPerEdge);

        if (ImGui::InputDouble("Min Dist CC", &minDistCC))
            l->setMinDistCC(minDistCC);

        if (ImGui::InputDouble("Minimal Temperature", &minimalTemperature))
            l->setMinimalTemperature(minimalTemperature);

        if (ImGui::InputDouble("Number of Iterations", &numberOfIterations))
            l->setNumberOfIterations(numberOfIterations);

        if (ImGui::InputDouble("Oscillation Angle", &oscillationAngle))
            l->setOscillationAngle(oscillationAngle);

        if (ImGui::InputDouble("Page Ratio", &pageRatio))
            l->setPageRatio(pageRatio);

        unsigned pp = (unsigned) postProcessing;
        std::vector<std::string> post_processsing = {"None", "KeepMultiEdgeBends", "Complete"};
        if (visual::comboSelection(post_processsing,pp,std::string("Post Processing Mode"))) {
            if (pp == 0) l->setPostProcessing(ogdf::NodeRespecterLayout::PostProcessingMode::None);
            else if (pp == 1) l->setPostProcessing(ogdf::NodeRespecterLayout::PostProcessingMode::KeepMultiEdgeBends);
            else if (pp == 2) l->setPostProcessing(ogdf::NodeRespecterLayout::PostProcessingMode::Complete);
        }

        if (ImGui::InputDouble("Random Initial Placement", &randomInitialPlacement))
            l->setRandomInitialPlacement(randomInitialPlacement);

        if (ImGui::InputDouble("Repulsion Distance", &repulsionDistance))
            l->setRepulsionDistance(repulsionDistance);

        if (ImGui::InputDouble("Temperature Decrease Offset", &temperatureDecreaseOffset))
            l->setTemperatureDecreaseOffset(temperatureDecreaseOffset);
    }

    void menu_Layout(ogdf::MultilevelLayout * /*l*/) {

    }

    void menu_Layout(ogdf::DavidsonHarelLayout * l) {
        // Récupération des valeurs initiales
        double attractionWeight = l->getAttractionWeight();
        double nodeOverlapWeight = l->getNodeOverlapWeight();
        double numberOfIterations = l->getNumberOfIterations();
        double planarityWeight = l->getPlanarityWeight();
        double repulsionWeight = l->getRepulsionWeight();
        double startTemperature = l->getStartTemperature();

        // Interface ImGui pour ajuster les paramètres
        if (ImGui::InputDouble("Attraction Weight", &attractionWeight))
            l->setAttractionWeight(attractionWeight);

        if (ImGui::InputDouble("Node Overlap Weight", &nodeOverlapWeight))
            l->setNodeOverlapWeight(nodeOverlapWeight);

        if (ImGui::InputDouble("Number of Iterations", &numberOfIterations))
            l->setNumberOfIterations(numberOfIterations);

        if (ImGui::InputDouble("Planarity Weight", &planarityWeight))
            l->setPlanarityWeight(planarityWeight);

        if (ImGui::InputDouble("Repulsion Weight", &repulsionWeight))
            l->setRepulsionWeight(repulsionWeight);

        if (ImGui::InputDouble("Start Temperature", &startTemperature))
            l->setStartTemperature(startTemperature);
    }

    void menu_Layout(ogdf::FMMMLayout * /*l*/) {}

    void menu_Layout(ogdf::GEMLayout * /*l*/) {}

    void menu_Layout(ogdf::TutteLayout * /*l*/) {}

    void menu_Layout(ogdf::BertaultLayout * /*l*/) {}

    void draw(NodeView * v) override {
        if (visual::comboSelection(m_layout_selection,m_selected_layout,std::string("Layout"))) {
            if (m_selected_layout == 0) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::NodeRespecterLayout());
            } else if (m_selected_layout == 1) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::MultilevelLayout());
            } else if (m_selected_layout == 2) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::DavidsonHarelLayout());
            } else if (m_selected_layout == 3) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::FMMMLayout());
            } else if (m_selected_layout == 4) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::GEMLayout());
            } else if (m_selected_layout == 5) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::TutteLayout());
            } else if (m_selected_layout == 6) {
                m_layout = std::shared_ptr<ogdf::LayoutModule>(new ogdf::BertaultLayout());
            } else m_layout = NULL;
        }


        if (auto l = std::dynamic_pointer_cast<ogdf::NodeRespecterLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::MultilevelLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::DavidsonHarelLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::FMMMLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::GEMLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::TutteLayout>(m_layout)) {
            menu_Layout(l.get());
        } else if (auto l = std::dynamic_pointer_cast<ogdf::BertaultLayout>(m_layout)) {
            menu_Layout(l.get());
        }

        if (m_layout) {
            if(ImGui::Button("Compute Graph Position")) {
                compute_ogdf(v);
            }
        }

        ImGui::Separator();
    }

    void compute_subnodes(size_t groupid, NodeView * v) {
        std::vector<core::BaseNode::SPtr> local_nodes;

#ifdef NOGROUP
        for (auto it = core::Context::getRootContext()->getNodes().cbegin(); it != core::Context::getRootContext()->getNodes().cend(); it++) {
            std::shared_ptr<BaseNodeGui> gui = (*it)->internalData().get<BaseNodeGui>();
            if (! gui) continue;
            if (! gui->isInContext(v->getContextId())) continue;

            if (gui->getGroupId() == groupid) {
                if (GroupNodeGui::SPtr group = std::dynamic_pointer_cast<GroupNodeGui>(gui)) {
                    compute_subnodes(group->getNodeId(),v);
                }
                local_nodes.push_back(*it);
            }
        }
#endif
        // Créer un graphe
        ogdf::Graph G;

        // Associer des attributs pour position, forme, etc.
        ogdf::GraphAttributes GA(G, ogdf::GraphAttributes::nodeGraphics | ogdf::GraphAttributes::edgeGraphics);

        std::map<BaseNodeGui*,ogdf::node> nodeDataMap;
        std::vector<LinkGui*> links;

        // Valeurs initiales pour la boîte englobante
        double minX = std::numeric_limits<double>::max();
        double minY = std::numeric_limits<double>::max();
        double maxX = std::numeric_limits<double>::lowest();
        double maxY = std::numeric_limits<double>::lowest();

        // Associer les nœuds avec leurs positions et tailles initiales
        for (auto it = local_nodes.cbegin(); it != local_nodes.cend(); it++) {
            core::BaseNode::SPtr node = *it;

            auto ogdf_node = G.newNode();

            std::shared_ptr<BaseNodeGui> gui = node->internalData().get<BaseNodeGui>();
            if (! gui) continue;

            if (!gui->isInContext(v->getContextId())) continue;

            GA.x(ogdf_node) = gui->getPosition(v->getContextId())[0];  // Position X du nœud
            GA.y(ogdf_node) = gui->getPosition(v->getContextId())[1];  // Position Y du nœud
            GA.width(ogdf_node) = gui->getSize(v->getContextId())[0];  // Largeur du nœud
            GA.height(ogdf_node) = gui->getSize(v->getContextId())[1]; // Hauteur du nœud

            gui->getLinks(links);

            nodeDataMap[gui.get()] = ogdf_node;
        }

#ifdef DISABLE8DURING_NOGROUP
        for (unsigned i = 0; i < links.size(); i++) {
            if (links[i]->getPinIn() == NULL || links[i]->getPinOut() == NULL) continue;
            if (links[i]->getPinIn()->getOwnerNode() == NULL || links[i]->getPinOut()->getOwnerNode() == NULL) continue;

            auto gui1 = links[i]->getPinIn()->getOwnerNode();
            auto gui2 = links[i]->getPinOut()->getOwnerNode();

            auto it1 = nodeDataMap.find(gui1);
            auto it2 = nodeDataMap.find(gui2);

            if (it1 == nodeDataMap.cend() || it2 == nodeDataMap.cend()) continue;

            ogdf::node n1 = it1->second;
            ogdf::node n2 = it2->second;

            // Créer des arêtes (connexions) entre les noeuds
            G.newEdge(n1, n2);
        }
#endif
        // Appliquer un algorithme de mise en page
        m_layout->call(GA);

        // Calculer la boîte englobante après la mise en page
        for (auto it = nodeDataMap.cbegin(); it != nodeDataMap.cend(); it++) {
            double x = GA.x(it->second);
            double y = GA.y(it->second);
            double width = GA.width(it->second);
            double height = GA.height(it->second);

            minX = std::min(minX, x);
            minY = std::min(minY, y);
            maxX = std::max(maxX, x + width);
            maxY = std::max(maxY, y + height);
        }
#ifdef NOGROUP
        if (groupid) {
            auto group = core::Context::getRootContext()->getGroup(groupid);
            if (!group) return;

            std::shared_ptr<BaseNodeGui> group_gui = group->internalData().get<BaseNodeGui>();
            if (! group_gui) return;

            std::cout << "GROUP = " << groupid << " nodesz = " << local_nodes.size() << " " << group->getName() << " bbox = " << Vec4d(minX, minY, maxX-minX, maxY-minY) << std::endl;
            group_gui->setPosition(v->getContextId(), minX,minY);
            group_gui->resize(v->getContextId(), maxX-minX,maxY-minY);
        }
#endif
        for (auto it = nodeDataMap.cbegin(); it != nodeDataMap.cend(); it++) {
            double x = GA.x(it->second);
            double y = GA.y(it->second);

            Vec2d pos2d_ogdf(x, y);
            Vec2d pos2d = it->first->getPosition(v->getContextId());

//            std::cout << " --- --- -- GROUP = " << groupid << " " << it->first->getNode().lock()->getName() << " pos= " << it->first->getPosition(v->getContextId()) << " sz = " << it->first->getSize(v->getContextId()) << " to === " << pos2d << std::endl;
            it->first->translate(v->getContextId(),pos2d_ogdf-pos2d);
        }
    }

    void compute_ogdf(NodeView * v) {
        compute_subnodes(0,v);
    }

    const char * name() const override { return "OGDF Layout"; }

private:
    unsigned m_selected_layout;
    std::vector<std::string> m_layout_selection;
    std::shared_ptr<ogdf::LayoutModule> m_layout;
};

}

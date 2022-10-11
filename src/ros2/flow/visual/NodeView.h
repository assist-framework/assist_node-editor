#pragma once

#include <ros2/flow/visual/FlowView.h>

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/DataNode.h>

namespace ros2::flow::visual {

class Connection {
public:
    typedef std::shared_ptr<Connection> SPtr;

    Connection(const GuiPinData * in,const GuiPinData * out)
    : m_in(in)
    , m_out(out)
    , m_ID(this)
    , m_StartPinID(m_in)
    , m_EndPinID(m_out)
    , m_color(255, 255, 255) {}

    bool equal(const GuiPinData * in,const GuiPinData * out) {
        return in == m_in && out == m_out;
    }

    const GuiPinData * getInput() { return m_in; }

    const GuiPinData * getOutput() { return m_out; }

    ed::LinkId getID() { return m_ID; }

    ed::PinId getStartPinID() { return m_StartPinID; }

    ed::PinId getEndPinID() { return m_EndPinID; }

    ImColor getColor() { return m_color; }

private:
    const GuiPinData * m_in;
    const GuiPinData * m_out;
    ed::LinkId m_ID;

    ed::PinId m_StartPinID;
    ed::PinId m_EndPinID;

    ImColor m_color;
};

class NodeView : public GuiItem {
public:


    void draw(FlowView * fw) override {
        updateConnections(fw);

//        fw->m_rightPaneWidth_1 = ImGui::GetWindowWidth() - fw->m_leftPaneWidth_1;

        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1+12.0f,0));
//        ImGui::SameLine(0.0f, 12.0f);

        unsigned width=ImGui::GetWindowWidth()-fw->m_leftPaneWidth_1-fw->m_rightPaneWidth_2-24;
        if (ed::GetSelectedObjectCount() == 0) width = 0;

        ed::Begin("Node editor", ImVec2(width, 0));
        {
            ax::NodeEditor::Utilities::BlueprintNodeBuilder builder(nullptr, 0, 0);

            for (auto it = fw->m_context->getObjects().cbegin();it!=fw->m_context->getObjects().cend();it++) {
                ros2::flow::BaseNode * node = *it;

                BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                if (gui) gui->draw_node(builder);
            }
        }

        for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
            typename Connection::SPtr link = *it;
            ed::Link(link->getID(),
                     link->getStartPinID(),
                     link->getEndPinID(),
                     link->getColor(), 2.0f);
        }
    }

    typename Connection::SPtr getConnection(const GuiPinData * in,const GuiPinData * out, std::set<typename Connection::SPtr> & c) {
        for (auto it=c.cbegin();it!=c.cend();it++) {
            if ((*it)->equal(in,out)) return *it;
        }

        return typename Connection::SPtr(new Connection(in,out));
    }

    void updateConnections(FlowView * fw) {
        std::set<typename Connection::SPtr> copy = m_connections;
        m_connections.clear(); //we clear so that it delete all connections that are not in the model anymore

        //Check for new connections
        for (auto it = fw->m_context->getObjects().cbegin();it!=fw->m_context->getObjects().cend();it++) {
            ros2::flow::BaseNode * node = *it;
//            node->internalData()->get<BaseNodeGui>();

//            if (ros2::flow::BaseDataNode * dn = dynamic_cast<ros2::flow::BaseDataNode*>(node)) {
//                {

//                    auto in  = dn->getInputLink();
//                    if (in) {
//                        auto out = in->getConnectedOutput();
//                        if (out) addConnection(in,out);
////                        std::cout << "IN : " << in->getName() << " <-> " << out->getName() << std::endl;
//                    }
//                }

//                {
//                    auto out = dn->getOutputLink();
//                    if (out) {
//                        for (auto it=out->getConnectedInputs().cbegin();it!=out->getConnectedInputs().cend();it++) {
//                            auto in = *it;
//                            addConnection(in,out);
////                            std::cout << "OUT : " << out->getName() << " <-> " << in->getName() << std::endl;
//                        }
//                    }
//                }
//            }
        }
    }

private:
    std::set<typename Connection::SPtr> m_connections;

};

}

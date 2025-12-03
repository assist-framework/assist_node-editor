#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    NodeTaskGui(core::TaskNode * node)
    : m_node(node)
    , m_resize(this) {}

    // virtual ~NodeTaskGui() { }

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode * > & /*parentMap*/) override {
        //			//link creation
        //            for(std::pair<const core::TaskNode*,core::TaskNode::SPtr> currPC : taskParentChildMap)
        //			{
        //				for(auto & link : currPC.first->getInputLinks())
        //				{
        //					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
        //					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
        //                        currPC.second->getInputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());

        //					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
        //					if(! linkedInout) continue;
        //					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(linkedInout->getOwner());
        //					if (! tn) continue;

        //					if (taskParentChildMap.find(tn) != taskParentChildMap.end())
        //                        currPC.second->getInputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());

        //				}
        //				for(auto & link : currPC.first->getOutputLinks())
        //				{
        //					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
        //					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
        //                        currPC.second->getOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
        //				}

        //				for(auto & link : currPC.first->getInOutputLinks())
        //				{
        //					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
        //					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
        //					{
        //                        currPC.second->getInOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
        //						continue;
        //					}

        //					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
        //					if(! linkedInout) continue;
        //					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(link->getOwner());
        //					if (! tn) continue;

        //					if(taskParentChildMap.find(tn) != taskParentChildMap.end()) {
        //                        currPC.second->getInOutputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());
        //					}
        //				}
        //			}

        //			nodesDuplicated(taskParentChildMap,dataParentChildMap);

        //			core::helper::Scheduler::executeLater([this,taskParentChildMap,dataParentChildMap]() //Let Node editor draw them once before selecting them
        //              {
        //                  auto & selectedNodes = m_selectionPane.getSelectedNodes();
        //                  //Select newly created nodes
        //                  for(auto node : taskParentChildMap)
        //                  {
        //                      selectedNodes[dynamic_cast<core::BaseNode*>(node.first)] = false;
        //                      selectedNodes[dynamic_cast<core::BaseNode*>(node.second)] = true;
        //                  }
        //                  for(auto node : dataParentChildMap)
        //                  {
        //                      selectedNodes[dynamic_cast<core::BaseNode*>(node.first)] = false;
        //                      selectedNodes[dynamic_cast<core::BaseNode*>(node.second)] = true;
        //                  }
        //              });
    }

    core::BaseNode * getNode() { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    void draw_resize(NodeView * fw);

    void renderWidget(int , NodeView * ) override;

    core::TaskNode * getTask() { return m_node; }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
        NodePinGui::SPtr pin = NodeEditor::toGui((core::InternalDataOwner*)m_node);
        auto * task_pin = dynamic_cast<DataTaskPinGui*>(pin.get());
        if(task_pin) // should always occur
            for(SocketSignal_In* socket : task_pin->getInSocket())
                sockets.push_back(socket);

        for(auto* o : m_node->getDataListInputs()) {
            auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
            auto * p = dynamic_cast<DataListInputPin*>(pin.get());
            if(!p) continue; // should never occur
            sockets.push_back(p->getInSocket());
        }
        for(auto* o : m_node->getDataOuts()) {
            auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
            auto * p = dynamic_cast<DataOutPin*>(pin.get());
            if(!p) continue; // should never occur
            sockets.push_back(p->getOutSocket());
        }
        for(auto* o : m_node->getInOutputLinks()) {
            auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
            auto * p = dynamic_cast<DataLinkInOutPin*>(pin.get());
            if(!p) continue; // should never occur
            sockets.push_back(p->getInSocket());
            sockets.push_back(p->getOutSocket());
        }
        for(auto* o : m_node->getInputLinks()) {
            auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
            auto * p = dynamic_cast<DataLinkInPin*>(pin.get());
            if(!p) continue; // should never occur
            sockets.push_back(p->getInSocket());
        }
        for(auto* o : m_node->getOutputLinks()) {
            auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
            auto * p = dynamic_cast<DataLinkOutPin*>(pin.get());
            if(!p) continue; // should never occur
            sockets.push_back(p->getOutSocket());
        }
        for(auto* tasks : m_node->getTasks()) {
            for(auto* o :tasks->getOutputSignals()) {
                auto pin = NodeEditor::toGui((core::InternalDataOwner*)o);
                auto * p = dynamic_cast<SignalOutPin*>(pin.get());
                if(!p) continue; // should never occur
                sockets.push_back(p->getOutSocket());
            }
        }
    }

private:
    core::TaskNode * m_node;
    ResizeAreaGui<NodeTaskGui> m_resize;
    
    std::set<core::BaseConnectable*> m_export;

protected:

    void showTaskNodeInsights(core::TaskNode * task);

    void showLocalTaskInsights(core::BaseLocalTask* task);

    Vec4f getColor(NodeView * fw);
};

}


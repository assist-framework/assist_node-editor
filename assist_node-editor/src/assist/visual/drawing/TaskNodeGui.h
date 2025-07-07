#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>

namespace assist::visual {

class NodeTaskGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    // virtual ~NodeTaskGui() { }

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void update_links() override;

    void draw_links(NodeView * fw) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & parentMap) override {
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

    core::BaseNode::WPtr getNode() { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(NodeView * fw);

    BaseWidget::SPtr getWidget();

    void renderWidget(int , NodeView * ) override;

    core::TaskNode::WPtr getTask() { return m_node; }

    float drawGroupedPins(NodeView * fw, double sz_x) override {
        auto connectable_node = m_node.lock();
        if (!connectable_node) return 0.0;

        m_external_pins.clear_pins();
        for (auto c = connectable_node->getConnectableIterator();! c->end();c->next()) {
            auto gui_pin = c->get()->internalData().get<NodePinGui>();
            if (! gui_pin) continue;

            if (gui_pin->getInputLinks().size()) m_external_pins.addPinInput(gui_pin.get());
            if (gui_pin->getOutputLinks().size()) m_external_pins.addPinOut(gui_pin.get());
        }

        return m_external_pins.draw(fw,connectable_node->getName(),sz_x);
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

private:
    core::TaskNode::WPtr m_node;
    core::LocalTask * m_task_hovered;
    ResizeAreaGui<NodeTaskGui> m_resize;
    GroupNodePinGui m_external_pins;
    std::set<core::BaseConnectable*> m_export;

protected:
    NodeTaskGui(core::TaskNode::WPtr node)
        : m_node(node)
        , m_task_hovered(NULL)
        , m_resize(this) {
        auto task = node.lock();
        if (! task) return;

        hide_pin(&task->signal_connection);
        hide_pin(&task->signal_disconnection);
    }


    void showlocalTaskInsights(core::LocalTask * task);

    void showTaskNodeInsights(core::TaskNode * task);

    Vec4f getColor(NodeView * fw);
};

}


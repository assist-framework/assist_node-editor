#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/visual/custom_gui/CustomGUI/Utils.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>

namespace assist::visual {

class SelectionInsight {
public:

	SelectionInsight()
    : m_height(400)
    , m_bottom_height(0)
    , m_widget_node(core::BaseNode::WPtr())
    , m_widget_draw(NULL)
	{}

    void draw() {
//		double paneWidth = ImGui::GetWindowSize().x;

        auto node = m_widget_node.lock();
        if (node) {
            Splitter("##Selection_Splitter", false, 4.0f, &m_height, &m_bottom_height, 200.0f, 100.0f);
            m_bottom_height=ImGui::GetWindowSize().y - m_height - 70;
            ImGui::BeginChild("SelectionInsight", ImVec2(0, m_height),true);
                showSelection();
            ImGui::EndChild();

            ImGui::BeginChild("WidgetInsight", ImVec2(0, m_bottom_height),true);
                showWidget();
            ImGui::EndChild();

        } else {
            ImGui::BeginChild("SelectionInsight", ImVec2(0, 0),true);
                showSelection();
            ImGui::EndChild();
        }
	}

    void showSelection() {
        double paneWidth = ImGui::GetWindowSize().x;
		ImGui::GetWindowDrawList()->AddRectFilled(
				ImGui::GetCursorScreenPos(),
				ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
				ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

		ImGui::Spacing(); ImGui::SameLine();
		ImGui::TextUnformatted("Selection");


        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        selectedNodes.resize(nodeCount);

        for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
            BaseNodeGui * nodegui = (*it).AsPointer<BaseNodeGui>();
            if (!nodegui) continue;
            drawSelectedNode(nodegui->getNode());
        }

        if (! m_widget_draw) return;

        auto n = m_widget_node.lock();
        if (! n) {
            m_widget_node = core::BaseNode::WPtr();
            m_widget_draw = NULL;
            return;
        }


        for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
            BaseNodeGui * nodegui = (*it).AsPointer<BaseNodeGui>();
            if (!nodegui) continue;
            if (nodegui->getNode().lock() == n) return; // the node is still selected
        }

        m_widget_node = core::BaseNode::WPtr();
        m_widget_draw = NULL;
	}

    bool MenuSelect(const char* name, const void * data) {
            return ImGui::Selectable(name, (m_widget_draw!=NULL && m_widget_draw->getVoid() == data),ImGuiSelectableFlags_AllowDoubleClick);
    }

    void drawSelectedNode(core::BaseNode::WPtr nodewptr) {
        auto node = nodewptr.lock();
        if (!node) {
            m_widget_node = core::BaseNode::WPtr();
            m_widget_draw = NULL;
            return;
        }

		if (ImGui::TreeNode(node->getName().c_str())) {
            if (core::BaseDataContainer::SPtr dn = std::dynamic_pointer_cast<core::BaseDataContainer>(node)) {
                if (MenuSelect("Value",dn.get())) {
                    m_widget_node = node;
                    auto widget_draw = BaseWidgetSplitDrawer::SPtr(new WidgetSplitValueDrawer(dn));
                    m_widget_draw = widget_draw;

					if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					{
						node->internalData().get_or_create<TemporaryPopUpContainer>()->addPopup([widget_draw]()
																								{
																									ImVec2 size = ImGui::GetContentRegionAvail();
																									widget_draw->draw(size.x,size.y);
																									return true;

																								},("Data node " + dn->getName() + " value" ).c_str());
					}
                }
            }

            for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
                auto params = *it;

                if (MenuSelect(params->getName().c_str(),params.get())) {
                    m_widget_node = node;
                    auto widget_draw = BaseWidgetSplitDrawer::SPtr(new WidgetSplitParamsDrawer(params));
                    m_widget_draw = widget_draw;

					if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					{
						node->internalData().get_or_create<TemporaryPopUpContainer>()->addPopup([widget_draw]()
																							  {
																								  ImVec2 size = ImGui::GetContentRegionAvail();
																								  widget_draw->draw(size.x,size.y);
																								  return true;

																							  },(node->getName() + " param : " + params->getName()).c_str());
					}
                }
            }

            if (core::TaskNode::SPtr tn = std::dynamic_pointer_cast<core::TaskNode>(node))
			{
                const std::set<core::BaseDataLinkContainer::SPtr> & outData = tn->getOutputData();
                if(outData.size())
				{
                    for (core::BaseDataLinkContainer::SPtr dataOut : outData)
					{
                        if (MenuSelect(dataOut->getName().c_str(),dataOut.get()))
						{
                            m_widget_node = node;
                            auto widget_draw = BaseWidgetSplitDrawer::SPtr(new WidgetSplitDataOutDrawer(dataOut));
                            m_widget_draw = widget_draw;

							std::cout<<"Drawing dataout : "<<dataOut->getName()<<std::endl;

							if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
							{
								std::cout<<"Dataout is double clicked !"<<std::endl;

								tn->internalData().get_or_create<TemporaryPopUpContainer>()->addPopup([widget_draw]()
																									  {
																										  ImVec2 size = ImGui::GetContentRegionAvail();
																										  widget_draw->draw(size.x,size.y);
																										  return true;

																									  },(tn->getName() + " data out : " + dataOut->getName()).c_str());
							}
                        }
                    }
				}

                if (MenuSelect("Internal Task", tn.get()))
				{
					m_widget_node = node;
					auto widget_draw = BaseWidgetSplitDrawer::SPtr(new WidgetSplitInternalTasks(tn));
					m_widget_draw = widget_draw;
					if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					{
						tn->internalData().get_or_create<TemporaryPopUpContainer>()->addPopup([widget_draw]()
						{
							ImVec2 size = ImGui::GetContentRegionAvail();
							widget_draw->draw(size.x,size.y);
							return true;

						},(tn->getName() + " internal tasks").c_str());
					}

				}

				if (MenuSelect("Infos", &(tn->getInternalStream())))
				{
					m_widget_node = node;
					auto widget_draw =BaseWidgetSplitDrawer::SPtr(new WidgetSplitInfos(&(tn->getInternalStream())));
					m_widget_draw = widget_draw;

					if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					{
						tn->internalData().get_or_create<TemporaryPopUpContainer>()->addPopup([widget_draw]()
																							  {
																								  ImVec2 size = ImGui::GetContentRegionAvail();
																								  widget_draw->draw(size.x,size.y);
																								  return true;

																							  },(tn->getName() + " infos").c_str());
					}
				}
			}

//            if (core::BaseDataContainer::SPtr dn = std::dynamic_pointer_cast<core::BaseDataContainer>(node)) {
//                if (dn->isValid())
//                    ImGui::MenuItem("valid");
//                else
//                    ImGui::MenuItem("invalid");
//            }


			ImGui::TreePop();
		}
	}

    void showWidget() {
        auto node = m_widget_node.lock();
        if (! node) return;

        std::string name = node->getName() + "::" + m_widget_draw->getName();
        ImGui::Text("%s",name.c_str());

        m_widget_draw->draw(ImGui::GetWindowSize().x,m_bottom_height);
    }

private:
    float m_height,m_bottom_height;
    core::BaseNode::WPtr m_widget_node;
    BaseWidgetSplitDrawer::SPtr m_widget_draw;

};

}

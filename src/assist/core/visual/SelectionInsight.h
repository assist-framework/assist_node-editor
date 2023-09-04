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
    : m_height_cid(50)
    , m_bottom_height_cid(0)
    , m_height_selection(400)
    , m_bottom_height_selection(0)
    , m_widget_node(core::BaseNode::WPtr())
    , m_widget_draw(NULL)
    , m_context_id(0)
	{}

    void draw() {
//		double paneWidth = ImGui::GetWindowSize().x;

        Splitter("##CID_Splitter", false, 4.0f, &m_height_cid, &m_bottom_height_cid, 50.0f, 50.0f);
        m_bottom_height_cid=ImGui::GetContentRegionAvail().y - m_height_cid;

        ImGui::BeginChild("ContextInsight", ImVec2(0, m_height_cid),true);
            showContext();
        ImGui::EndChild();

        auto node = m_widget_node.lock();
        if (node) {
            Splitter("##Selection_Splitter", false, 4.0f, &m_height_selection, &m_bottom_height_selection, 200.0f, 100.0f);
            m_bottom_height_selection=m_bottom_height_cid - m_height_selection - 10;

            ImGui::BeginChild("SelectionInsight", ImVec2(0, m_height_selection),true);
                showSelection();
            ImGui::EndChild();

            ImGui::BeginChild("WidgetInsight", ImVec2(0, m_bottom_height_selection),true);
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
            drawSelectedNode(nodegui->getNode(),m_widget_node,m_widget_draw);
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


    void showContext() {
//        ImGui::BeginChild("Selection", ImVec2(0, 0),true );

        core::Context * ctx = core::Context::getRootContext();

//        ImGui::GetWindowDrawList()->AddRectFilled(
//                ImGui::GetCursorScreenPos(),
//                ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
//                ImColor(150,50,100), ImGui::GetTextLineHeight() * 0.25f);

        int cid = m_context_id;
        if (ImGui::InputInt("Context",&cid)) {
            if (cid<0) cid=0;
            m_context_id = cid;
        }

        if (m_context_id!=0) {
//        ImGui::Text("Context");
//        if (ImGui::TreeNode("Context")) {
            for (auto it = ctx->getTasks().cbegin(); it != ctx->getTasks().cend(); it++)
            {
                core::TaskNode::SPtr tn = (*it);

                NodeTaskGui * nodegui = tn->internalData().get<BaseNodeGui,NodeTaskGui>();
                if (!nodegui) continue;

                ImGui::PushID(nodegui);
                std::stringstream ss;
                ss << "##" << nodegui;
                bool b = nodegui->isInContext(m_context_id);
                if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                    if (b) nodegui->addToContext(m_context_id);
                    else nodegui->delToContext(m_context_id);
                }

                ImGui::SameLine();
                ImGui::Text("%s",tn->getName().c_str());
                ImGui::PopID();
//                drawSelectedNode(tn,m_widget_node,m_widget_draw);
            }

            for (auto it=ctx->getDatas().cbegin();it!=ctx->getDatas().cend();it++) {
                core::BaseDataNode::SPtr bn = (*it);

                DataNodeGui * nodegui = bn->internalData().get<BaseNodeGui,DataNodeGui>();
                if (!nodegui) continue;

                ImGui::PushID(nodegui);
                std::stringstream ss;
                ss << "##" << nodegui;
                bool b = nodegui->isInContext(m_context_id);
                if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                    if (b) nodegui->addToContext(m_context_id);
                    else nodegui->delToContext(m_context_id);
                }

                ImGui::SameLine();
                ImGui::Text("%s",bn->getName().c_str());
                ImGui::PopID();

//                drawSelectedNode(bn, m_widget_node,m_widget_draw);
            }

//            ImGui::TreePop();
        }
    }

    void showWidget() {
        auto node = m_widget_node.lock();
        if (! node) return;

        std::string name = node->getName() + "::" + m_widget_draw->getName();
        ImGui::Text("%s",name.c_str());

        m_widget_draw->draw(ImGui::GetWindowSize().x,m_bottom_height_selection);
    }

    unsigned getCid() { return m_context_id; }

private:
    float m_height_cid,m_bottom_height_cid;
    float m_height_selection,m_bottom_height_selection;
    core::BaseNode::WPtr m_widget_node;
    BaseWidgetSplitDrawer::SPtr m_widget_draw;
    unsigned m_context_id;

};

}

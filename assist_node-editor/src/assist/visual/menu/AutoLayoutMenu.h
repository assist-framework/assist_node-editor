#pragma once

#include <unordered_map>
#include <vector>
#include <map>
#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <stack>
#include <limits>

#include <imgui.h>

#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>

#if AUTO_LAYOUT_DEBUG
    #define LOG_AL(x) std::cout << "[AutoLayout] " << x << std::endl;
#else
    #define LOG_AL(x)
#endif

namespace assist::visual::menu {

class AutoLayoutMenu : public BaseMenuNodeEditor
{
public:

    const char* name() const override { return "AutoLayout"; }

    void draw(NodeView* view) override
    {
        auto* ctx = view->getContext();
        auto subgraphs = buildPreparedSubGraphs(ctx);

        if (ImGui::Button("Auto Layout"))
            applyAutoLayout(subgraphs);

        ImGui::Separator();
        ImGui::Text("Layout Parameters");

        ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        ImGui::SliderInt("Iterations", &iterations, 1, 20);

        ImGui::Separator();
        ImGui::Text("SubGraphs: %zu", subgraphs.size());

        int sid = 0;
        for (auto& sg : subgraphs)
        {
            if (ImGui::TreeNode((std::string("SubGraph ") + std::to_string(sid)).c_str()))
            {
                ImGui::Text("Nodes: %zu", sg.nodes.size());
                ImGui::Text("Links: %zu", sg.links.size());

                ImGui::Separator();
                ImGui::Text("Nodes:");
                for (auto* n : sg.nodes)
                    if (n) ImGui::BulletText("%s", n->getName());

                ImGui::Separator();
                ImGui::Text("Links:");
                for (auto& l : sg.links)
                    ImGui::BulletText("%s -> %s", l.first->getName(), l.second->getName());

                ImGui::TreePop();
            }
            sid++;
        }
    }

private:

    float layerSpacing = 350.0f;
    float nodeSpacing  = 60.0f;
    int iterations     = 8;

    struct PreparedSubGraph
    {
        std::vector<BaseNodeGui*> nodes;
        std::vector<std::pair<BaseNodeGui*, BaseNodeGui*>> links;
    };

    struct LayoutNode
    {
        BaseNodeGui* gui = nullptr;
        std::vector<BaseNodeGui*> inputs;
        std::vector<BaseNodeGui*> outputs;

        int layer = 0;
        float x = 0.f;
        float y = 0.f;
    };

    using Graph = std::unordered_map<BaseNodeGui*, LayoutNode>;
    using LayerMap = std::map<int, std::vector<LayoutNode*>>;

    struct Bounds
    {
        float minX, minY;
        float maxX, maxY;
    };

    // =========================================================

    std::vector<PreparedSubGraph> buildPreparedSubGraphs(core::ContainerContext* ctx)
    {
        std::vector<PreparedSubGraph> result;

        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> directed;
        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> undirected;
        std::unordered_set<BaseNodeGui*> validNodes;

        for (auto it = ctx->getNodes().begin(); it != ctx->getNodes().end(); ++it)
        {
            if (auto* gui = NodeEditor::toGui(*it))
                validNodes.insert(gui);
        }

        auto& links = NodeEditor::getContext()->getLinks();

        for (auto* l : links)
        {
            if (!l) continue;

            auto* in  = l->getInputSocket();
            auto* out = l->getOutputSocket();

            if (!in || !out) continue;
            if (!in->isVisible() || !out->isVisible()) continue;

            auto* srcConn = out->getConnectable();
            auto* dstConn = in->getConnectable();

            if (!srcConn || !dstConn) continue;

            auto* srcNode = dynamic_cast<core::BaseNode*>(srcConn->getConnectableOwner());
            auto* dstNode = dynamic_cast<core::BaseNode*>(dstConn->getConnectableOwner());

            if (!srcNode || !dstNode) continue;

            BaseNodeGui* src = NodeEditor::toGui(srcNode);
            BaseNodeGui* dst = NodeEditor::toGui(dstNode);

            if (!src || !dst || src == dst) continue;

            directed[src].push_back(dst);
            undirected[src].push_back(dst);
            undirected[dst].push_back(src);
        }

        std::unordered_set<BaseNodeGui*> visited;

        for (auto* root : validNodes)
        {
            if (!root || visited.count(root)) continue;

            PreparedSubGraph sg;
            std::stack<BaseNodeGui*> st;
            st.push(root);

            while (!st.empty())
            {
                auto* n = st.top();
                st.pop();

                if (!n || !visited.insert(n).second)
                    continue;

                sg.nodes.push_back(n);

                for (auto* neigh : undirected[n])
                    st.push(neigh);
            }

            std::unordered_set<BaseNodeGui*> nodeSet(sg.nodes.begin(), sg.nodes.end());

            for (auto* n : sg.nodes)
            {
                for (auto* out : directed[n])
                {
                    if (nodeSet.count(out))
                        sg.links.emplace_back(n, out);
                }
            }

            result.push_back(std::move(sg));
        }

        return result;
    }

    // =========================================================

    void applyAutoLayout(const std::vector<PreparedSubGraph>& subgraphs)
    {
        float globalY = 0.f;
        float baseX   = 0.f;

        for (const auto& sg : subgraphs)
        {
            Graph graph = buildGraphFromPrepared(sg);

            computeLayers(graph);
            auto layers = buildLayers(graph);

            // init Y
            for (auto& [_, vec] : layers)
            {
                float y = 0.f;
                for (auto* n : vec)
                {
                    n->y = y;
                    y += 100.f;
                }
            }

            for (int i = 0; i < iterations; ++i)
                barycenterSweep(layers, graph);

            Bounds b = applyPositions(graph, layers, globalY, baseX);

            float height = (b.maxY - b.minY);
            globalY += std::max(height, 50.f) + 120.f;
        }
    }

    // =========================================================

    Graph buildGraphFromPrepared(const PreparedSubGraph& sg)
    {
        Graph graph;

        for (auto* n : sg.nodes)
        {
            LayoutNode ln;
            ln.gui = n;

            auto p = n->getPosition();
            ln.x = p[0];
            ln.y = p[1];

            graph[n] = ln;
        }

        for (auto& [src, dst] : sg.links)
        {
            graph[src].outputs.push_back(dst);
            graph[dst].inputs.push_back(src);
        }

        return graph;
    }

    // =========================================================

    void computeLayers(Graph& graph)
    {
        for (auto& [_, n] : graph)
            n.layer = 0;

        bool changed = true;

        while (changed)
        {
            changed = false;

            for (auto& [_, node] : graph)
            {
                for (auto* out : node.outputs)
                {
                    int newLayer = node.layer + 1;

                    if (graph[out].layer < newLayer)
                    {
                        graph[out].layer = newLayer;
                        changed = true;
                    }
                }
            }
        }

        changed = true;

        while (changed)
        {
            changed = false;

            for (auto& [_, node] : graph)
            {
                if (node.outputs.empty())
                    continue;

                int minLayer = std::numeric_limits<int>::max();

                for (auto* out : node.outputs)
                    minLayer = std::min(minLayer, graph[out].layer - 1);

                if (minLayer > node.layer)
                {
                    node.layer = minLayer;
                    changed = true;
                }
            }
        }
    }

    LayerMap buildLayers(Graph& graph)
    {
        LayerMap layers;
        for (auto& [_, node] : graph)
            layers[node.layer].push_back(&node);
        return layers;
    }

    float barycenter(LayoutNode* node, Graph& graph)
    {
        float sum = 0.f;
        float weight = 0.f;

        for (auto* p : node->inputs)
        {
            sum += graph[p].y;
            weight += 1.f;
        }

        for (auto* c : node->outputs)
        {
            sum += graph[c].y * 2.f;
            weight += 2.f;
        }

        return weight > 0.f ? sum / weight : node->y;
    }

    void barycenterSweep(LayerMap& layers, Graph& graph)
    {
        for (auto& [_, vec] : layers)
        {
            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });

            float y = 0.f;
            for (auto* n : vec)
            {
                n->y = y;
                y += 100.f;
            }
        }

        for (auto it = layers.rbegin(); it != layers.rend(); ++it)
        {
            auto& vec = it->second;

            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });

            float y = 0.f;
            for (auto* n : vec)
            {
                n->y = y;
                y += 100.f;
            }
        }
    }

    ImVec2 getNodeSize(BaseNodeGui* gui)
    {
        return ed::GetNodeSize(gui->getId());
    }

    Bounds applyPositions(Graph& graph, LayerMap& layers, float globalY, float baseX)
    {
        Bounds b;
        b.minX = b.minY =  std::numeric_limits<float>::max();
        b.maxX = b.maxY = -std::numeric_limits<float>::max();

        std::map<int, float> layerHeights;
        float maxHeight = 0.f;

        for (auto& [layerId, vec] : layers)
        {
            float h = 0.f;

            for (auto* n : vec)
                h += getNodeSize(n->gui).y;

            if (!vec.empty())
                h += (vec.size() - 1) * nodeSpacing;

            layerHeights[layerId] = h;
            maxHeight = std::max(maxHeight, h);
        }

        for (auto& [layerId, vec] : layers)
        {
            float y = globalY + (maxHeight - layerHeights[layerId]) * 0.5f;

            for (auto* n : vec)
            {
                auto size = getNodeSize(n->gui);

                n->x = baseX + layerId * layerSpacing;
                n->y = y;

                n->gui->setPosition(n->x, n->y);
                ed::SetNodePosition(n->gui->getId(), ImVec2(n->x, n->y));

                y += size.y + nodeSpacing;

                b.minX = std::min(b.minX, n->x);
                b.minY = std::min(b.minY, n->y);
                b.maxX = std::max(b.maxX, n->x + size.x);
                b.maxY = std::max(b.maxY, n->y + size.y);
            }
        }

        return b;
    }
};

}

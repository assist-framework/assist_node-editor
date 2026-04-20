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

// #define AUTO_LAYOUT_DEBUG 1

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
        if (ImGui::Button("Auto Layout"))
            applyAutoLayout(view->getContext());

        ImGui::Separator();
        ImGui::Text("Layout Parameters");

        ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        ImGui::SliderInt("Iterations", &iterations, 1, 20);

        ImGui::Separator();
        // =========================
       // SAFE NODE COUNT
       // =========================
       int nodeCount = 0;
       for (auto it = view->getContext()->getNodes().begin(); it != view->getContext()->getNodes().end(); ++it)
           nodeCount++;

       ImGui::Text("Nodes: %d", nodeCount);

       // =========================
       // LINKS DEBUG (via NodeEditor ONLY)
       // =========================
       auto& links = NodeEditor::getContext()->getLinks();

       size_t liks_sz = 0;
       for (auto* l : links) {
           auto* a = l->getOutputSocket();
           auto* b = l->getInputSocket();

           if (!a || !b) continue;

           if (! a->isVisible()) continue;
           if (! b->isVisible()) continue;
           liks_sz++;
       }

       ImGui::Text("Links: %zu", liks_sz);

       if (ImGui::TreeNode("Connections"))
       {
           for (auto* l : links)
           {
               auto* a = l->getOutputSocket();
               auto* b = l->getInputSocket();

               if (!a || !b) continue;

               if (! a->isVisible()) continue;
               if (! b->isVisible()) continue;

               auto* ac = a->getConnectable();
               auto* bc = b->getConnectable();

               if (!ac || !bc) continue;

               ImGui::Text("%s -> %s",ac->getName(),bc->getName());
           }

           ImGui::TreePop();
       }
    }

private:

    float layerSpacing = 350.0f;     // X (depth)
    float nodeSpacing  = 60.0f;
    int iterations     = 8;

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
    void applyAutoLayout(core::ContainerContext* ctx)
    {
        LOG_AL("========== AUTO LAYOUT START ==========");

        auto graph = buildGraph(ctx);
        auto components = splitComponents(graph);

        float globalY = 0.f;

        int cid = 0;
        for (auto& comp : components)
        {
            LOG_AL("---- COMPONENT " << cid++ << " size=" << comp.size());

            computeLayers(comp);

            auto layers = buildLayers(comp);

            // IMPORTANT: barycenter smoothing
            for (int i = 0; i < iterations; ++i)
                barycenterSweep(layers, comp);

            orderLayers(layers, comp);

            Bounds b = applyPositions(comp, layers, globalY);

            float height = (b.maxY - b.minY);
            if (height < 50.f) height = 50.f;

            globalY += height + 120.f; // compact vertical stacking
        }

        LOG_AL("========== AUTO LAYOUT END ==========");
    }

    // =========================================================
    Graph buildGraph(core::ContainerContext* ctx)
    {
        Graph graph;

        LOG_AL("---- BUILD GRAPH ----");

        for (auto it = ctx->getNodes().begin(); it != ctx->getNodes().end(); ++it)
        {
            BaseNodeGui* gui = NodeEditor::toGui(*it);
            if (!gui) continue;

            LayoutNode node;
            node.gui = gui;

            auto p = gui->getPosition();
            node.x = p[0];
            node.y = p[1];

            graph[gui] = node;

            LOG_AL("NODE: " << gui->getName());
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

            graph[src].outputs.push_back(dst);
            graph[dst].inputs.push_back(src);
        }

        LOG_AL("Graph nodes=" << graph.size());
        return graph;
    }

    // =========================================================
    std::vector<Graph> splitComponents(Graph& graph)
    {
        std::vector<Graph> components;
        std::unordered_set<BaseNodeGui*> visited;

        for (auto& [root, _] : graph)
        {
            if (!root || visited.count(root)) continue;

            Graph comp;
            std::stack<BaseNodeGui*> st;
            st.push(root);

            while (!st.empty())
            {
                auto* n = st.top();
                st.pop();

                if (!n || !visited.insert(n).second)
                    continue;

                comp[n] = graph[n];

                for (auto* o : graph[n].outputs)
                    if (o) st.push(o);

                for (auto* i : graph[n].inputs)
                    if (i) st.push(i);
            }

            LOG_AL("COMPONENT size=" << comp.size());
            components.push_back(comp);
        }

        LOG_AL("Components found=" << components.size());
        return components;
    }

    // =========================================================
    void computeLayers(Graph& graph)
    {
        for (auto& [_, n] : graph)
            n.layer = 0;

        for (int i = 0; i < iterations; ++i)
        {
            for (auto& [_, node] : graph)
            {
                for (auto* out : node.outputs)
                {
                    auto it = graph.find(out);
                    if (it == graph.end()) continue;

                    it->second.layer =
                        std::max(it->second.layer, node.layer + 1);
                }
            }
        }
    }

    // =========================================================
    LayerMap buildLayers(Graph& graph)
    {
        LayerMap layers;
        for (auto& [_, node] : graph)
            layers[node.layer].push_back(&node);
        return layers;
    }

    // =========================================================
    float barycenter(LayoutNode* node, Graph& graph)
    {
        if (!node || node->inputs.empty())
            return node ? node->y : 0.f;

        float sum = 0.f;
        int count = 0;

        for (auto* p : node->inputs)
        {
            auto it = graph.find(p);
            if (it == graph.end()) continue;

            sum += it->second.y;
            count++;
        }

        return count ? sum / count : node->y;
    }

    // IMPORTANT: bidirectional smoothing (Sugiyama core)
    void barycenterSweep(LayerMap& layers, Graph& graph)
    {
        // top-down
        for (auto& [_, vec] : layers)
        {
            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });
        }

        // bottom-up (stabilise crossing reduction)
        for (auto it = layers.rbegin(); it != layers.rend(); ++it)
        {
            auto& vec = it->second;

            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });
        }
    }

    void orderLayers(LayerMap& layers, Graph&)
    {
        // déjà stabilisé dans sweep
    }

    // =========================================================
    ImVec2 getNodeSize(BaseNodeGui* gui)
    {
        if (!gui) return ImVec2(0,0);
        return ed::GetNodeSize(gui->getId());
    }

    // =========================================================
    Bounds applyPositions(Graph& graph,
                          LayerMap& layers,
                          float globalY)
    {
        Bounds b;
        b.minX = b.minY =  std::numeric_limits<float>::max();
        b.maxX = b.maxY = -std::numeric_limits<float>::max();

        for (auto& [layerId, vec] : layers)
        {
            float y = globalY;

            for (auto* n : vec)
            {
                if (!n || !n->gui) continue;

                auto size = getNodeSize(n->gui);

                n->x = layerId * layerSpacing;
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

#pragma once

#include <unordered_map>
#include <vector>
#include <map>
#include <algorithm>
#include <iostream>
#include <unordered_set>

#include <limits>

#include <imgui.h>

#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>

#if AUTO_LAYOUT_DEBUG
    #define LOG_AL(x) std::cout << "[AutoLayout] " << x << std::endl;
#else
    #define LOG_AL(x)
#endif

namespace assist::visual {

class AutoLayout {
public:

    static void update_layout(core::ContainerContext * ctx,int iterations = 8) {
        auto subgraphs = buildPreparedSubGraphs(ctx);
        applyAutoLayout(subgraphs,iterations);
    }

private:
    constexpr static float charWidth = 10.0f;
    constexpr static float lineHeight = 40.f;


    constexpr static float hSpace = 1.5f;
    constexpr static float vSpace = 0.4f;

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

    static std::vector<PreparedSubGraph> buildPreparedSubGraphs(core::ContainerContext* ctx)
    {
        std::vector<PreparedSubGraph> result;

        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> directed;
        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> undirected;
        std::unordered_set<BaseNodeGui*> validNodes;

        for (auto n : ctx->getNodes())
        {
            if (auto* gui = NodeEditor::toGui(n))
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

    static void applyAutoLayout(const std::vector<PreparedSubGraph>& subgraphs, int iterations)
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

            Bounds b = applyPositions(layers, globalY, baseX);

            float height = (b.maxY - b.minY);
            globalY += std::max(height, 50.f) + 120.f;
        }
    }

    // =========================================================

    static Graph buildGraphFromPrepared(const PreparedSubGraph& sg)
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

    static void computeLayers(Graph& graph)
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

    static LayerMap buildLayers(Graph& graph)
    {
        LayerMap layers;
        for (auto& [_, node] : graph)
            layers[node.layer].push_back(&node);
        return layers;
    }

    static float medianValue(std::vector<float>& v)
    {
        if (v.empty()) return 0.f;

        std::sort(v.begin(), v.end());

        size_t mid = v.size() / 2;

        if (v.size() % 2 == 0)
            return 0.5f * (v[mid - 1] + v[mid]);
        else
            return v[mid];
    }

    static float barycenter(LayoutNode* node, Graph& graph)
    {
        std::vector<float> ys;

        // Inputs
        for (auto* p : node->inputs)
            ys.push_back(graph[p].y);

        // Outputs
        for (auto* c : node->outputs)
            ys.push_back(graph[c].y);

        if (ys.empty())
            return node->y;

        return medianValue(ys);
    }

    static int countCrossings(LayoutNode* a, LayoutNode* b, Graph& graph)
    {
        int crossings = 0;

        for (auto* aOut : a->outputs)
        {
            float ay = graph[aOut].y;

            for (auto* bOut : b->outputs)
            {
                float by = graph[bOut].y;

                if (ay > by)
                    crossings++;
            }
        }

        return crossings;
    }

    static void transposeLayer(std::vector<LayoutNode*>& vec, Graph& graph)
    {
        bool improved = true;

        while (improved)
        {
            improved = false;

            for (size_t i = 0; i + 1 < vec.size(); ++i)
            {
                auto* a = vec[i];
                auto* b = vec[i + 1];

                int before = countCrossings(a, b, graph);
                int after  = countCrossings(b, a, graph);

                if (after < before)
                {
                    std::swap(vec[i], vec[i + 1]);
                    improved = true;
                }
            }
        }
    }

    static void barycenterSweep(LayerMap& layers, Graph& graph)
    {
        // =========================
        // FORWARD
        // =========================
        for (auto& [_, vec] : layers)
        {
            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });

            // transpose (important)
            transposeLayer(vec, graph);

            // assign Y
            float y = 0.f;
            for (auto* n : vec)
            {
                n->y = y;
                y += 100.f;
            }
        }

        // =========================
        // BACKWARD
        // =========================
        for (auto it = layers.rbegin(); it != layers.rend(); ++it)
        {
            auto& vec = it->second;

            std::sort(vec.begin(), vec.end(),
                [&](LayoutNode* a, LayoutNode* b)
                {
                    return barycenter(a, graph) < barycenter(b, graph);
                });

            transposeLayer(vec, graph);

            float y = 0.f;
            for (auto* n : vec)
            {
                n->y = y;
                y += 100.f;
            }
        }
    }

    static ImVec2 getNodeSize(BaseNodeGui* gui)
    {
        if (!gui)
            return ImVec2(120.f, 60.f);

        if (gui->p_size.getValue() != Vec2d(0,0)) {
            return ImVec2(gui->p_size.getValue()[0],
                          gui->p_size.getValue()[1]);
        }

        // =========================
        // HEADER
        // =========================
        const char* name = gui->getName();
        size_t len = name ? strlen(name) : 4;


        float headerWidth  = len * charWidth + 40.f;
        float headerHeight = 40.f;

        // =========================
        // SOCKET WIDTH ESTIMATION
        // =========================
        auto estimateTextWidth = [&](const char* txt)
        {
            if (!txt) return 40.f;
            size_t l = strlen(txt);
            return 10.f + l * charWidth; // padding + texte
        };

        float leftWidth = 0.f;
        float rightWidth = 0.f;

        int nbInputs = 0;
        int nbOutputs = 0;

        // INPUTS
        for (auto s : gui->input_sockets())
        {
            if (!s) continue;
            nbInputs++;

            leftWidth = std::max(leftWidth,
                estimateTextWidth(s->getName()));
        }

        // OUTPUTS
        for (auto s : gui->output_sockets())
        {
            if (!s) continue;
            nbOutputs++;

            rightWidth = std::max(rightWidth,
                estimateTextWidth(s->getName()));
        }

        // fallback minimum pour éviter collapse
        leftWidth  = std::max(leftWidth, 20.f);
        rightWidth = std::max(rightWidth, 20.f);

        // =========================
        // WIDTH (correct layout model)
        // =========================
        float centerMinWidth = 40.f;

        float width = std::max({
            headerWidth,
            leftWidth + centerMinWidth + rightWidth,
            120.f
        });

        // =========================
        // HEIGHT (shared rows)
        // =========================
        int maxPins = std::max(nbInputs, nbOutputs);


        float pinsHeight = maxPins * lineHeight;

        float height = headerHeight + pinsHeight + 10.f;
        height = std::max(height, 60.f);

        return ImVec2(width, height);
    }

    static Bounds applyPositions(LayerMap& layers, float globalY, float baseX) {
        Bounds b;
        b.minX = b.minY =  std::numeric_limits<float>::max();
        b.maxX = b.maxY = -std::numeric_limits<float>::max();

        // =====================================================
        // 1) Calcul largeur de chaque layer
        // =====================================================
        std::map<int, float> layerWidths;

        for (auto& [layerId, vec] : layers)
        {
            float maxW = 0.f;

            for (auto* n : vec)
            {
                auto size = getNodeSize(n->gui);
                maxW = std::max(maxW, size.x);
            }

            layerWidths[layerId] = maxW;
        }

        // =====================================================
        // 2) Calcul X cumulatif (auto spacing)
        // =====================================================
        std::map<int, float> layerX;
        float currentX = baseX;

        for (auto& [layerId, _] : layers)
        {
            layerX[layerId] = currentX;

            // spacing horizontal = largeur + marge proportionnelle
            currentX += layerWidths[layerId] * hSpace;
        }

        // =====================================================
        // 3) Calcul hauteur des layers
        // =====================================================
        std::map<int, float> layerHeights;
        float maxHeight = 0.f;

        for (auto& [layerId, vec] : layers)
        {
            float h = 0.f;

            for (auto* n : vec)
            {
                auto size = getNodeSize(n->gui);
                h += size.y;
            }

            if (!vec.empty())
            {
                float avgH = h / vec.size();
                h += (vec.size() - 1) * (avgH * vSpace); // spacing vertical auto
            }

            layerHeights[layerId] = h;
            maxHeight = std::max(maxHeight, h);
        }

        // =====================================================
        // 4) Placement centré
        // =====================================================
        for (auto& [layerId, vec] : layers)
        {
            float y = globalY + (maxHeight - layerHeights[layerId]) * 0.5f;

            for (auto* n : vec)
            {
                auto size = getNodeSize(n->gui);

                n->x = layerX[layerId];
                n->y = y;

                n->gui->setPosition(Vec2d(n->x, n->y));

                // spacing vertical dynamique
                float spacing = size.y * 0.3f;
                y += size.y + spacing;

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

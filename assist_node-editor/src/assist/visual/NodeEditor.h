#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/visual/NodeGuiFactory.h>
#include <stack>
#include <assist/visual/drawing/Socket.h>

namespace assist::visual {

class NodeEditor : public core::InternalData {
    friend class NodeView;
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static NodeEditor::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(core::BaseNode * node) {
        if (node == NULL) return NULL;

        BaseNodeGui::SPtr nodegui = node->internalData().get<BaseNodeGui>();
        if (nodegui) return dynamic_cast<T*>(nodegui.get());

        auto gui = NodeGuiFactory::invoke(node);
        if (!gui) return NULL;

        node->internalData().set<BaseNodeGui>(std::shared_ptr<BaseNodeGui>(gui));
        return dynamic_cast<T*>(gui);
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(std::shared_ptr<core::BaseNode> node) {
        return toGui<T>(node.get());
    }

    template<class T = NodePinGui>
    static inline T * toPinGui(core::InternalDataOwner * n) {
        if (n == NULL) return NULL;

        NodePinGui::SPtr pingui = n->internalData().get<NodePinGui>();
        if (pingui) return dynamic_cast<T*>(pingui.get());

        auto pin = PinFactory::invoke(n);
        if (! pin) return NULL;

        n->internalData().set<NodePinGui>(std::shared_ptr<NodePinGui>(pin));
        return dynamic_cast<T*>(pin);
    }

    template<class T = NodePinGui>
    static inline T * toPinGui(std::shared_ptr<core::InternalDataOwner> n) {
        return toPinGui<T>(n.get());
    }

    const std::map<std::string,Vec4f> & getTagColors() { return m_tag_color; }

    void clearTagColors(const std::string & tag) { m_tag_color.erase(tag); }

    void setTagColors(const std::string & tag,const Vec4f c) { m_tag_color[tag] = c; }

    void clear() {
        m_tag_color.clear();
    }

    std::unordered_set<LinkGui * > & getLinks() { return m_links; }

    void update_layout(core::ContainerContext * ctx,int iterations = 8) {
        auto subgraphs = NodeEditor::getContext()->buildPreparedSubGraphs(ctx);
        applyAutoLayout(subgraphs,iterations);
    }

private:
    std::map<std::string,Vec4f> m_tag_color;
    std::unordered_set<LinkGui * > m_links;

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

    void applyAutoLayout(const std::vector<PreparedSubGraph>& subgraphs, int iterations)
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

    Bounds applyPositions(LayerMap& layers, float globalY, float baseX) {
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

            // 👉 spacing horizontal = largeur + marge proportionnelle
            currentX += layerWidths[layerId] * 1.5f;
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
                h += (vec.size() - 1) * (avgH * 0.3f); // spacing vertical auto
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

                n->gui->m_layout_pos = Vec2d(n->x, n->y);

                // 👉 spacing vertical dynamique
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

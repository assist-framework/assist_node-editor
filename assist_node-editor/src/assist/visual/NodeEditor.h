#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/visual/NodeGuiFactory.h>
#include <stack>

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

        if (! getContext()->m_layout_context.count(node->getContainerContext())) {
            update_layout(node->getContainerContext());
        }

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

    static void update_layout(core::ContainerContext * ctx,int iterations = 8) {
        getContext()->m_layout_context.insert(ctx);
        auto subgraphs = buildPreparedSubGraphs(ctx);
        applyAutoLayout(subgraphs,iterations);
    }

    static void drawDebug(core::ContainerContext* ctx)
    {
        if (!ctx)
            return;

        ImDrawList* dl = ImGui::GetWindowDrawList();;

        auto subgraphs = buildPreparedSubGraphs(ctx);

        for (const auto& sg : subgraphs)
        {
            // =========================
            // DRAW NODES
            // =========================
            for (auto* n : sg.nodes)
            {
                if (!n) continue;

                auto pos = n->getPosition();
                ImVec2 p(pos[0], pos[1]);

                auto size = getNodeSize(n);

                dl->AddRect(
                    p,
                    ImVec2(p.x + size[0], p.y + size[1]),
                    IM_COL32(255, 0, 0, 255),
                    0.0f,
                    0,
                    2.0f
                );
            }

            // =========================
            // DRAW EDGES
            // =========================
            for (auto& [src, dst] : sg.links)
            {
                if (!src || !dst) continue;

                auto pA = src->getPosition();
                auto pB = dst->getPosition();

                ImVec2 a(pA[0], pA[1]);
                ImVec2 b(pB[0], pB[1]);

                // centre des nodes
                auto sizeA = getNodeSize(src);
                auto sizeB = getNodeSize(dst);

                a.x += sizeA[0] * 0.5f;
                a.y += sizeA[1] * 0.5f;

                b.x += sizeB[0] * 0.5f;
                b.y += sizeB[1] * 0.5f;

                dl->AddLine(
                    a,
                    b,
                    IM_COL32(255, 0, 0, 255),
                    2.0f
                );

                // direction
                ImVec2 dir(b.x - a.x, b.y - a.y);
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
                if (len > 0.0001f)
                {
                    dir.x /= len;
                    dir.y /= len;

                    // perpendiculaire
                    ImVec2 perp(-dir.y, dir.x);

                    float arrowSize = 10.0f;

                    ImVec2 tip = b;
                    ImVec2 left = ImVec2(
                        b.x - dir.x * arrowSize + perp.x * arrowSize * 0.5f,
                        b.y - dir.y * arrowSize + perp.y * arrowSize * 0.5f
                    );
                    ImVec2 right = ImVec2(
                        b.x - dir.x * arrowSize - perp.x * arrowSize * 0.5f,
                        b.y - dir.y * arrowSize - perp.y * arrowSize * 0.5f
                    );

                    dl->AddTriangleFilled(tip, left, right, IM_COL32(255, 0, 0, 255));
                }
            }
        }
    }

private:
    std::map<std::string,Vec4f> m_tag_color;
    std::unordered_set<LinkGui * > m_links;
    std::unordered_set<core::ContainerContext*> m_layout_context;

    constexpr static double hSpace = 1.5f;
    constexpr static double vSpace = 0.4f;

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
        double x = 0.f;
        double y = 0.f;
    };

    using Graph = std::unordered_map<BaseNodeGui*, LayoutNode>;
    using LayerMap = std::map<int, std::vector<LayoutNode*>>;

    struct Bounds
    {
        double minX, minY;
        double maxX, maxY;
    };

    // =========================================================

    static core::BaseNode* projectNodeToContext(core::BaseNode* node, core::ContainerContext* targetCtx)
    {
        if (!node) return nullptr;

        auto* ctx = node->getContainerContext();
        if (!ctx) return nullptr;

        // déjà dans le bon contexte
        if (ctx == targetCtx) return node;

        // remonter jusqu'à trouver le contexte juste sous targetCtx
        while (ctx && ctx->getParent() && ctx->getParent() != targetCtx)
            ctx = ctx->getParent();

        if (!ctx || ctx->getParent() != targetCtx)
            return nullptr; // pas projetable dans ce ctx

        return dynamic_cast<core::BaseNode*>(ctx);
    }

    static std::vector<PreparedSubGraph> buildPreparedSubGraphs(core::ContainerContext* ctx)
    {
        std::vector<PreparedSubGraph> result;

        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> directed;
        std::unordered_map<BaseNodeGui*, std::vector<BaseNodeGui*>> undirected;
        std::unordered_set<BaseNodeGui*> validNodes;

        // =========================================================
        // 1) Collect nodes
        // =========================================================
        for (auto n : ctx->getNodes())
        {
            if (auto* gui = NodeEditor::toGui(n))
                validNodes.insert(gui);
        }

        std::vector<core::Connection> connections;
        for (auto n : core::Context::getRootContext()->getNodes()) {
            for (auto conn : n->getConnections()) {
                connections.push_back(*conn);
            }
        }

        // =========================================================
        // 2) Collect connections (MODEL ONLY)
        // =========================================================
        std::unordered_set<uint64_t> edgeDedup;

        for (auto n : ctx->getNodes())
        {
            if (!n) continue;

            BaseNodeGui* guiA = NodeEditor::toGui(n);
            if (!guiA) continue;

            for (auto conn : connections) {
                if (!n->isChild(conn.first->getConnectableOwner()) && !n->isChild(conn.second->getConnectableOwner())) continue;

                auto* a = conn.first;
                auto* b = conn.second;

                if (!a || !b) continue;

                auto* nodeA = dynamic_cast<core::BaseNode*>(a->getConnectableOwner());
                auto* nodeB = dynamic_cast<core::BaseNode*>(b->getConnectableOwner());

                if (!nodeA || !nodeB || nodeA == nodeB) continue;

                nodeA = projectNodeToContext(nodeA, ctx);
                nodeB = projectNodeToContext(nodeB, ctx);

                if (!nodeA || !nodeB || nodeA == nodeB) continue;

                BaseNodeGui* guiNodeA = NodeEditor::toGui(nodeA);
                BaseNodeGui* guiNodeB = NodeEditor::toGui(nodeB);

                if (!guiNodeA || !guiNodeB)
                    continue;

                // =================================================
                // Determine direction using model validation
                // =================================================
                BaseNodeGui* src = nullptr;
                BaseNodeGui* dst = nullptr;

                if (a->isInputConnectable() && b->isOutputConnectable())
                {
                    src = guiNodeB;
                    dst = guiNodeA;
                }
                else if (a->isOutputConnectable() && b->isInputConnectable())
                {
                    src = guiNodeA;
                    dst = guiNodeB;
                }
                else
                {
                    continue; // impossible à déterminer → skip
                }

                if (!src || !dst || src == dst)
                    continue;

                // =================================================
                // Dedup (évite doublons car connexions vues 2 fois)
                // =================================================
                uint64_t key =
                    (uint64_t)reinterpret_cast<uintptr_t>(src) ^
                    ((uint64_t)reinterpret_cast<uintptr_t>(dst) << 32);

                if (!edgeDedup.insert(key).second)
                    continue;

                directed[src].push_back(dst);
                undirected[src].push_back(dst);
                undirected[dst].push_back(src);
            }
        }

        // =========================================================
        // 3) Build connected components (subgraphs)
        // =========================================================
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

    static Vec2d getNodeSize(BaseNodeGui* gui) {
        if (!gui) return Vec2d(120.f, 60.f);
        return gui->getSize();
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
            double maxW = 0.f;

            for (auto* n : vec)
            {
                auto size = getNodeSize(n->gui);
                maxW = std::max(maxW, size[0]);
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
                h += size[1];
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
                float spacing = size[1] * vSpace;
                y += size[1] + spacing;

                b.minX = std::min(b.minX, n->x);
                b.minY = std::min(b.minY, n->y);
                b.maxX = std::max(b.maxX, n->x + size[0]);
                b.maxY = std::max(b.maxY, n->y + size[1]);
            }
        }

        return b;
    }

};

}

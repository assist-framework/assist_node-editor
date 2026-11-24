#include <assist/visual/UpdateLayout.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/Socket.h>
#include <queue>
#include <stack>
#include <cmath>

namespace assist::visual {

constexpr static double hSpace = 0.5f;
constexpr static double vSpace = 0.45f;
constexpr static double minHorizontalSpace = 80.0f;
constexpr static double minVerticalSpace = 40.0f;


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
std::vector<UpdateLayout::PreparedSubGraph> UpdateLayout::buildPreparedSubGraphs(core::ContainerContext* ctx) {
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
    for (auto n : core::RootContext::getRootContext()->getNodes()) {
        for (auto conn : n->getConnections()) {
            connections.push_back(*conn);
        }
    }

    std::unordered_map<core::BaseConnectable*,visual::BaseNodeGui*> node_owners;
    for (auto conn : connections) {
        for (auto n : ctx->getNodes()) {
            if (n->isChild(conn.first->getConnectableOwner())) {
                BaseNodeGui* gui = NodeEditor::toGui(n);
                if (gui) node_owners[conn.first] = gui;
            }

            if (n->isChild(conn.second->getConnectableOwner())) {
                BaseNodeGui* gui = NodeEditor::toGui(n);
                if (gui) node_owners[conn.second] = gui;
            }

        }
    }

    // =========================================================
    // 2) Collect connections (MODEL ONLY)
    // =========================================================
    std::unordered_set<uint64_t> edgeDedup;

    for (auto conn : connections) {

        auto* a = conn.first;
        auto* b = conn.second;

        if (!a || !b) continue;

        auto itA = node_owners.find(conn.first);
        if (itA == node_owners.cend()) continue;

        auto itB = node_owners.find(conn.second);
        if (itB == node_owners.cend()) continue;

        auto guiNodeA = itA->second;
        auto guiNodeB = itB->second;

        if (guiNodeA == guiNodeB) continue;

        // nodeA = projectNodeToContext(nodeA->getNode(), ctx);
        // nodeB = projectNodeToContext(nodeB->getNode(), ctx);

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

static Graph buildGraphFromPrepared(const UpdateLayout::PreparedSubGraph& sg)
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

enum VisitState
{
    NOT_VISITED,
    VISITING,
    VISITED
};

static uint64_t edgeKey(BaseNodeGui* a, BaseNodeGui* b)
{
    return
        (uint64_t)reinterpret_cast<uintptr_t>(a) ^
        ((uint64_t)reinterpret_cast<uintptr_t>(b) << 32);
}

static void detectCyclesDFS(
    BaseNodeGui* node,
    Graph& graph,
    std::unordered_map<BaseNodeGui*, VisitState>& states,
    std::unordered_set<uint64_t>& feedbackEdges)
{
    states[node] = VISITING;

    for (auto* out : graph[node].outputs)
    {
        if (!out)
            continue;

        auto it = states.find(out);

        if (it == states.end())
            continue;

        // ==========================================
        // BACK EDGE => cycle
        // ==========================================
        if (it->second == VISITING)
        {
            feedbackEdges.insert(edgeKey(node, out));
            continue;
        }

        // ==========================================
        // DFS
        // ==========================================
        if (it->second == NOT_VISITED)
        {
            detectCyclesDFS(
                out,
                graph,
                states,
                feedbackEdges);
        }
    }

    states[node] = VISITED;
}


static void computeLayers(Graph& graph)
{
    // =====================================================
    // RESET
    // =====================================================

    for (auto& [_, n] : graph)
        n.layer = 0;

    // =====================================================
    // DETECT FEEDBACK EDGES (cycles)
    // =====================================================

    std::unordered_map<BaseNodeGui*, VisitState> states;

    for (auto& [gui, _] : graph)
        states[gui] = NOT_VISITED;

    std::unordered_set<uint64_t> feedbackEdges;

    for (auto& [gui, _] : graph)
    {
        if (states[gui] == NOT_VISITED)
        {
            detectCyclesDFS(
                gui,
                graph,
                states,
                feedbackEdges);
        }
    }

    // =====================================================
    // COMPUTE IN-DEGREE (without feedback edges)
    // =====================================================

    std::unordered_map<BaseNodeGui*, int> indegree;

    for (auto& [gui, _] : graph)
        indegree[gui] = 0;

    for (auto& [gui, node] : graph)
    {
        for (auto* out : node.outputs)
        {
            if (!out)
                continue;

            if (feedbackEdges.count(edgeKey(gui, out)))
                continue;

            indegree[out]++;
        }
    }

    // =====================================================
    // TOPOLOGICAL LAYERING
    // =====================================================

    std::queue<BaseNodeGui*> q;

    for (auto& [gui, deg] : indegree)
    {
        if (deg == 0)
            q.push(gui);
    }

    while (!q.empty())
    {
        BaseNodeGui* current = q.front();
        q.pop();

        auto& node = graph[current];

        for (auto* out : node.outputs)
        {
            if (!out)
                continue;

            // Ignore cycle edges
            if (feedbackEdges.count(edgeKey(current, out)))
                continue;

            auto& outNode = graph[out];

            outNode.layer =
                std::max(outNode.layer, node.layer + 1);

            indegree[out]--;

            if (indegree[out] == 0)
                q.push(out);
        }
    }

    // =====================================================
    // OPTIONAL COMPACTION PASS
    // =====================================================

    bool changed = true;

    while (changed)
    {
        changed = false;

        for (auto& [gui, node] : graph)
        {
            if (node.outputs.empty())
                continue;

            int minLayer = std::numeric_limits<int>::max();

            for (auto* out : node.outputs)
            {
                if (!out)
                    continue;

                if (feedbackEdges.count(edgeKey(gui, out)))
                    continue;

                minLayer =
                    std::min(
                        minLayer,
                        graph[out].layer - 1);
            }

            if (minLayer != std::numeric_limits<int>::max()
                && minLayer > node.layer)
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


Vec2d estimate_size_without_draw(BaseNodeGui * gui) {
    constexpr static float charWidth = 8.0f;
    constexpr static float lineHeight = 40.f;

    // =========================
    // HEADER
    // =========================
    const char* name = gui->getName();
    size_t len = name ? strlen(name) : 4;


    float headerWidth  = len * charWidth;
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
    for (auto s : gui->input_sockets()) {
        if (!s) continue;
        if (!s->isVisible()) continue;
        nbInputs++;

        leftWidth = std::max(leftWidth,
            estimateTextWidth(s->getName()));
    }

    // OUTPUTS
    for (auto s : gui->output_sockets()) {
        if (!s) continue;
        if (!s->isVisible()) continue;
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
    float centerMinWidth = 80.f;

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

    return Vec2d(width, height);
}


Vec2d UpdateLayout::getNodeSize(BaseNodeGui* gui) {
    if (!gui) return Vec2d(120.f, 60.f);

    const auto valid = [](ImVec2 size) {
        return std::isfinite(size.x) && std::isfinite(size.y) &&
               size.x > 0.0f && size.y > 0.0f;
    };

    if (ed::GetCurrentEditor()) {
        // An expanded ChildCanvas has a full painted group and a smaller
        // backend interaction rectangle. The painted size is authoritative.
        if (auto* graph = NodeEditor::getActiveFrameGraph()) {
            if (auto* frame = graph->findNode(gui)) {
                const ImVec2 visual = frame->renderedVisualSize();
                if (valid(visual)) return Vec2d(visual.x, visual.y);
            }
        }

        // Use the exact node dimensions when the backend has rendered it.
        // Never take max(p_size, native): p_size can contain an old expanded
        // subtree extent or an obsolete width estimate.
        ImRect bounds;
        if (ed::GetNodeBounds(gui->getId(), &bounds)) {
            const ImVec2 native = bounds.GetSize();
            if (valid(native)) return Vec2d(native.x, native.y);
        }

        // Layout can run before this frame's draw. The last native size is
        // still preferable to the persisted estimate when available.
        const ImVec2 native = ed::GetNodeSize(gui->getId());
        if (valid(native)) return Vec2d(native.x, native.y);
    }

    // Only a node that has never been submitted may need an estimate.
    Vec2d size = gui->getSize();
    if (size[0] <= 0.0 || size[1] <= 0.0)
        size = estimate_size_without_draw(gui);
    return size;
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
            auto size = UpdateLayout::getNodeSize(n->gui);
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

        // Keep a real gutter even for small/compact nodes. Pure proportional
        // spacing made narrow layers visually collapse onto one another.
        const float gap = std::max(static_cast<float>(minHorizontalSpace),
                                   layerWidths[layerId] * static_cast<float>(hSpace));
        currentX += layerWidths[layerId] + gap;
    }

    // =====================================================
    // 3) Calcul hauteur des layers
    // =====================================================
    std::map<int, float> layerHeights;
    float maxHeight = 0.f;

    for (auto& [layerId, vec] : layers)
    {
        float h = 0.f;

        for (size_t i = 0; i < vec.size(); ++i)
        {
            auto size = UpdateLayout::getNodeSize(vec[i]->gui);
            h += static_cast<float>(size[1]);
            if (i + 1 < vec.size())
                h += std::max(static_cast<float>(minVerticalSpace),
                              static_cast<float>(size[1] * vSpace));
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
            auto size = UpdateLayout::getNodeSize(n->gui);

            n->x = layerX[layerId];
            n->y = y;

            n->gui->setPosition(Vec2d(n->x, n->y));

            const float spacing = std::max(static_cast<float>(minVerticalSpace),
                                           static_cast<float>(size[1] * vSpace));
            y += static_cast<float>(size[1]) + spacing;

            b.minX = std::min(b.minX, n->x);
            b.minY = std::min(b.minY, n->y);
            b.maxX = std::max(b.maxX, n->x + size[0]);
            b.maxY = std::max(b.maxY, n->y + size[1]);
        }
    }

    return b;
}

// =========================================================

void UpdateLayout::update_prepared_layout(const std::vector<PreparedSubGraph>& subgraphs, int iterations)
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

void UpdateLayout::update_layout(core::ContainerContext * ctx,int iterations) {
    if (!ctx) return;
    auto subgraphs = buildPreparedSubGraphs(ctx);
    update_prepared_layout(subgraphs,iterations);
}

void UpdateLayout::initialize_missing_layout(core::ContainerContext* ctx, int iterations) {
    if (!ctx) return;
    auto subgraphs = buildPreparedSubGraphs(ctx);
    struct SavedPosition { Vec2d position; bool initialized; };
    std::unordered_map<BaseNodeGui*, SavedPosition> saved;
    bool hasMissing = false;
    for (const auto& subgraph : subgraphs) {
        for (BaseNodeGui* gui : subgraph.nodes) {
            if (!gui || saved.count(gui)) continue;
            if (gui->getSize().norm() == 0)
                gui->p_size.setValue(estimate_size_without_draw(gui));
            const bool initialized = gui->hasInitializedPosition();
            saved.emplace(gui, SavedPosition{gui->getPosition(), initialized});
            hasMissing |= !initialized;
        }
    }

    if (hasMissing) {
        update_prepared_layout(subgraphs, iterations);
        for (const auto& subgraph : subgraphs) {
            Vec2d anchorOffset{0, 0};
            bool hasAnchor = false;
            for (BaseNodeGui* gui : subgraph.nodes) {
                auto found = saved.find(gui);
                if (found == saved.end() || !found->second.initialized) continue;
                anchorOffset = found->second.position - gui->getPosition();
                hasAnchor = true;
                break;
            }
            for (BaseNodeGui* gui : subgraph.nodes) {
                auto found = saved.find(gui);
                if (found == saved.end()) continue;
                if (found->second.initialized)
                    gui->setPosition(found->second.position);
                else if (hasAnchor)
                    gui->setPosition(gui->getPosition() + anchorOffset);
            }
        }
    }

}




}

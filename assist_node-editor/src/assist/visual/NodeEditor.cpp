#include <assist/visual/NodeEditor.h>
#include <assist/visual/NodeView.h>
#include <queue>
#include <stack>


namespace assist::visual {

constexpr static double hSpace = 1.5f;
constexpr static double vSpace = 0.4f;

double NodeEditor::drawPins(
    NodeView* fw,
    Iterable<NodePinGui> pins,
    float width)
{
    float sz_in    = 0.f;
    float sz_out   = 0.f;
    float sz_inout = 0.f;
    float sz_task  = 0.f;

    std::vector<NodePinGui*> inouts;
    std::vector<NodePinGui*> ins;
    std::vector<NodePinGui*> outs;
    std::vector<NodePinGui*> tasks;

    /// CLASSIFICATION

    for (auto* pin : pins) {
        if (!pin || !pin->isVisible())
            continue;

        switch (pin->getPinType()) {
            case NodePinGui::PIN_INOUT:
                inouts.push_back(pin);
                break;

            case NodePinGui::PIN_INPUT:
                ins.push_back(pin);
                break;

            case NodePinGui::PIN_OUTPUT:
                outs.push_back(pin);
                break;

            case NodePinGui::PIN_TASK:
                tasks.push_back(pin);
                break;
        }
    }

    /// INOUT
    if (!inouts.empty()) {
        ImGui::Dummy(ImVec2(0,0));

        for (auto* pin : inouts) {
            sz_inout = std::max(sz_inout,pin->draw(fw, width));
        }
    }

    /// INPUT / OUTPUT
    if (!ins.empty() || !outs.empty()) {
        double pos_y = ImGui::GetCursorPosY();

        ImGui::Dummy(ImVec2(0,0));

        /// INPUTS
        for (auto* pin : ins) {
            sz_in = std::max(sz_in,pin->draw(fw, width));
        }

        double pos_y_in = ImGui::GetCursorPosY();

        /// RESET Y
        ImGui::SetCursorPosY(pos_y);
        ImGui::Dummy(ImVec2(0,0));

        /// OUTPUTS
        for (auto* pin : outs) {
            sz_out = std::max(sz_out,pin->draw(fw, width));
        }

        double pos_y_out = ImGui::GetCursorPosY();

        /// FINAL Y
        ImGui::SetCursorPosY(std::max(pos_y_in, pos_y_out));
        ImGui::Dummy(ImVec2(0,0));
    }

    /// TASKS

    if (!tasks.empty()) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(width - size_padding_x(), 0),
                    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Dummy(ImVec2(0,0));

        for (auto* pin : tasks) {
            sz_task = std::max(sz_task,pin->draw(fw, width));
        }
    }

    return std::max({sz_in + sz_out + 100.f,sz_inout,sz_task});
}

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
static std::vector<PreparedSubGraph> buildPreparedSubGraphs(core::ContainerContext* ctx) {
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

// static void computeLayers(Graph& graph)
// {
//     for (auto& [_, n] : graph)
//         n.layer = 0;

//     bool changed = true;

//     while (changed)
//     {
//         changed = false;

//         for (auto& [_, node] : graph)
//         {
//             for (auto* out : node.outputs)
//             {
//                 int newLayer = node.layer + 1;

//                 if (graph[out].layer < newLayer)
//                 {
//                     graph[out].layer = newLayer;
//                     changed = true;
//                 }
//             }
//         }
//     }

//     changed = true;

//     while (changed)
//     {
//         changed = false;

//         for (auto& [_, node] : graph)
//         {
//             if (node.outputs.empty())
//                 continue;

//             int minLayer = std::numeric_limits<int>::max();

//             for (auto* out : node.outputs)
//                 minLayer = std::min(minLayer, graph[out].layer - 1);

//             if (minLayer > node.layer)
//             {
//                 node.layer = minLayer;
//                 changed = true;
//             }
//         }
//     }
// }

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

void NodeEditor::update_layout(core::ContainerContext * ctx,int iterations) {
    if (!ctx) return;
    auto subgraphs = buildPreparedSubGraphs(ctx);
    applyAutoLayout(subgraphs,iterations);
}

void NodeEditor::drawDebug(core::ContainerContext* ctx) {
    if (!ctx) return;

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









// template<class T>
// inline ImVec2 drawPins(T * node, ImVec2 size, NodeView * fw) {
//     ImVec2 posc = ImGui::GetCursorPos();

//     float sz_in = 0;
//     float sz_out = 0;
//     float sz_inout = 0;
//     float sz_task = 0;

//     double py = ImGui::GetCursorPosY();
//     ImGui::Dummy(ImVec2(0,0));

//     struct PinLayout {
//         std::unordered_set<NodePinGui *> inout;
//         std::unordered_set<NodePinGui*> in;
//         std::unordered_set<NodePinGui*> out;
//     };

//     PinLayout pin_layout;
//     std::unordered_map<core::BaseLocalTask*, PinLayout> tasks_layout;

//     for (auto c : node->getConnectable()) {
//         auto pin = NodeEditor::toPinGui(c);
//         if(!pin) continue;

//         auto in = pin->input_sockets();
//         auto out = pin->output_sockets();

//         auto task = dynamic_cast<core::BaseLocalTask*>(c->getConnectableOwner());
//         PinLayout & layout = task == NULL ? pin_layout : tasks_layout[task];

//         if (in.empty() && out.empty()) continue;
//         else if (! in.empty() && out.empty()) layout.in.insert(pin);
//         else if (in.empty() && ! out.empty()) layout.out.insert(pin);
//         else layout.inout.insert(pin);
//     }


//     // auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
//     // auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);

//     // ///PARAMS
//     // if(link_container && fw->show_data_links()) {
//     //     for (auto param : m_node->getParams()){
//     //         auto data_link = NodeEditor::toPinGui(param->toConnectable());
//     //         if(!data_link) continue;
//     //         sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
//     //     }
//     // }

//     // ///INOUT
//     // if(link_container && fw->show_data_links()) {
//     //     for (auto link : link_container->getLinks()) {
//     //         if(!dynamic_cast<core::BaseDataLinkInOut*>(link)) continue;

//     //         auto data_link = NodeEditor::toPinGui(link);
//     //         if(!data_link) continue;

//     //         sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
//     //     }
//     // }


//     // ///INPUT
//     // double pos_y = ImGui::GetCursorPosY();
//     // ImGui::Dummy(ImVec2(0,0));

//     // if (link_container && fw->show_data_links()) {
//     //     for (auto link : link_container->getLinks()) {
//     //         if(!dynamic_cast<core::BaseDataListInput*>(link)
//     //         && !dynamic_cast<core::BaseDataLinkIn*>(link)) continue;

//     //         auto data_link = NodeEditor::toPinGui(link);
//     //         if(!data_link) continue;

//     //         sz_in = std::max(sz_in, data_link->draw(fw, size.x));
//     //     }
//     // }

//     // double pos_y_in = ImGui::GetCursorPosY();
//     // ImGui::SetCursorPosY(pos_y);
//     // ImGui::Dummy(ImVec2(0,0));

//     // ///OUTPUT
//     // if (link_container && fw->show_data_links()) {
//     //     for (auto it=link_container->getDataOuts().cbegin();it!=link_container->getDataOuts().cend();it++) {
//     //         core::BaseDataOut * link = *it;

//     //         auto data_link = NodeEditor::toPinGui(link);
//     //         if(!data_link) continue;

//     //         sz_out = std::max(sz_out, data_link->draw(fw,size.x));
//     //     }

//     //     for (auto it=link_container->getLinks().cbegin();it!=link_container->getLinks().cend();it++) {
//     //         core::BaseLink * link = *it;
//     //         if(!dynamic_cast<core::BaseDataLinkOut*>(link)) continue;

//     //         auto data_link = NodeEditor::toPinGui(link);
//     //         if(!data_link) continue;

//     //         sz_out = std::max(sz_out, data_link->draw(fw,size.x));
//     //     }
//     // }

//     // double pos_y_out = ImGui::GetCursorPosY();

//     // ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
//     // ImGui::Dummy(ImVec2(0,0));

//     // ///TASKS
//     // if(task_container && fw->show_tasks() && task_container->getTasks().size()) {
//     //     ImGui::SetCursorPosX(posc.x);
//     //     ImGui::Dummy(ImVec2(0,0));

//     //     for(core::BaseLocalTask* task : task_container->getTasks()) {
//     //         auto task_link = NodeEditor::toPinGui(task);
//     //         if(!task_link) continue;

//     //         sz_task = std::max(sz_task, task_link->draw(fw,size.x));
//     //     }
//     // }

//     // double sizeX = std::max(std::max(sz_in + sz_out + 100, sz_inout), sz_task);
//     // double sizeY = ImGui::GetCursorPosY() - py;

//     // m_header_size[0] = std::max(m_header_size[0],sizeX);
//     // m_header_size[1] += sizeY + size_padding_y();
// }

}

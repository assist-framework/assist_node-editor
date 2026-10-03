#define IMGUI_DEFINE_MATH_OPERATORS
#include <node-editor.h>
#include <imgui.h>

#include <cassert>
#include <cmath>
#include <map>
#include <fstream>
#include <iomanip>
#include <string>

namespace ed = ax::NodeEditor;

namespace {

bool near(float a, float b, float eps = 0.51f) { return std::abs(a-b) <= eps; }
bool near(ImVec2 a, ImVec2 b, float eps = 0.51f) { return near(a.x,b.x,eps) && near(a.y,b.y,eps); }

void beginFrame() {
    auto& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1200, 800);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0,0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    ImGui::Begin("canvas-test", nullptr,
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

void endFrame() {
    ImGui::End();
    ImGui::Render();
}

struct Sample {
    ImRect n1, n2;
    ImRect p1, p2;
    ImVec2 pp1, pp2;
    ImVec2 l1, l2;
};

Sample render(ed::EditorContext* ctx, int& nodeA, int& nodeB, int& pinA, int& pinB, int& link) {
    beginFrame();
    ed::SetCurrentEditor(ctx);
    ed::Begin("relations");

    ed::SetNodePosition(ed::NodeId(&nodeA), ImVec2(100, 120));
    ed::BeginNode(ed::NodeId(&nodeA));
    ImGui::TextUnformatted("A");
    ImGui::Dummy(ImVec2(140, 6));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 120.0f);
    ed::BeginPin(ed::PinId(&pinA), ed::PinKind::Output);
    ImGui::Dummy(ImVec2(18,18));
    ed::EndPin();
    ImGui::Dummy(ImVec2(140, 6));
    ed::EndNode();

    ed::SetNodePosition(ed::NodeId(&nodeB), ImVec2(420, 120));
    ed::BeginNode(ed::NodeId(&nodeB));
    ImGui::TextUnformatted("B");
    ImGui::Dummy(ImVec2(140, 6));
    ed::BeginPin(ed::PinId(&pinB), ed::PinKind::Input);
    ImGui::Dummy(ImVec2(18,18));
    ed::EndPin();
    ImGui::Dummy(ImVec2(140, 6));
    ed::EndNode();

    assert(ed::Link(ed::LinkId(&link), ed::PinId(&pinA), ed::PinId(&pinB)));
    ed::End();

    Sample s;
    assert(ed::GetNodeBounds(ed::NodeId(&nodeA), &s.n1));
    assert(ed::GetNodeBounds(ed::NodeId(&nodeB), &s.n2));
    assert(ed::GetPinBounds(ed::PinId(&pinA), &s.p1));
    assert(ed::GetPinBounds(ed::PinId(&pinB), &s.p2));
    assert(ed::GetPinPivot(ed::PinId(&pinA), &s.pp1));
    assert(ed::GetPinPivot(ed::PinId(&pinB), &s.pp2));
    assert(ed::GetLinkEndpoints(ed::LinkId(&link), &s.l1, &s.l2));
    endFrame();
    return s;
}

} // namespace

void writeSvgSnapshot(const Sample& s, const char* path) {
    if (!path || !*path) return;
    std::ofstream out(path);
    assert(out && "Could not create node-editor geometry snapshot");
    const auto rect = [&](const char* cls, const ImRect& r) {
        out << "<rect class=\"" << cls << "\" x=\"" << r.Min.x
            << "\" y=\"" << r.Min.y << "\" width=\"" << r.GetWidth()
            << "\" height=\"" << r.GetHeight() << "\"/>\n";
    };
    const auto circle = [&](const char* cls, const ImVec2& p) {
        out << "<circle class=\"" << cls << "\" cx=\"" << p.x
            << "\" cy=\"" << p.y << "\" r=\"5\"/>\n";
    };
    out << std::fixed << std::setprecision(2);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"760\" height=\"360\" "
           "viewBox=\"0 0 760 360\">\n"
           "<style>"
           ".node{fill:#222;stroke:#aaa;stroke-width:2}.pin{fill:none;stroke:#ffb74d;stroke-width:2}"
           ".pivot{fill:#ffb74d}.link{stroke:#80cbc4;stroke-width:3;fill:none}"
           ".label{fill:#ddd;font:14px monospace}"
           "</style>\n";
    out << "<line class=\"link\" x1=\"" << s.l1.x << "\" y1=\"" << s.l1.y
        << "\" x2=\"" << s.l2.x << "\" y2=\"" << s.l2.y << "\"/>\n";
    rect("node", s.n1); rect("node", s.n2);
    rect("pin", s.p1); rect("pin", s.p2);
    circle("pivot", s.pp1); circle("pivot", s.pp2);
    out << "<text class=\"label\" x=\"20\" y=\"28\">post-render geometry: node / pin rect / pivot / link endpoints</text>\n";
    out << "</svg>\n";
}

void writeJsonSnapshot(const Sample& s, const char* path) {
    if (!path || !*path) return;
    std::ofstream out(path);
    assert(out && "Could not create node-editor geometry JSON snapshot");
    out << std::fixed << std::setprecision(3);
    auto vec = [&](const ImVec2& p) { out << "[" << p.x << "," << p.y << "]"; };
    auto rect = [&](const ImRect& r) {
        out << "{\"min\":"; vec(r.Min); out << ",\"max\":"; vec(r.Max); out << "}";
    };
    out << "{\n  \"nodeA\":"; rect(s.n1);
    out << ",\n  \"nodeB\":"; rect(s.n2);
    out << ",\n  \"pinA\":"; rect(s.p1);
    out << ",\n  \"pinB\":"; rect(s.p2);
    out << ",\n  \"pivotA\":"; vec(s.pp1);
    out << ",\n  \"pivotB\":"; vec(s.pp2);
    out << ",\n  \"linkStart\":"; vec(s.l1);
    out << ",\n  \"linkEnd\":"; vec(s.l2);
    out << "\n}\n";
}

int main(int argc, char** argv) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    unsigned char* pixels = nullptr;
    int w=0,h=0;
    ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    assert(pixels && w>0 && h>0);

    ed::Config cfg;
    cfg.SettingsFile = nullptr;
    auto* ctx = ed::CreateEditor(&cfg);

    int nodeA=0,nodeB=0,pinA=0,pinB=0,link=0;
    Sample reference{};
    for (int frame=0; frame<40; ++frame) {
        Sample s = render(ctx,nodeA,nodeB,pinA,pinB,link);
        assert(s.n1.GetWidth() > 0 && s.n1.GetHeight() > 0);
        assert(s.n2.GetWidth() > 0 && s.n2.GetHeight() > 0);
        assert(s.n1.Contains(s.pp1));
        assert(s.n2.Contains(s.pp2));
        // The rendered curve is intentionally aligned with the perceived icon
        // centre, slightly above the raw ImGui item pivot. GetLinkEndpoints()
        // reports the actual rendered anchors, not the unadjusted pin pivots.
        assert(std::abs(s.pp1.x-s.l1.x)<0.01f);
        assert(std::abs(s.pp2.x-s.l2.x)<0.01f);
        assert(std::abs((s.l1.y-s.pp1.y)+1.75f)<0.01f);
        assert(std::abs((s.l2.y-s.pp2.y)+1.75f)<0.01f);
        if (frame==2) reference=s;
        if (frame>2) {
            assert(near(s.n1.Min, reference.n1.Min)); assert(near(s.n1.Max, reference.n1.Max));
            assert(near(s.n2.Min, reference.n2.Min)); assert(near(s.n2.Max, reference.n2.Max));
            assert(near(s.p1.Min, reference.p1.Min)); assert(near(s.p1.Max, reference.p1.Max));
            assert(near(s.p2.Min, reference.p2.Min)); assert(near(s.p2.Max, reference.p2.Max));
            assert(near(s.pp1, reference.pp1)); assert(near(s.pp2, reference.pp2));
        }
    }

    // Optional visual/debug artifacts.  They are generated from the geometry
    // queried *after* ImGui finished the frame, so they show the exact relation
    // contract that the assertions above validate.
    if (argc > 1) writeSvgSnapshot(reference, argv[1]);
    if (argc > 2) writeJsonSnapshot(reference, argv[2]);

    // Hit-testing is resolved from post-render geometry, not from an estimated
    // pre-layout box. Click the actual node center and verify the reported ID.
    {
        auto& io = ImGui::GetIO();
        const ImVec2 screenCenter = ed::CanvasToScreen(reference.n1.GetCenter());
        io.MousePos = screenCenter;
        io.MouseDown[ImGuiMouseButton_Left] = true;
        (void)render(ctx,nodeA,nodeB,pinA,pinB,link);
        bool sawNodePress = false;
        for (const auto& event : ed::GetRenderEvents()) {
            if (event.type == ed::Detail::RenderEvent::Type::NodePressed &&
                event.node == ed::NodeId(&nodeA)) {
                sawNodePress = true;
                break;
            }
        }
        assert(sawNodePress);
        io.MouseDown[ImGuiMouseButton_Left] = false;
        (void)render(ctx,nodeA,nodeB,pinA,pinB,link);
    }

    // Overlap/event contract: geometry is two-dimensional and hit-testing is
    // resolved only after all nodes have been rendered.  Therefore Z order,
    // not submission order, decides which overlapping node receives the event.
    int lowNode=0, highNode=0, highPin=0;
    auto renderOverlap = [&](bool mouseDown, ImVec2 mouseCanvas) {
        auto& io = ImGui::GetIO();
        io.MousePos = ed::CanvasToScreen(mouseCanvas);
        io.MouseDown[ImGuiMouseButton_Left] = mouseDown;
        beginFrame();
        ed::SetCurrentEditor(ctx);
        ed::Begin("overlap-events");

        ed::SetNodePosition(ed::NodeId(&lowNode), ImVec2(160, 320));
        ed::SetNodeZPosition(ed::NodeId(&lowNode), 1.0f);
        ed::BeginNode(ed::NodeId(&lowNode));
        ImGui::Dummy(ImVec2(180, 90));
        ed::EndNode();

        ed::SetNodePosition(ed::NodeId(&highNode), ImVec2(190, 340));
        ed::SetNodeZPosition(ed::NodeId(&highNode), 5.0f);
        ed::BeginNode(ed::NodeId(&highNode));
        ImGui::Dummy(ImVec2(160, 24));
        ed::BeginPin(ed::PinId(&highPin), ed::PinKind::Input);
        ImGui::Dummy(ImVec2(18, 18));
        ed::EndPin();
        ImGui::Dummy(ImVec2(160, 34));
        ed::EndNode();
        ed::End();
        const auto events = ed::GetRenderEvents();
        endFrame();
        return events;
    };

    // Warm geometry, then click the common body area. Highest Z must win.
    (void)renderOverlap(false, ImVec2(220, 355));
    auto events = renderOverlap(true, ImVec2(220, 355));
    bool highPressed = false;
    for (const auto& event : events)
        highPressed |= event.type == ed::Detail::RenderEvent::Type::NodePressed &&
                       event.node == ed::NodeId(&highNode);
    assert(highPressed);
    (void)renderOverlap(false, ImVec2(220, 355));

    // A pin inside that same node has priority over the node body.
    ImVec2 highPinPivot{};
    assert(ed::GetPinPivot(ed::PinId(&highPin), &highPinPivot));
    events = renderOverlap(true, highPinPivot);
    bool pinPressed = false;
    for (const auto& event : events)
        pinPressed |= event.type == ed::Detail::RenderEvent::Type::PinPressed &&
                      event.pin == ed::PinId(&highPin);
    assert(pinPressed);
    (void)renderOverlap(false, highPinPivot);

    // Explicit group geometry is an outer extent, not an incremental request.
    // Rendering the same group repeatedly must therefore never grow it.
    ImVec2 groupRef{};
    int group=0;
    for (int frame=0; frame<40; ++frame) {
        beginFrame();
        ed::SetCurrentEditor(ctx);
        ed::Begin("group-stability");
        ed::SetNodePosition(ed::NodeId(&group), ImVec2(80,80));
        ed::BeginNode(ed::NodeId(&group));
        ed::Group(ImVec2(300,180));
        ImGui::Dummy(ImVec2(50,30));
        ed::EndNode();
        ed::End();
        ImVec2 size = ed::GetNodeSize(ed::NodeId(&group));
        endFrame();
        if(frame==1) groupRef=size;
        if(frame>1) assert(near(size,groupRef));
    }


    // Model-owned size contract: even deliberately overflowing ImGui content
    // must never grow an explicitly-sized node from one frame to the next.
    int fixedNode=0;
    for (int frame=0; frame<20; ++frame) {
        beginFrame();
        ed::SetCurrentEditor(ctx);
        ed::Begin("fixed-size");
        ed::SetNodePosition(ed::NodeId(&fixedNode), ImVec2(520,360));
        ed::SetNodeSize(ed::NodeId(&fixedNode), ImVec2(220,110));
        ed::BeginNode(ed::NodeId(&fixedNode));
        ImGui::Dummy(ImVec2(420,180)); // intentionally larger than the node
        ed::EndNode();
        ed::End();
        const ImVec2 size=ed::GetNodeSize(ed::NodeId(&fixedNode));
        endFrame();
        assert(near(size,ImVec2(220,110)));
    }

    // Hover is resolved from previous post-render geometry at Begin(), so a
    // node can request its tooltip before submitting itself in the new frame.
    {
        auto& io=ImGui::GetIO();
        io.MousePos=ed::CanvasToScreen(reference.n1.GetCenter());
        (void)render(ctx,nodeA,nodeB,pinA,pinB,link); // warm live geometry under the cursor
        io.MousePos=ed::CanvasToScreen(reference.n1.GetCenter());
        beginFrame();
        ed::SetCurrentEditor(ctx);
        ed::Begin("relations");
        assert(ed::GetHoveredNode()==ed::NodeId(&nodeA));
        ed::End();
        endFrame();
    }

    // Drag contract: pressing the node body creates a DragAction; moving the
    // mouse while held updates the backend's logical position before the model
    // consumes that displacement.
    int dragNode=0;
    auto drawDragNode=[&](bool setPosition) {
        ed::Begin("drag-test");
        if(setPosition) ed::SetNodePosition(ed::NodeId(&dragNode),ImVec2(120,500));
        ed::SetNodeSize(ed::NodeId(&dragNode),ImVec2(180,90));
        ed::BeginNode(ed::NodeId(&dragNode));
        ImGui::Dummy(ImVec2(120,40));
        ed::EndNode();
        ed::ProcessInteractions();
        ed::End();
    };
    {
        auto& io=ImGui::GetIO();
        io.MousePos=ed::CanvasToScreen(ImVec2(150,530)); io.MouseDown[0]=false;
        beginFrame(); ed::SetCurrentEditor(ctx); drawDragNode(true); endFrame();
        io.MousePos=ed::CanvasToScreen(ImVec2(150,530)); io.MouseDown[0]=true;
        beginFrame(); ed::SetCurrentEditor(ctx); drawDragNode(false); endFrame();
        io.MousePos=ed::CanvasToScreen(ImVec2(210,555)); io.MouseDown[0]=true;
        beginFrame(); ed::SetCurrentEditor(ctx); drawDragNode(false);
        const ImVec2 moved=ed::GetNodePosition(ed::NodeId(&dragNode));
        auto* action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
        assert(action && action->AsDrag());
        endFrame();
        assert(moved.x>170.0f && moved.y>520.0f);
        io.MouseDown[0]=false;
        beginFrame(); ed::SetCurrentEditor(ctx); drawDragNode(false); endFrame();
    }

    // Resize contract: group/resize-proxy borders create a SizeAction while the
    // interior remains available to the visible node above it.
    int resizeNode=0;
    {
        auto& io=ImGui::GetIO();
        auto drawResizeNode=[&]() {
            ed::Begin("resize-test");
            ed::SetNodePosition(ed::NodeId(&resizeNode),ImVec2(700,420));
            ed::SetNodeSize(ed::NodeId(&resizeNode),ImVec2(220,120));
            ed::BeginNode(ed::NodeId(&resizeNode));
            reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetNodeBuilder().m_IsGroup=true;
            ImGui::Dummy(ImVec2(100,40));
            ed::EndNode();
            ed::ProcessInteractions();
            ed::End();
        };
        io.MousePos=ed::CanvasToScreen(ImVec2(700,470)); io.MouseDown[0]=false;
        beginFrame(); ed::SetCurrentEditor(ctx); drawResizeNode(); endFrame();
        io.MousePos=ed::CanvasToScreen(ImVec2(701,470)); io.MouseDown[0]=true;
        beginFrame(); ed::SetCurrentEditor(ctx); drawResizeNode();
        auto* action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
        assert(action && action->AsSize());
        endFrame();
        io.MouseDown[0]=false;
        beginFrame(); ed::SetCurrentEditor(ctx); drawResizeNode(); endFrame();
    }

    // Zoom contract: wheel zoom changes the view transform while leaving all
    // persistent node sizes/positions expressed in the same canvas units.
    {
        auto& io=ImGui::GetIO();
        const float before=ed::GetCurrentZoom();
        io.MousePos=ImVec2(600,400);
        beginFrame();
        io.MouseWheel=1.0f; // backend normally supplies this before NewFrame
        ed::SetCurrentEditor(ctx);
        ed::Begin("zoom-test");
        ed::ProcessInteractions();
        ed::End();
        const float after=ed::GetCurrentZoom();
        endFrame();
        assert(after>before);
        io.MouseWheel=0.0f;
    }

    // Connection contract: while dragging from one pin to another QueryNewLink
    // exposes the exact endpoint IDs before the mouse is released.
    int connectA=0,connectB=0,connectPinA=0,connectPinB=0;
    auto drawConnect=[&](bool* queried) {
        ed::Begin("connect-test");
        ed::SetNodePosition(ed::NodeId(&connectA),ImVec2(100,650));
        ed::SetNodeSize(ed::NodeId(&connectA),ImVec2(150,80));
        ed::BeginNode(ed::NodeId(&connectA));
        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+110);
        ed::BeginPin(ed::PinId(&connectPinA),ed::PinKind::Output); ImGui::Dummy(ImVec2(18,18)); ed::EndPin();
        ed::EndNode();
        ed::SetNodePosition(ed::NodeId(&connectB),ImVec2(390,650));
        ed::SetNodeSize(ed::NodeId(&connectB),ImVec2(150,80));
        ed::BeginNode(ed::NodeId(&connectB));
        ed::BeginPin(ed::PinId(&connectPinB),ed::PinKind::Input); ImGui::Dummy(ImVec2(18,18)); ed::EndPin();
        ed::EndNode();
        ed::ProcessInteractions();
        if(queried) {
            ed::PinId a{},b{};
            *queried=ed::BeginCreate() && ed::QueryNewLink(&a,&b) &&
                     a==ed::PinId(&connectPinA) && b==ed::PinId(&connectPinB);
            ed::EndCreate();
        }
        ed::End();
    };
    ImVec2 ca{},cb{};
    {
        auto& io=ImGui::GetIO();
        io.MouseDown[0]=false; io.MousePos=ImVec2(0,0);
        beginFrame(); ed::SetCurrentEditor(ctx); drawConnect(nullptr);
        assert(ed::GetPinPivot(ed::PinId(&connectPinA),&ca));
        assert(ed::GetPinPivot(ed::PinId(&connectPinB),&cb));
        endFrame();

        io.MousePos=ed::CanvasToScreen(ca); io.MouseDown[0]=true;
        beginFrame(); ed::SetCurrentEditor(ctx); drawConnect(nullptr); endFrame();
        bool queried=false;
        io.MousePos=ed::CanvasToScreen(cb); io.MouseDown[0]=true;
        beginFrame(); ed::SetCurrentEditor(ctx); drawConnect(&queried); endFrame();
        assert(queried);
        io.MouseDown[0]=false;
        beginFrame(); ed::SetCurrentEditor(ctx); drawConnect(nullptr); endFrame();
    }

    ed::SetCurrentEditor(nullptr);
    ed::DestroyEditor(ctx);
    ImGui::DestroyContext();
    return 0;
}

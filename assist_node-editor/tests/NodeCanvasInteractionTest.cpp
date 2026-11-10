#define IMGUI_DEFINE_MATH_OPERATORS
#include <node-editor.h>
#include <imgui.h>

#include <cassert>
#include <cmath>

namespace ed = ax::NodeEditor;

namespace {
void beginFrame() {
    auto& io=ImGui::GetIO();
    io.DisplaySize=ImVec2(1200,800);
    io.DeltaTime=1.0f/60.0f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0,0),ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize,ImGuiCond_Always);
    ImGui::Begin("interaction-test",nullptr,
                 ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|
                 ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
}
void endFrame(){ImGui::End();ImGui::Render();}

struct SceneIds {
    int group=0,edgeGroup=0,a=0,b=0,pa=0,pb=0,link=0,resize=0,resizeInner=0;
    int selectA=0,selectB=0,contentNode=0;
};

void drawPair(ed::EditorContext* ctx, SceneIds& ids, bool process=true) {
    ed::SetCurrentEditor(ctx);
    ed::Begin("pair");
    // Large enclosing group behind the two nodes. The link crosses its body,
    // so selecting the link exercises pin > link > node/group hit priority.
    ed::SetNodePosition(ed::NodeId(&ids.group),ImVec2(60,80));
    ed::SetNodeSize(ed::NodeId(&ids.group),ImVec2(580,180));
    ed::SetNodeZPosition(ed::NodeId(&ids.group),-5.0f);
    ed::BeginNode(ed::NodeId(&ids.group));
    ed::Group(ImVec2(580,180));
    ImGui::Dummy(ImVec2(560,160));
    ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));
    ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));
    ed::BeginNode(ed::NodeId(&ids.a));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130.0f);
    ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output); ImGui::Dummy(ImVec2(18,18)); ed::EndPin();
    ed::EndNode();

    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));
    ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));
    ed::BeginNode(ed::NodeId(&ids.b));
    ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input); ImGui::Dummy(ImVec2(18,18)); ed::EndPin();
    ed::EndNode();
    ed::Link(ed::LinkId(&ids.link),ed::PinId(&ids.pa),ed::PinId(&ids.pb),ImVec4(0.82f,0.82f,0.82f,1.0f),1.7f);
    if(process) ed::ProcessInteractions();
    ed::End();
}

void drawSelectionPair(ed::EditorContext* ctx, SceneIds& ids) {
    ed::SetCurrentEditor(ctx);
    ed::Begin("selection-pair");
    ed::SetNodePosition(ed::NodeId(&ids.selectA), ImVec2(80, 300));
    ed::SetNodeSize(ed::NodeId(&ids.selectA), ImVec2(140, 70));
    ed::BeginNode(ed::NodeId(&ids.selectA)); ImGui::Dummy(ImVec2(80, 30)); ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.selectB), ImVec2(320, 300));
    ed::SetNodeSize(ed::NodeId(&ids.selectB), ImVec2(140, 70));
    ed::BeginNode(ed::NodeId(&ids.selectB)); ImGui::Dummy(ImVec2(80, 30)); ed::EndNode();
    ed::ProcessInteractions();
    ed::End();
}
}

int main(){
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    unsigned char* pixels=nullptr;int w=0,h=0;
    ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    assert(pixels&&w>0&&h>0);
    ed::Config cfg; cfg.SettingsFile=nullptr;
    auto* ctx=ed::CreateEditor(&cfg);
    SceneIds ids;
    auto& io=ImGui::GetIO();

    // Warm geometry.
    io.MousePos=ImVec2(0,0);io.MouseDown[0]=false;
    beginFrame();drawPair(ctx,ids);endFrame();
    ImRect aBounds{};ImVec2 pa{},pb{};
    assert(ed::GetNodeBounds(ed::NodeId(&ids.a),&aBounds));
    assert(ed::GetPinPivot(ed::PinId(&ids.pa),&pa));
    assert(ed::GetPinPivot(ed::PinId(&ids.pb),&pb));
    // Ordering introspection follows the actually rendered routed curve, not
    // merely the remote endpoint.  Both directional probes must be available
    // for every live ordinary link.
    ImVec2 startOrderProbe{}, endOrderProbe{};
    assert(ed::GetLinkOrderProbes(ed::LinkId(&ids.link), &startOrderProbe, &endOrderProbe));
    assert(std::isfinite(startOrderProbe.x) && std::isfinite(startOrderProbe.y));
    assert(std::isfinite(endOrderProbe.x) && std::isfinite(endOrderProbe.y));

    // Explicit SetNodeSize is a minimum, never a clip rectangle. Long content
    // enlarges the logical node identically at zoom 1 and zoom 0.5.
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("intrinsic-size");
    ed::SetCurrentView(ImVec2(300, 200), 1.0f);
    ed::SetNodePosition(ed::NodeId(&ids.contentNode), ImVec2(120, 80));
    ed::SetNodeSize(ed::NodeId(&ids.contentNode), ImVec2(70, 30));
    ed::BeginNode(ed::NodeId(&ids.contentNode));
    ImGui::TextUnformatted("A deliberately very long task label that must remain inside its block");
    ed::EndNode(); ed::End(); endFrame();
    const ImVec2 contentSizeAtOne = ed::GetNodeSize(ed::NodeId(&ids.contentNode));
    assert(contentSizeAtOne.x > 200.0f && contentSizeAtOne.y >= 30.0f);

    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("intrinsic-size");
    ed::SetCurrentView(ImVec2(300, 200), 0.5f);
    ed::SetNodePosition(ed::NodeId(&ids.contentNode), ImVec2(120, 80));
    ed::SetNodeSize(ed::NodeId(&ids.contentNode), ImVec2(70, 30));
    ed::BeginNode(ed::NodeId(&ids.contentNode));
    ImGui::TextUnformatted("A deliberately very long task label that must remain inside its block");
    ed::EndNode(); ed::End(); endFrame();
    const ImVec2 contentSizeAtHalf = ed::GetNodeSize(ed::NodeId(&ids.contentNode));
    assert(std::abs(contentSizeAtHalf.x-contentSizeAtOne.x) < 0.01f);
    assert(std::abs(contentSizeAtHalf.y-contentSizeAtOne.y) < 0.01f);

    // Exact camera state can be restored per application context.
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("view-state");
    ed::SetCurrentView(ImVec2(432.0f, 246.0f), 0.75f);
    const ImRect restoredView = ed::GetCurrentViewRect();
    assert(std::abs(restoredView.GetCenter().x-432.0f) < 0.01f);
    assert(std::abs(restoredView.GetCenter().y-246.0f) < 0.01f);
    assert(std::abs(ed::GetCurrentZoom()-0.75f) < 0.001f);
    ed::End(); endFrame();
    ed::SetCurrentEditor(ctx);

    // Ctrl-click adds to selection; Ctrl-clicking an already selected node
    // removes only that node on release.
    ed::ClearSelection();
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    ImRect selectA{}, selectB{};
    assert(ed::GetNodeBounds(ed::NodeId(&ids.selectA), &selectA));
    assert(ed::GetNodeBounds(ed::NodeId(&ids.selectB), &selectB));
    io.KeyCtrl=false; io.MousePos=ed::CanvasToScreen(selectA.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MouseDown[0]=false; beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(!ed::IsNodeSelected(ed::NodeId(&ids.selectB)));

    io.KeyCtrl=true; io.MousePos=ed::CanvasToScreen(selectB.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MouseDown[0]=false; beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectB)));

    // A plain click on an already-selected member collapses the set only when
    // released without movement. This keeps the single-click selection rule.
    io.KeyCtrl=false;
    io.MousePos=ed::CanvasToScreen(selectA.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MouseDown[0]=false;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(!ed::IsNodeSelected(ed::NodeId(&ids.selectB)));

    // Re-add B with Ctrl, then drag A without Ctrl. Both selected nodes must
    // move together, while a no-motion click still collapses the selection.
    io.KeyCtrl=true; io.MousePos=ed::CanvasToScreen(selectB.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MouseDown[0]=false; beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectB)));

    io.KeyCtrl=false;
    const ImVec2 beforeA = ed::GetNodePosition(ed::NodeId(&ids.selectA));
    const ImVec2 beforeB = ed::GetNodePosition(ed::NodeId(&ids.selectB));
    io.MousePos=ed::CanvasToScreen(selectA.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MousePos=ed::CanvasToScreen(selectA.GetCenter()+ImVec2(35.0f,18.0f));
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    auto* multiDrag = reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(multiDrag && multiDrag->AsDrag());
    assert(multiDrag->AsDrag()->m_Objects.size() == 2);
    const ImVec2 afterA = ed::GetNodePosition(ed::NodeId(&ids.selectA));
    const ImVec2 afterB = ed::GetNodePosition(ed::NodeId(&ids.selectB));
    assert(afterA.x > beforeA.x && afterA.y > beforeA.y);
    assert(afterB.x > beforeB.x && afterB.y > beforeB.y);
    io.MouseDown[0]=false; beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectB)));

    // Ctrl-click toggling remains available and removes only the clicked node.
    io.KeyCtrl=true; io.MousePos=ed::CanvasToScreen(selectA.GetCenter()); io.MouseDown[0]=true;
    beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    io.MouseDown[0]=false; beginFrame(); drawSelectionPair(ctx, ids); endFrame();
    assert(!ed::IsNodeSelected(ed::NodeId(&ids.selectA)));
    assert(ed::IsNodeSelected(ed::NodeId(&ids.selectB)));
    io.KeyCtrl=false; ed::ClearSelection();
    ed::SetCurrentView(ImVec2(600, 400), 1.0f);

    // Links are first-class selectable objects even when the curve lies inside
    // an enclosing group rectangle. A click on the rendered curve must select
    // the link before the group/node body so Delete can disconnect it.
    io.MousePos=ed::CanvasToScreen((pa+pb)*0.5f);io.MouseDown[0]=true;
    beginFrame();drawPair(ctx,ids);endFrame();
    assert(ed::IsLinkSelected(ed::LinkId(&ids.link)));
    io.MouseDown[0]=false;
    beginFrame();drawPair(ctx,ids);endFrame();

    // A link also wins if it lies directly on the resize border of a group.
    // This models the internal proxy case where the discreet structural route
    // follows a context boundary: selecting/disconnecting the link must remain
    // possible instead of unexpectedly resizing the enclosing block.
    ed::DeselectLink(ed::LinkId(&ids.link));
    const float edgeY=(pa.y+pb.y)*0.5f;
    io.MousePos=ed::CanvasToScreen(ImVec2((pa.x+pb.x)*0.5f,edgeY));
    io.MouseDown[0]=true;
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("edge-link-priority");
    ed::SetNodePosition(ed::NodeId(&ids.edgeGroup),ImVec2(60,edgeY));
    ed::SetNodeSize(ed::NodeId(&ids.edgeGroup),ImVec2(580,100));
    ed::SetNodeZPosition(ed::NodeId(&ids.edgeGroup),-4.0f);
    ed::BeginNode(ed::NodeId(&ids.edgeGroup));ed::Group(ImVec2(580,100));ImGui::Dummy(ImVec2(560,80));ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.a));ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130);ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.b));ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::Link(ed::LinkId(&ids.link),ed::PinId(&ids.pa),ed::PinId(&ids.pb),ImVec4(0.82f,0.82f,0.82f,1.0f),1.7f);
    ed::ProcessInteractions();
    assert(ed::IsLinkSelected(ed::LinkId(&ids.link)));
    auto* edgeAction=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(!edgeAction || !edgeAction->AsSize());
    ed::End();endFrame();
    io.MouseDown[0]=false;
    beginFrame();drawPair(ctx,ids);endFrame();

    // Hover is available at Begin() from previous post-render geometry.
    io.MousePos=ed::CanvasToScreen(aBounds.GetCenter());
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("pair");
    assert(ed::GetHoveredNode()==ed::NodeId(&ids.a));
    ed::End();endFrame();

    // Drag body.
    io.MousePos=ed::CanvasToScreen(aBounds.GetCenter());io.MouseDown[0]=true;
    beginFrame();drawPair(ctx,ids);endFrame();
    io.MousePos=ed::CanvasToScreen(aBounds.GetCenter()+ImVec2(55,25));io.MouseDown[0]=true;
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("drag");
    // Keep backend position from the previous frame rather than overwriting it.
    ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));
    ed::BeginNode(ed::NodeId(&ids.a));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::ProcessInteractions();
    auto* action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(action&&action->AsDrag());
    const ImVec2 moved=ed::GetNodePosition(ed::NodeId(&ids.a));
    ed::End();endFrame();
    assert(moved.x>100.0f);
    io.MouseDown[0]=false;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("drag");ed::ProcessInteractions();
    // ASSIST grouping/ungrouping commits on mouse-up and therefore needs the
    // DragAction to remain queryable for this release frame.
    action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(action&&action->AsDrag());
    ed::End();endFrame();
    // It is retired at the following Begin().
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("drag");
    assert(reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction()==nullptr);
    ed::End();endFrame();

    // Link creation query while hovering destination pin.
    beginFrame();drawPair(ctx,ids);endFrame();
    assert(ed::GetPinPivot(ed::PinId(&ids.pa),&pa));assert(ed::GetPinPivot(ed::PinId(&ids.pb),&pb));

    // A plain click on a pin is not a connection gesture. Until the pointer has
    // moved beyond the drag threshold no candidate is exposed and therefore no
    // create preview/connection transaction can start.
    io.MousePos=ed::CanvasToScreen(pa);io.MouseDown[0]=true;
    beginFrame();drawPair(ctx,ids);endFrame();
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("pin-click-without-drag");
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.a));ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130);ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.b));ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::ProcessInteractions();
    ed::PinId idleStart{},idleEnd{};assert(ed::BeginCreate());assert(!ed::QueryNewLink(&idleStart,&idleEnd));ed::EndCreate();
    ed::End();endFrame();
    io.MouseDown[0]=false;
    beginFrame();drawPair(ctx,ids);endFrame();

    io.MousePos=ed::CanvasToScreen(pa);io.MouseDown[0]=true;
    beginFrame();drawPair(ctx,ids);endFrame();
    io.MousePos=ed::CanvasToScreen(pb);io.MouseDown[0]=true;
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("pair");
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.a));ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130);ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.b));ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::ProcessInteractions();
    ed::PinId qs{},qe{};assert(ed::BeginCreate());assert(ed::QueryNewLink(&qs,&qe));assert(qs==ed::PinId(&ids.pa)&&qe==ed::PinId(&ids.pb));
    // Application compatibility feedback must recolour the preview immediately.
    const ImVec4 rejectColor(1.0f,0.2f,0.2f,1.0f), acceptColor(0.2f,1.0f,0.2f,1.0f);
    ed::RejectNewItem(rejectColor,3.0f); ImVec4 preview{}; float previewWidth=0.0f;
    assert(ed::GetCreatePreviewStyle(&preview,&previewWidth));
    assert(std::abs(preview.x-rejectColor.x)<1e-6f && std::abs(preview.y-rejectColor.y)<1e-6f && std::abs(previewWidth-3.0f)<1e-6f);
    ed::AcceptNewItem(acceptColor,4.0f); assert(ed::GetCreatePreviewStyle(&preview,&previewWidth));
    assert(std::abs(preview.x-acceptColor.x)<1e-6f && std::abs(preview.y-acceptColor.y)<1e-6f && std::abs(previewWidth-4.0f)<1e-6f);
    ed::EndCreate();ed::End();endFrame();

    // Connection target stability: once a target has been acquired, moving just
    // outside the ordinary 12 px pin hit box must not make QueryNewLink flicker.
    // The connection snap/hysteresis is expressed in screen pixels and survives
    // the final mouse-up on the same slightly offset position.
    const ImVec2 pbScreen = ed::CanvasToScreen(pb);
    io.MousePos = pbScreen + ImVec2(18.0f, 0.0f);
    io.MouseDown[0]=true;
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("pair");
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.a));ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130);ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.b));ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::ProcessInteractions();
    qs={};qe={};assert(ed::BeginCreate());assert(ed::QueryNewLink(&qs,&qe));
    assert(qs==ed::PinId(&ids.pa)&&qe==ed::PinId(&ids.pb));
    ed::AcceptNewItem(acceptColor,4.0f);ed::EndCreate();ed::End();endFrame();

    // Release at the same offset position. AcceptNewItem() must fire exactly in
    // this frame and the endpoint IDs must still be the acquired pair.
    io.MouseDown[0]=false;
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("pair");
    ed::SetNodePosition(ed::NodeId(&ids.a),ImVec2(100,120));ed::SetNodeSize(ed::NodeId(&ids.a),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.a));ImGui::SetCursorPosX(ImGui::GetCursorPosX()+130);ed::BeginPin(ed::PinId(&ids.pa),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.b),ImVec2(420,120));ed::SetNodeSize(ed::NodeId(&ids.b),ImVec2(180,90));ed::BeginNode(ed::NodeId(&ids.b));ed::BeginPin(ed::PinId(&ids.pb),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::ProcessInteractions();
    qs={};qe={};assert(ed::BeginCreate());assert(ed::QueryNewLink(&qs,&qe));
    assert(qs==ed::PinId(&ids.pa)&&qe==ed::PinId(&ids.pb));
    assert(ed::AcceptNewItem(acceptColor,4.0f));
    ed::EndCreate();ed::End();endFrame();

    // The release transaction is consumed exactly once.
    beginFrame();drawPair(ctx,ids);endFrame();
    ed::SetCurrentEditor(ctx);

    // Group edge produces SizeAction.
    io.MousePos=ed::CanvasToScreen(ImVec2(701,470));io.MouseDown[0]=false;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("resize");ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));ed::BeginNode(ed::NodeId(&ids.resize));reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetNodeBuilder().m_IsGroup=true;ImGui::Dummy(ImVec2(80,30));ed::EndNode();ed::ProcessInteractions();assert(ImGui::GetMouseCursor()==ImGuiMouseCursor_ResizeEW);ed::End();endFrame();
    io.MouseDown[0]=true;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("resize");ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));ed::BeginNode(ed::NodeId(&ids.resize));reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetNodeBuilder().m_IsGroup=true;ImGui::Dummy(ImVec2(80,30));ed::EndNode();ed::ProcessInteractions();action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();assert(action&&action->AsSize());ed::End();endFrame();
    io.MouseDown[0]=false;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("resize-release");ed::ProcessInteractions();ed::End();endFrame();

    // Resize acquisition is specified in screen pixels. At 0.5x zoom a point
    // seven physical pixels inside the border must still deterministically own
    // SizeAction (the old canvas-space threshold missed this case).
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("resize-half-zoom");
    ed::SetCurrentView(ImVec2(810,480),0.5f);
    ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));
    ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));
    ed::BeginNode(ed::NodeId(&ids.resize));ed::Group(ImVec2(220,120));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::End(); endFrame();
    io.MousePos=ed::CanvasToScreen(ImVec2(920,480))+ImVec2(-7.0f,0.0f); io.MouseDown[0]=true;
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("resize-half-zoom");
    ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));
    ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));
    ed::BeginNode(ed::NodeId(&ids.resize));ed::Group(ImVec2(220,120));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::ProcessInteractions();
    action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(action&&action->AsSize());
    assert((ed::GetActiveResizeEdges(ed::NodeId(&ids.resize)) & 4) != 0);
    ed::End(); endFrame();
    io.MouseDown[0]=false; beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("resize-half-release"); ed::ProcessInteractions(); ed::End(); endFrame();
    ed::SetCurrentEditor(ctx); ed::SetCurrentView(ImVec2(600,400),1.0f);

    // Nested resize priority: if an inner node and its enclosing group expose
    // the same right edge, the higher-Z/smaller inner node owns the resize.
    io.MousePos=ed::CanvasToScreen(ImVec2(920,480)); io.MouseDown[0]=true;
    beginFrame(); ed::SetCurrentEditor(ctx); ed::Begin("nested-resize");
    ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));
    ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));
    ed::SetNodeZPosition(ed::NodeId(&ids.resize),0.0f);
    ed::BeginNode(ed::NodeId(&ids.resize));ed::Group(ImVec2(220,120));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&ids.resizeInner),ImVec2(760,440));
    ed::SetNodeSize(ed::NodeId(&ids.resizeInner),ImVec2(160,80));
    ed::SetNodeZPosition(ed::NodeId(&ids.resizeInner),1.0f);
    ed::BeginNode(ed::NodeId(&ids.resizeInner));ed::Group(ImVec2(160,80));ImGui::Dummy(ImVec2(70,25));ed::EndNode();
    ed::ProcessInteractions();
    action=reinterpret_cast<ed::Detail::EditorContext*>(ctx)->GetCurrentAction();
    assert(action&&action->AsSize()&&action->AsSize()->m_SizedNode);
    assert(action->AsSize()->m_SizedNode->m_ID==ed::NodeId(&ids.resizeInner));
    ed::End();endFrame();
    io.MouseDown[0]=false;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("nested-resize");ed::ProcessInteractions();ed::End();endFrame();

    // An interaction-only resize proxy remains completely absent from ordinary
    // node hover/selection while its border still exposes resize hit-testing.
    io.MousePos=ed::CanvasToScreen(ImVec2(810,480));
    beginFrame();
    ed::SetCurrentEditor(ctx);ed::Begin("invisible-resize");
    ed::SetNodePosition(ed::NodeId(&ids.resize),ImVec2(700,420));
    ed::SetNodeSize(ed::NodeId(&ids.resize),ImVec2(220,120));
    ed::SetNodeInvisible(ed::NodeId(&ids.resize),true);
    ed::BeginNode(ed::NodeId(&ids.resize));ed::Group(ImVec2(220,120));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::ProcessInteractions();
    assert(ed::GetHoveredNode()!=ed::NodeId(&ids.resize));
    ed::End();endFrame();

    // Right-button drag pans the canvas; a plain right click remains available
    // for context menus. Compare the canvas coordinate below a fixed screen
    // point before/after the drag.
    io.MouseDown[ImGuiMouseButton_Right]=false; io.MousePos=ImVec2(600,400);
    const ImVec2 panBefore=ed::ScreenToCanvas(ImVec2(600,400));
    io.MouseDown[ImGuiMouseButton_Right]=true;
    beginFrame();drawPair(ctx,ids);endFrame();
    io.MousePos=ImVec2(650,430);
    beginFrame();drawPair(ctx,ids);endFrame();
    const ImVec2 panAfter=ed::ScreenToCanvas(ImVec2(600,400));
    assert(panAfter.x < panBefore.x-1.0f && panAfter.y < panBefore.y-1.0f);
    io.MouseDown[ImGuiMouseButton_Right]=false;
    beginFrame();drawPair(ctx,ids);endFrame();

    // Wheel zoom is anchored at the mouse and does not mutate model size.
    const float z0=ed::GetCurrentZoom();io.MousePos=ImVec2(600,400);
    beginFrame();io.MouseWheel=1.0f;ed::SetCurrentEditor(ctx);ed::Begin("zoom");ed::ProcessInteractions();ed::End();const float z1=ed::GetCurrentZoom();endFrame();
    assert(z1>z0);
    assert(z1<z0*1.14f); // transition is intentionally interpolated, not a jump

    // Backend lifecycle regression: deleting a node must remove every raw
    // bookkeeping pointer (ordered Z list, object wrapper, attached pins and
    // links).  The following frame must be able to enumerate/render normally.
    int doomedNode=0, survivorNode=0, doomedPin=0, survivorPin=0, doomedLink=0;
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("delete-backend");
    ed::SetNodePosition(ed::NodeId(&doomedNode),ImVec2(80,80));
    ed::BeginNode(ed::NodeId(&doomedNode));ed::BeginPin(ed::PinId(&doomedPin),ed::PinKind::Output);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::SetNodePosition(ed::NodeId(&survivorNode),ImVec2(360,80));
    ed::BeginNode(ed::NodeId(&survivorNode));ed::BeginPin(ed::PinId(&survivorPin),ed::PinKind::Input);ImGui::Dummy(ImVec2(18,18));ed::EndPin();ed::EndNode();
    ed::Link(ed::LinkId(&doomedLink),ed::PinId(&doomedPin),ed::PinId(&survivorPin),ImVec4(1,1,1,1),1.5f);
    ed::End();endFrame();
    ed::SetCurrentEditor(ctx);ed::SelectNode(ed::NodeId(&doomedNode));
    assert(ed::DeleteNode(ed::NodeId(&doomedNode)));
    assert(!ed::IsNodeSelected(ed::NodeId(&doomedNode)));
    ed::PinId deletedA{},deletedB{};assert(!ed::GetLinkPins(ed::LinkId(&doomedLink),&deletedA,&deletedB));
    ed::NodeId liveIds[8]{};const int liveCount=ed::GetOrderedNodeIds(liveIds,8);
    for(int i=0;i<liveCount;++i) assert(liveIds[i]!=ed::NodeId(&doomedNode));
    beginFrame();ed::SetCurrentEditor(ctx);ed::Begin("delete-backend");
    ed::SetNodePosition(ed::NodeId(&survivorNode),ImVec2(360,80));
    ed::BeginNode(ed::NodeId(&survivorNode));ImGui::Dummy(ImVec2(80,30));ed::EndNode();
    ed::ProcessInteractions();ed::End();endFrame();


    // Group backgrounds, normal node bodies and their pin glyphs must share a
    // painter-order channel. In the former backend a group background always
    // ended up in channel 1, so its red body stayed behind the blue ordinary
    // node even when the group was submitted LAST (and visually above).
    int zGroup=0, zNormal=0;
    const ImU32 red=IM_COL32(255,0,0,255), blue=IM_COL32(0,0,255,255);
    for(bool groupLast : {false,true}) {
        io.MousePos=ImVec2(0,0);
        beginFrame();
        ed::SetCurrentEditor(ctx);
        ed::Begin("group-node-layer-order");
        ImDrawList* drawList=ImGui::GetWindowDrawList();
        auto group = [&]() {
            ed::PushStyleColor(ed::StyleColor_GroupBg, ImVec4(1,0,0,1));
            ed::SetNodePosition(ed::NodeId(&zGroup), ImVec2(180,120));
            ed::SetGroupSize(ed::NodeId(&zGroup), ImVec2(300,180));
            ed::BeginNode(ed::NodeId(&zGroup));
            ed::Group(ImVec2(300,180));
            ImGui::Dummy(ImVec2(50,20));
            ed::EndNode();
            ed::PopStyleColor();
        };
        auto normal = [&]() {
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0,0,1,1));
            ed::SetNodePosition(ed::NodeId(&zNormal), ImVec2(220,140));
            ed::SetNodeSize(ed::NodeId(&zNormal), ImVec2(130,90));
            ed::BeginNode(ed::NodeId(&zNormal));
            ImGui::Dummy(ImVec2(80,40));
            ed::EndNode();
            ed::PopStyleColor();
        };
        if(groupLast) {normal();group();} else {group();normal();}
        ed::End();
        // After channel merge, compare the actual indexed draw order of the
        // uniquely coloured backgrounds, not just the backend Z metadata.
        int lastRed=-1, lastBlue=-1;
        for(int i=0;i<drawList->IdxBuffer.Size;++i) {
            const ImU32 color=drawList->VtxBuffer[drawList->IdxBuffer[i]].col;
            if(color==red) lastRed=i;
            if(color==blue) lastBlue=i;
        }
        assert(lastRed>=0 && lastBlue>=0);
        assert((lastRed>lastBlue)==groupLast);
        endFrame();
    }

    ed::SetCurrentEditor(nullptr);ed::DestroyEditor(ctx);ImGui::DestroyContext();return 0;
}

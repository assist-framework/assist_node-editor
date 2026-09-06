#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <unordered_set>

namespace assist::visual {

namespace {
thread_local std::unordered_set<std::uintptr_t> drawnNodeIds;
thread_local std::unordered_set<std::uintptr_t> drawnPinIds;
thread_local std::unordered_set<std::uintptr_t> drawnLinkIds;

template<class Id>
bool registerDrawId(std::unordered_set<std::uintptr_t>& ids, Id id,
                    const char*, const char*) {
    return ids.insert(id.Get()).second;
}
}
void NodeEditor::beginDrawFrame() {
    drawnNodeIds.clear();
    drawnPinIds.clear();
    drawnLinkIds.clear();
}

bool NodeEditor::registerNodeId(ed::NodeId id, const char* origin) {
    return registerDrawId(drawnNodeIds, id, "NodeId", origin);
}

bool NodeEditor::registerPinId(ed::PinId id, const char* origin) {
    return registerDrawId(drawnPinIds, id, "PinId", origin);
}

bool NodeEditor::registerLinkId(ed::LinkId id, const char* origin) {
    return registerDrawId(drawnLinkIds, id, "LinkId", origin);
}

}

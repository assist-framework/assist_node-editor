#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

bool SocketDataOut::canConnect(BaseSocket * p) { return false; }
void SocketDataOut::connect(BaseSocket * p) {}
void SocketDataOut::disconnect(BaseSocket * p) {}
void SocketDataOut::get_links(std::vector<LinkGui*> & links) {}

bool SocketSignalOut::canConnect(BaseSocket * p) { return false; }
void SocketSignalOut::connect(BaseSocket * p) {}
void SocketSignalOut::disconnect(BaseSocket * p) {}
void SocketSignalOut::get_links(std::vector<LinkGui*> & links) {}

bool SocketList::canConnect(BaseSocket * p) { return false; }
void SocketList::connect(BaseSocket * p) {}
void SocketList::disconnect(BaseSocket * p) {}
void SocketList::get_links(std::vector<LinkGui*> & links) {}

bool SocketLinkInOut_In::canConnect(BaseSocket * p) { return false; }
void SocketLinkInOut_In::connect(BaseSocket * p) {}
void SocketLinkInOut_In::disconnect(BaseSocket * p) {}
void SocketLinkInOut_In::get_links(std::vector<LinkGui*> & links) {}

bool SocketLinkInOut_Out::canConnect(BaseSocket * p) { return false; }
void SocketLinkInOut_Out::connect(BaseSocket * p) {}
void SocketLinkInOut_Out::disconnect(BaseSocket * p) {}
void SocketLinkInOut_Out::get_links(std::vector<LinkGui*> & links) {}

bool SocketDataNode_In::canConnect(BaseSocket * p) { return false; }
void SocketDataNode_In::connect(BaseSocket * p) {}
void SocketDataNode_In::disconnect(BaseSocket * p) {}
void SocketDataNode_In::get_links(std::vector<LinkGui*> & links) {}

bool SocketDataNode_Out::canConnect(BaseSocket * p) { return false; }
void SocketDataNode_Out::connect(BaseSocket * p) {}
void SocketDataNode_Out::disconnect(BaseSocket * p) {}
void SocketDataNode_Out::get_links(std::vector<LinkGui*> & links) {}

bool SocketDataLinkIn::canConnect(BaseSocket * p) { return false; }
void SocketDataLinkIn::connect(BaseSocket * p) {}
void SocketDataLinkIn::disconnect(BaseSocket * p) {}
void SocketDataLinkIn::get_links(std::vector<LinkGui*> & links) {}

bool SocketDataLinkOut::canConnect(BaseSocket * p) { return false; }
void SocketDataLinkOut::connect(BaseSocket * p) {}
void SocketDataLinkOut::disconnect(BaseSocket * p) {}
void SocketDataLinkOut::get_links(std::vector<LinkGui*> & links) {}

bool SocketTaskInSig::canConnect(BaseSocket * p) { return false; }
void SocketTaskInSig::connect(BaseSocket * p) {}
void SocketTaskInSig::disconnect(BaseSocket * p) {}
void SocketTaskInSig::get_links(std::vector<LinkGui*> & links) {}

bool SocketGroup_In::canConnect(BaseSocket * p) { return false; }
void SocketGroup_In::connect(BaseSocket * p) {}
void SocketGroup_In::disconnect(BaseSocket * p) {}
void SocketGroup_In::get_links(std::vector<LinkGui*> & links) {}

bool SocketGroup_Out::canConnect(BaseSocket * p) { return false; }
void SocketGroup_Out::connect(BaseSocket * p) {}
void SocketGroup_Out::disconnect(BaseSocket * p) {}
void SocketGroup_Out::get_links(std::vector<LinkGui*> & links) {}

}


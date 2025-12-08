#include "BaseNodeGui.h"

#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void BaseNodeGui::reset_visibility() {
    std::vector<BaseSocket*> sockets;
    gather_sockets(sockets);
    for(BaseSocket* socket : sockets) {
        socket->get_pin()->is_forced_visible = false;
    }
}

} // assist::visual
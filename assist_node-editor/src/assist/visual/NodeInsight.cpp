#include <assist/visual/NodeInsight.h>
#include <assist/visual/NodeView.h>
#include <assist/core/model/internaldata/InternalDataHelp.h>

namespace assist::visual {



NodeInsight::NodeInsight() {}

void NodeInsight::draw(NodeView *) {
    if (ed::GetHoveredPin()) {
        GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();
        pin->showInsight(m_beginHooverTime,m_hoover);
    } else {
        NodeActionGui * actiongui = ed::GetHoveredNode().AsPointer<NodeActionGui>();
        if (!actiongui) return;
        BaseNodeGui * object = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!object) return;

        object->showInsight(m_beginHooverTime,m_hoover);
    }
}

}

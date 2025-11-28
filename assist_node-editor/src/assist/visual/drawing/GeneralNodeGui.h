#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class GeneralNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GeneralNodeGui> SPtr;
    typedef std::weak_ptr<GeneralNodeGui> WPtr;

    GeneralNodeGui(core::BaseNode * node)
    : m_node(node)
    , m_resize(this) {}

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode * > & /*parentMap*/) override {}

    core::BaseNode * getNode() { return m_node; }

    std::string getInternalDataName() { return std::string("GeneralNodeGui"); }

    void draw_resize(NodeView * fw);

    void renderWidget(int , NodeView * ) override;

    float drawGroupedPins(NodeView * fw, double sz_x) override {
#ifdef NOINPUT
        auto connectable_node = m_node;
        if (!connectable_node) return 0.0;

        m_external_pins.clear_pins();
        for (auto c = connectable_node->getConnectableIterator();! c->end();c->next()) {
            auto gui_pin = c->get()->internalData().get<NodePinGui>();
            if (! gui_pin) continue;

            if (gui_pin->getInputLinks().size()) m_external_pins.addPinInput(gui_pin.get());
            if (gui_pin->getOutputLinks().size()) m_external_pins.addPinOut(gui_pin.get());
        }

        return m_external_pins.draw(fw,connectable_node->getName(),sz_x);
#endif
        return 0;
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

private:
    core::BaseNode * m_node;
    ResizeAreaGui<GeneralNodeGui> m_resize;
    GroupNodePinGui m_external_pins;
    std::set<core::BaseConnectable*> m_export;

protected:
    void showNodeInsights(core::BaseNode * task);

    Vec4f getColor(NodeView * fw);
};

}


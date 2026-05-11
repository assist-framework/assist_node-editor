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

    static NodeEditor * & getContext() {
        static NodeEditor * editor = NULL;
        if (editor == NULL) {
            editor = new NodeEditor();
            update_layout(core::Context::getRootContext());
            core::Context::getRootContext()->internalData().set<NodeEditor>(editor); //place in internal_data ==> callback for load
        }
        return editor;
    }

    virtual ~NodeEditor() {
        getContext() = NULL;
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(core::BaseNode * node) {
        if (node == NULL) return NULL;


        BaseNodeGui * nodegui = node->internalData().get<BaseNodeGui>();
        if (nodegui) return dynamic_cast<T*>(nodegui);

        auto gui = NodeGuiFactory::invoke(node);
        if (!gui) return NULL;

        node->internalData().set<BaseNodeGui>(gui);

        return dynamic_cast<T*>(gui);
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(std::shared_ptr<core::BaseNode> node) {
        return toGui<T>(node.get());
    }

    template<class T = NodePinGui>
    static inline T * toPinGui(core::InternalDataOwner * n) {
        if (n == NULL) return NULL;

        NodePinGui * pingui = n->internalData().get<NodePinGui>();
        if (pingui) return dynamic_cast<T*>(pingui);

        auto pin = PinFactory::invoke(n);
        if (! pin) return NULL;

        n->internalData().set<NodePinGui>(pin);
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

    static double drawPins(NodeView* fw,Iterable<NodePinGui> pins,float width);

    static void update_layout(core::ContainerContext * ctx,int iterations = 8);

    static void drawDebug(core::ContainerContext* ctx);

private:
    std::map<std::string,Vec4f> m_tag_color;
    std::unordered_set<LinkGui * > m_links;
};

}

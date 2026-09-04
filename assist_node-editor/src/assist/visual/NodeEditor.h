#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/UpdateLayout.h>
#include <assist/visual/EditorFrameGraph.h>

namespace assist::visual {

class ContextNodeGui;

class NodeEditor : public core::InternalData {
    friend class NodeView;
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static void setActiveFrameGraph(EditorFrameGraph* graph);
    static EditorFrameGraph* getActiveFrameGraph();
    static void setActiveProjection(GraphProjection projection);
    static GraphProjection getActiveProjection();
    static BaseNodeGui* findResolvedGui(core::BaseNode* node);
    static NodePinGui* findResolvedPin(core::InternalDataOwner* owner);
    static FrameNode* findResolvedNode(core::BaseNode* node);
    static bool accepts(NodePinGui* pin);

    /// Guards the actual IDs submitted to imgui-node-editor during one canvas
    /// frame.  The frame graph deduplicates model objects, but two different
    /// GUI objects can still expose the same numeric editor ID.
    static void beginDrawFrame();
    static bool registerNodeId(ed::NodeId id, const char* origin);
    static bool registerPinId(ed::PinId id, const char* origin);
    static bool registerLinkId(ed::LinkId id, const char* origin);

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

        if (BaseNodeGui* resolved = findResolvedGui(node))
            return dynamic_cast<T*>(resolved);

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

        if (NodePinGui* resolved = findResolvedPin(n))
            return dynamic_cast<T*>(resolved);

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

    static double drawPins(BaseNodeViewer *fw, Iterable<NodePinGui> pins, float width);

    static void update_layout(core::ContainerContext * ctx,int iterations = 8) { UpdateLayout::update_layout(ctx,iterations); }

private:
    std::map<std::string,Vec4f> m_tag_color;
    std::unordered_set<LinkGui * > m_links;
};

}

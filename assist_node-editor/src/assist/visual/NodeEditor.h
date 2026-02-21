#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class NodeEditor : public core::InternalData {
    friend class NodeView;
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static NodeEditor::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
    }

    static inline BaseNodeGui * toGui(core::BaseNode * node) {
        if (node == NULL) return NULL;

        BaseNodeGui::SPtr nodegui = node->internalData().get<BaseNodeGui>();
        if (nodegui) return nodegui.get();

        auto gui = NodeGuiFactory::invoke(node);
        if (!gui) return NULL;

        node->internalData().set<BaseNodeGui>(std::shared_ptr<BaseNodeGui>(gui));
        return gui;
    }

//    template<typename Cast_t = NodePinGui>
//    static std::shared_ptr<Cast_t> toGui(core::InternalDataOwner * n) {
//        if(!n)
//            return nullptr;

//        return std::dynamic_pointer_cast<Cast_t>(PinFactory::invoke(n));
//    }

    template<class T = NodePinGui>
    static inline T * toPinGui(core::InternalDataOwner * n) {
        if (n == NULL) return NULL;

        NodePinGui::SPtr pingui = n->internalData().get<NodePinGui>();
        if (pingui) return dynamic_cast<T*>(pingui.get());

        auto pin = PinFactory::invoke(n);
        if (! pin) return NULL;

        n->internalData().set<NodePinGui>(std::shared_ptr<NodePinGui>(pin));
        return dynamic_cast<T*>(pin);
    }

    static GroupNodeGui::SPtr createGroup() {
        GroupNodeGui::SPtr group(new GroupNodeGui());
        getContext()->m_groups.insert(group);
        return group;
    }

    const std::map<std::string,Vec4f> & getTagColors() { return m_tag_color; }

    void clearTagColors(const std::string & tag) { m_tag_color.erase(tag); }

    void setTagColors(const std::string & tag,const Vec4f c) { m_tag_color[tag] = c; }

    const std::set<GroupNodeGui::SPtr> & getGroups() { return m_groups; }

    GroupNodeGui * getGroup(size_t id) {
        for (auto it=m_groups.cbegin();it!=m_groups.cend();it++) {
            if ((*it)->getGroupId() == id) return (*it).get();
        }
        return NULL;
    }

    GroupNodeGui * getGroup(BaseNodeGui * gui) {
        for (auto it=m_groups.cbegin();it!=m_groups.cend();it++) {
            if ((*it)->hasChild(gui)) return (*it).get();
        }
        return NULL;
    }

    void deleteGroup(GroupNodeGui * g) {
        for (auto it=m_groups.begin();it!=m_groups.end();it++) {
            if ((*it).get() == g) {
                m_groups.erase(it);
                return;
            }
        }
    }

    void clear() {
        m_groups.clear();
        m_tag_color.clear();
    }

    const std::vector<LinkGui * > & getLinks() { return m_links; }

private:
    std::set<GroupNodeGui::SPtr> m_groups;
    std::map<std::string,Vec4f> m_tag_color;
    std::vector<LinkGui * > m_links;
};

}

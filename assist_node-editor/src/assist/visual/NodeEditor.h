#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/PinFactory.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class NodeEditor : public core::InternalData {
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static NodeEditor::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
    }

    static BaseNodeGui * toGui(core::BaseNode * n) {
        auto node = n;
        if (node == NULL) return NULL;

        BaseNodeGui::SPtr nodegui = node->internalData().get<BaseNodeGui>();
        if (! nodegui) return NodeGuiFactory::invoke(node);
        else return nodegui.get();
    }

    static NodePinGui::SPtr toGui(core::InternalDataOwner * n) {
        if(!n)
            return nullptr;

        NodePinGui::SPtr pin = n->internalData().get<NodePinGui>();
        if(!pin) {
            pin = PinFactory::create(n);
            if(!pin) { // not registered in factory
                return nullptr;
            }
            
            n->internalData().set<NodePinGui>(pin);
            return n->internalData().get<NodePinGui>();
        }

        return pin;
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

private:
    std::set<GroupNodeGui::SPtr> m_groups;
    std::map<std::string,Vec4f> m_tag_color;

};

}

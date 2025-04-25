#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::visual {

class NodeEditor : public core::InternalData, public core::CreationNotifyer {
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static NodeEditor::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
    }

    bool isGrouped(const std::string & cid, ed::NodeId id) {
        for (auto it=m_groups.cbegin();it!=m_groups.cend();it++) {
            if ((*it)->isGrouped(cid,id)) return true;
        }
        return false;
    }

    void update() {
        m_models.clear();

        for(auto it = core::Context::getRootContext()->getNodes().cbegin(); it!=core::Context::getRootContext()->getNodes().cend(); ++it) {
            auto model = *it;

            //Shouldn't we try to draw tasks as well ?
            BaseNodeGui::SPtr nodegui = model->internalData().get<BaseNodeGui>();
            if (! nodegui) {
                if ((nodegui = NodeGuiFactory::getFactory()->create(model))) {
                    model->internalData().set<BaseNodeGui>(nodegui);
                    componentCreated(nodegui.get(),typeid(*nodegui.get()));
                }
            }

            if (nodegui)
                m_models.push_back(nodegui);
        }
    }


    static GroupNodeGui::SPtr createGroup() {
        GroupNodeGui::SPtr group(new GroupNodeGui());
        getContext()->m_groups.insert(group);
        return group;
    }

    const std::map<std::string,Vec4f> & getTagColors() { return m_tag_color; }

    void clearTagColors(const std::string & tag) { m_tag_color.erase(tag); }

    void setTagColors(const std::string & tag,const Vec4f c) { m_tag_color[tag] = c; }

    const std::vector<BaseNodeGui::WPtr>& getNodes() { return m_models; }

    const std::set<GroupNodeGui::SPtr> & getGroups() { return m_groups; }

    const void deleteGroup(GroupNodeGui * g) {

    }

    void clear() {
        m_models.clear();
        m_groups.clear();
        m_tag_color.clear();
    }

private:
    std::vector<BaseNodeGui::WPtr> m_models;
    std::set<GroupNodeGui::SPtr> m_groups;
    std::map<std::string,Vec4f> m_tag_color;

};

}

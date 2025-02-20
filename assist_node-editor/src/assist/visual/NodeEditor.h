#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class NodeEditor : public core::InternalDataContainer::InternalData {
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static NodeEditor::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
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
                }
            }

            if (nodegui)
                m_models.push_back(nodegui);
        }
    }

    void loadTagColor(core::helper::TreeElement::SPtr c) {
        for (auto it=c->childs().cbegin();it!=c->childs().cend();it++) {
            core::helper::TreeElement::SPtr e = *it;

            if (e->Value() == std::string("Tag")) {
                std::string tag;
                Vec4f color;

                e->getAttribute("tag",tag);
                e->getAttribute("color",color);

                m_tag_color[tag] = color;
            }
        }
    }

    core::BaseNode::SPtr findNode(core::helper::TreeElement::SPtr c) {
        if (! c->Attribute("id")) return NULL;
        size_t id;
        c->getAttribute("id",id);
        return core::Context::getRootContext()->getNode(id).lock();
    }

    void loadNode(core::helper::TreeElement::SPtr c) {
        core::BaseNode::SPtr n = findNode(c);
        if (n==NULL) {
            std::cerr << "Cannot read object type " << c->Value() << std::endl;
            return;
        }

        auto node_gui = NodeGuiFactory::create(n);

        if (node_gui) {
            node_gui->loadFromXml(c);
        }

        // if (auto node = std::dynamic_pointer_cast<core::BaseDataNode>(n)) {
        //     auto gui = node->internalData().get_or_create<BaseNodeGui,DataNodeGui>(node);
        // } else if (auto node = std::dynamic_pointer_cast<core::TaskNode>(n)) {
        //     auto gui = node->internalData().get_or_create<BaseNodeGui,NodeTaskGui>(node);
        //     gui->loadFromXml(c);
        // } else if (auto node = std::dynamic_pointer_cast<core::GroupNode>(n)) {
        //     auto gui = node->internalData().get_or_create<BaseNodeGui,GroupNodeGui>(node);
        //     gui->loadFromXml(c);
        // }
//        BaseNodeGui::createAndloadXml(node,c);
//        n->internalData().get_or_create<BaseNodeGui>loadFromXml(c);

//            n->internalData().setXmlElements(e);

//            //Load params
//            std::vector<core::helper::TreeElement::SPtr> toRemove;
//            for (auto itp=e->childs().cbegin();itp!=e->childs().cend();itp++) {
//                if ((*itp)->Value()=="Params") {
//                    std::string name;
//                    (*itp)->getAttribute("name",name);

//                    auto p = n->getParam(name).lock();
//                    if (p) p->internalData().loadFromXml(*itp);

//                    toRemove.push_back(*itp);
//                }
//            }

//            for (unsigned i=0;i<toRemove.size();i++) {
//                e->removeChild(toRemove[i]);
//            }
//        }
//    } else if (e->Value() == std::string("Group")) {
//        auto n = core::Context::getRootContext()->getGroup(id);
//        if (n!=NULL) n->internalData().setXmlElements(e);
//    } else {
//
//    }
    }

    void loadFromXml(core::helper::TreeElement::SPtr c) {
        for (auto it=c->childs().cbegin();it!=c->childs().cend();it++) {
            if (c->Value() == "TagColor") loadTagColor(c);
        }

        for (auto it=c->childs().cbegin();it!=c->childs().cend();it++) {
            core::helper::TreeElement::SPtr e = *it;
            size_t id;
            e->getAttribute("id",id);

            if (e->Value() == std::string("TagColor"))  continue;


#ifdef ASSIST_COMPATIBILITY
            if (e->Value() == std::string("Node")) {
                size_t id;
                e->getAttribute("id",id);

                for (unsigned i=0;i<e->childs().size();i++) {
                    if (e->childs()[i]->Value() == "NodeTaskGui") {
                        std::cerr << "Warning you are using an old formal for your scene save/reload" << std::endl;
                        e->childs()[i]->setAttribute("id",id);
                        loadNode(e->childs()[i]);
//                        return;
                    } else if (e->childs()[i]->Value() == "DataNodeGui") {
                        std::cerr << "Warning you are using an old formal for your scene save/reload" << std::endl;
                        e->childs()[i]->setAttribute("id",id);
                        loadNode(e->childs()[i]);
//                        return;
                    } else if (e->childs()[i]->Value() == "Group") {
                        std::cerr << "Warning you are using an old formal for your scene save/reload" << std::endl;
                        e->childs()[i]->setAttribute("id",id);
                        loadNode(e->childs()[i]);
//                        return;
                    }
                }
            }
#endif
            loadNode(e);
        }
    }

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) {
        core::helper::TreeElement::SPtr context = core::helper::TreeElement::create(getClassName());
//        ctx->internalData().saveToXml(root);
//        node->insertEndChild(root);

//        core::helper::TreeElement::SPtr context = core::helper::TreeElement::create("Context");

        core::helper::TreeElement::SPtr tagColor = core::helper::TreeElement::create("TagColor");
        for (auto it=m_tag_color.cbegin();it!=m_tag_color.cend();it++) {
            core::helper::TreeElement::SPtr t = core::helper::TreeElement::create("Tag");
            t->setAttribute("tag",it->first);
            t->setAttribute("color",it->second);
            tagColor->insertEndChild(t);
        }
        if (!tagColor->childs().empty())
            context->insertEndChild(tagColor);

        auto ctx = core::Context::getRootContext();
        //First we export datas
        for (auto it=ctx->getNodes().cbegin();it!=ctx->getNodes().cend();it++)
        {
            auto gui = (*it)->internalData().get<BaseNodeGui>();
            if (gui == NULL) continue;


            core::helper::TreeElement::SPtr _elem;
            if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
                _elem = core::helper::TreeElement::create("DataNode");
                _elem->setAttribute("className", (*it)->getClassName());
            } else {
                _elem = core::helper::TreeElement::create((*it)->getClassName());
            }

            if (!(*it)->getTemplateName().empty()) _elem->setAttribute("template", (*it)->getTemplateName());
            _elem->setAttribute("id", (*it)->getId());
            _elem->setAttribute("name", (*it)->getName());

            gui->saveToXml(_elem);

            context->insertEndChild(_elem);
        }

//        for (auto it=ctx->getGroups().cbegin();it!=ctx->getGroups().cend();it++)
//        {
//            core::helper::TreeElement::SPtr _elem = core::helper::TreeElement::create("Group");
//            _elem->setAttribute("id", (*it)->getId());
//            saveNodeInternalData((*it)->internalData() ,context,_elem);
//        }

        currXmlElem->insertEndChild(context);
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

private:
    std::vector<BaseNodeGui::WPtr> m_models;
    std::set<GroupNodeGui::SPtr> m_groups;
    std::map<std::string,Vec4f> m_tag_color;

};

}

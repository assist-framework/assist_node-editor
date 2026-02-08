#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/NodeEditor.h>

namespace assist::xml {

namespace XML_NodeEditor {

    void loadTagColor(visual::NodeEditor * ed, TreeElement * c) {
        std::string tag;
        Vec4f color;

        c->getAttribute("tag",tag);
        c->getAttribute("color",color);

        ed->setTagColors(tag,color);
    }

    void loadNode(visual::NodeEditor * /*ed*/, TreeElement * c) {
        if (! c->Attribute("name")) {
            std::cerr << "Cannot load " << c->Value() << " without name" << std::endl;
            return;
        }

        auto node = assist::core::Context::getRootContext()->getNode(c->Attribute("name")->get());
        if (node == NULL) {
            std::cerr << "Cannot find node with name " << c->Attribute("name") << std::endl;
            return;
        }

        auto gui = visual::NodeEditor::toGui((node).get());
        // node->internalData().get<visual::BaseNodeGui>();

        //if the node-component is not yet created, we save the XML data
        //Indeed we don't know yet which class to create since we don't have any Factory to create the type
        //As soon as the component is created we load the data from the callback
        if (gui == NULL) {
            std::cerr << "CANNOT CREATE GUI fopr node " << node->getName() << std::endl;
            return;
        }
            // node->internalData().addNotifyer(XmlLoadingNodeGuiCallback::create(c));
        // else
        xml::XMLLoadFactory::invoke(gui,c);
    }

    void loadGroup(visual::NodeEditor * ed, TreeElement * c) {
        visual::GroupNodeGui::SPtr group = ed->createGroup();
        xml::XMLLoadFactory::invoke(group,c);
    }


    //    core::BaseNode::SPtr findNode(TreeElement * c) {
    //        if (! c->Attribute("name")) return NULL;
    //        std::string id(c->Attribute("name"));
    //        return core::Context::getRootContext()->getNode(id).lock();
    //    }

    //    void loadNode(TreeElement * c) {
    //        core::BaseNode::SPtr n = findNode(c);
    //        if (n==NULL) {
    //            std::cerr << "Cannot read object type " << c->Value() << std::endl;
    //            return;
    //        }

    //        auto node_gui = NodeGuiFactory::create(n);

    //        if (node_gui) node_gui->loadFromXml(c);


    ////        BaseNodeGui::createAndloadXml(node,c);
    ////        n->internalData().get_or_create<BaseNodeGui>loadFromXml(c);

    ////            n->internalData().setXmlElements(e);

    ////            //Load params
    ////            std::vector<TreeElement *> toRemove;
    ////            for (auto itp=e->childs().cbegin();itp!=e->childs().cend();itp++) {
    ////                if ((*itp)->Value()=="Params") {
    ////                    std::string name;
    ////                    (*itp)->getAttribute("name",name);

    ////                    auto p = n->getParam(name).lock();
    ////                    if (p) p->internalData().loadFromXml(*itp);

    ////                    toRemove.push_back(*itp);
    ////                }
    ////            }

    ////            for (unsigned i=0;i<toRemove.size();i++) {
    ////                e->removeChild(toRemove[i]);
    ////            }
    ////        }
    ////    } else if (e->Value() == std::string("Group")) {
    ////        auto n = core::Context::getRootContext()->getGroup(id);
    ////        if (n!=NULL) n->internalData().setXmlElements(e);
    ////    } else {
    ////
    ////    }
    // }

    bool load(visual::NodeEditor * ed, TreeElement * c) {
        ed->clear();
        for (auto it=c->childs().cbegin();it!=c->childs().cend();it++) {
            if ((*it)->Value() == "Tag") loadTagColor(ed,(*it));
            else if ((*it)->Value() == "Group") loadGroup(ed,(*it));
            else if ((*it)->Value() == "Node") loadNode(ed,(*it));
            else std::cerr << (*it)->Value() << " not valid in loading NodeEditor" << std::endl;
        }

        return true;
    }

    bool save(visual::NodeEditor * ed, TreeElement * currXmlElem) {
        for (auto itd=ed->getParams().cbegin();itd!=ed->getParams().cend();itd++) {
            auto d = (*itd);
            currXmlElem->setAttribute(d->getName(), d->getValueString());
        }

        for (auto it=ed->getTagColors().cbegin();it!=ed->getTagColors().cend();it++) {
            TreeElement * t = currXmlElem->createChild("Tag");
            t->setAttribute("tag",it->first);
            t->setAttribute("color",it->second);
        }

        auto ctx = core::Context::getRootContext();
        for (auto it=ctx->getNodes().cbegin();it!=ctx->getNodes().cend();it++) {
            auto gui = (*it)->internalData().get<visual::BaseNodeGui>();
            if (gui == NULL) continue;

            TreeElement * _elem = currXmlElem->createChild("Node");
            // TreeElement * _elem = TreeElement::create(gui->getClassName());

            _elem->setAttribute("name",(*it)->getName());
            xml::XMLSaveFactory::invoke(gui,_elem);
        }


        for (auto it=visual::NodeEditor::getContext()->getGroups().cbegin();it!=visual::NodeEditor::getContext()->getGroups().cend();it++) {
            auto group = (*it);
            TreeElement * _elem = currXmlElem->createChild("Group");
            // TreeElement * _elem = TreeElement::create((*it)->getClassName());
            // _elem->setAttribute("id", (*it)->getId());
            xml::XMLSaveFactory::invoke(group,_elem);
        }

        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::NodeEditor>(&load);
        XMLSaveFactory::add<visual::NodeEditor>(&save);

    }

}
}

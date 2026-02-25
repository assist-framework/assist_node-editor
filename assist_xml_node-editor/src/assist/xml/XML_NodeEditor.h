#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/NodeEditor.h>

namespace assist::xml {

namespace XML_NodeEditor {

    void loadTagColor(visual::NodeEditor * ed, TreeElement * c) {
        std::string tag;
        Vec4f color;

        c->readAttribute("tag",tag);
        c->readAttribute("color",color);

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

        auto gui = visual::NodeEditor::toGui(node);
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

    // void loadGroup(visual::NodeEditor * ed, TreeElement * c) {
    //     visual::GroupNodeGui::SPtr group = ed->createGroup();
    //     xml::XMLLoadFactory::invoke(group,c);
    // }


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

    bool load(visual::NodeEditor * ed, TreeElement * elmt) {
        ed->clear();
        for (auto c : elmt->childs()) {
            if (c->Value() == "Tag") loadTagColor(ed,c);
            // else if (c->Value() == "Group") loadGroup(ed,c);
            else if (c->Value() == "Node") loadNode(ed,c);
            else std::cerr << c->Value() << " not valid in loading NodeEditor" << std::endl;
        }

        elmt->bind(ed);
        return true;
    }

    bool save(visual::NodeEditor * ed, TreeElement * currXmlElem) {
        for (auto itd=ed->getParams().cbegin();itd!=ed->getParams().cend();itd++) {
            auto d = (*itd);
            currXmlElem->writeAttribute(d->getName(), d->getValueString());
        }

        for (auto it=ed->getTagColors().cbegin();it!=ed->getTagColors().cend();it++) {
            TreeElement * t = currXmlElem->addChild("Tag");
            t->writeAttribute("tag",it->first);
            t->writeAttribute("color",it->second);
        }

        auto ctx = core::Context::getRootContext();
        for (auto it=ctx->getNodes().cbegin();it!=ctx->getNodes().cend();it++) {
            auto gui = (*it)->internalData().get<visual::BaseNodeGui>();
            if (gui == NULL) continue;

            TreeElement * _elem = currXmlElem->addChild("Node");
            // TreeElement * _elem = TreeElement::create(gui->getClassName());

            _elem->writeAttribute("name",(*it)->getName());
            xml::XMLSaveFactory::invoke(gui,_elem);
        }


        // for (auto it=visual::NodeEditor::getContext()->getGroups().cbegin();it!=visual::NodeEditor::getContext()->getGroups().cend();it++) {
        //     auto group = (*it);
        //     TreeElement * _elem = currXmlElem->addChild("Group");
        //     // TreeElement * _elem = TreeElement::create((*it)->getClassName());
        //     // _elem->setAttribute("id", (*it)->getId());
        //     xml::XMLSaveFactory::invoke(group,_elem);
        // }

        currXmlElem->bind(ed);
        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::NodeEditor>(&load);
        XMLSaveFactory::add<visual::NodeEditor>(&save);

    }

}
}

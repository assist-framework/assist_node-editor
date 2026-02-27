#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/XML_BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::xml {

namespace XML_GroupNodeGui {

    bool save(visual::GroupNodeGui * gui, TreeElement * c) {
        XML_BaseNodeGui::save(gui,c);
        c->bind(gui);

        for (auto n : gui->getGroup()->getNodes()) {
            TreeElement * _elem = c->addChild(n->getClassName());
            auto ngui = visual::NodeEditor::toGui(n);
            xml::XMLSaveFactory::invoke(ngui,_elem);
        }

        return true;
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


       core::BaseNode::SPtr findNode(visual::GroupNodeGui * gui, TreeElement * c) {
            if (! c->Attribute("name")) return NULL;
            std::string name;
            c->readAttribute("name",name);

            for (auto n : gui->getGroup()->getNodes()) {
                if (n->getName() == name && n->getClassName() == c->Value())
                    return n;
            }
            return NULL;
       }

    bool load(visual::GroupNodeGui * gui, TreeElement * parent) {
        // size_t id=0;
        // if (auto attr = parent->Attribute("id")) {
            // parent->readAttribute("id",id);
            // gui->setId(id);
            // attr->bind(gui);
        // }

        XML_BaseNodeGui::load(gui,parent);
        parent->bind(gui);


        for (auto child : parent->childs()) {
            if (auto node_child = findNode(gui,child)) {
                xml::XMLSaveFactory::invoke(node_child,child);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::GroupNodeGui>(&load);
        XMLSaveFactory::add<visual::GroupNodeGui>(&save);
    }

}

}

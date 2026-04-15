#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/XML_BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::xml {

namespace XML_GroupNodeGui {

    bool save(visual::ContextNodeGui * gui, TreeElement * c) {
        XML_BaseNodeGui::save(gui,c);
        c->bind(gui);

        for (auto n : gui->getNodeContext()->getNodes()) {
            TreeElement * _elem = c->addChild(n->getClassName());
            _elem->writeAttribute("name",n->getName())->bind(n);
            auto ngui = visual::NodeEditor::toGui(n);
            xml::XMLSaveFactory::invoke(ngui,_elem);
        }

        return true;
    }

    core::BaseNode * findNode(visual::ContextNodeGui * gui, TreeElement * c) {
        if (auto attr = c->Attribute("name")) {
            for (auto n : gui->getNodeContext()->getNodes()) {
                if (n->getName() == attr->get()) {
                    attr->bind(n);
                    return n;
                }
            }
        }
        return NULL;
    }

    bool load(visual::ContextNodeGui * gui, TreeElement * parent) {
        XML_BaseNodeGui::load(gui,parent);
        parent->bind(gui);


        for (auto child : parent->childs()) {
            if (auto node_child = findNode(gui,child)) {                
                auto ngui = visual::NodeEditor::toGui(node_child);
                xml::XMLLoadFactory::invoke(ngui,child);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::ContextNodeGui>(&load);
        XMLSaveFactory::add<visual::ContextNodeGui>(&save);
    }

}

}

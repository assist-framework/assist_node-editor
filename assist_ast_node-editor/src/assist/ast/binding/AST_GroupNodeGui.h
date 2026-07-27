#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::ast {

namespace AST_GroupNodeGui {

    bool save(visual::ContextNodeGui * gui, AstElement * elmt) {
        auto c = elmt->as<AstInternalDataElement>();
        if (! c) return false;

        AST_BaseNodeGui::save(gui,c);
        c->bind(gui);

        for (auto n : gui->getNodeContext()->getNodes()) {
            auto _elem = AstInternalDataElement::create(n->getClassName());
            c->addChild(_elem);

            auto attr = AstAttribute::create("name");
            attr->setValue(n->getName());
            attr->bind(n);

            _elem->addAttribute(attr);

            auto ngui = visual::NodeEditor::toGui(n);
            AstSaveFactory::invoke(ngui,_elem.get());
        }

        return true;
    }

    core::BaseNode * findNode(visual::ContextNodeGui * gui, AstElement * elmt) {
        auto c = elmt->as<AstInternalDataElement>();
        if (! c) return NULL;

        auto attr = c->getAttribute("name");
        if (! attr || !attr->hasValue()) return NULL;

        for (auto n : gui->getNodeContext()->getNodes()) {
            if (n->getName() == attr->getValue()) {
                attr->bind(n);
                return n;
            }
        }

        return NULL;
    }

    bool load(visual::ContextNodeGui * gui, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (! parent) return false;

        AST_BaseNodeGui::load(gui,parent);
        parent->bind(gui);

        for (auto child : parent->getChilds()) {
            if (auto node_child = findNode(gui,child.get())) {
                auto ngui = visual::NodeEditor::toGui(node_child);
                AstLoadFactory::invoke(ngui,child.get());
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<visual::ContextNodeGui>(&load);
        AstSaveFactory::add<visual::ContextNodeGui>(&save);
    }

}

}

#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/visual/NodeEditor.h>

namespace assist::ast {

namespace AST_NodeEditor {

    void loadTagColor(visual::NodeEditor * ed, AstInternalDataElement * elmt) {
        auto c = elmt->as<AstInternalDataElement>();
        if (! c) return;

        std::string tag;
        Vec4f color;

        auto attr_tag = c->getAttribute("tag");
        if (attr_tag && attr_tag->hasValue()) attr_tag->readValue(tag);

        auto attr_color = c->getAttribute("color");
        if (attr_color && attr_color->hasValue()) attr_color->readValue(color);

        ed->setTagColors(tag,color);
    }

    void loadNode(visual::NodeEditor * /*ed*/, AstElement * elmt) {
        auto c = elmt->as<AstInternalDataElement>();
        if (! c) return;

        auto attr_name = c->getAttribute("name");
        if (! attr_name || ! attr_name->hasValue()) {
            std::cerr << "[AST Loader] Cannot restore " << c->getClassName()
                      << ": the saved entry has no node name." << std::endl;
            return;
        }

        std::string name;
        attr_name->readValue(name);

        auto node = assist::core::RootContext::getRootContext()->getNode(name);
        if (node == NULL) {
            std::cerr << "[AST Loader] Cannot restore GUI state for node '" << name
                      << "': no matching node exists in the root context." << std::endl;
            return;
        }

        auto gui = visual::NodeEditor::toGui(node);
        // node->internalData().get<visual::BaseNodeGui>();

        //if the node-component is not yet created, we save the AST data
        //Indeed we don't know yet which class to create since we don't have any Factory to create the type
        //As soon as the component is created we load the data from the callback
        if (gui == NULL) {
            std::cerr << "[AST Loader] Cannot restore GUI state for node '" << node->getName()
                      << "': its graphical representation has not been created." << std::endl;
            return;
        }
            // node->internalData().addNotifyer(AstLoadingNodeGuiCallback::create(c));
        // else
        AstLoadFactory::invoke(gui,c);
    }

    bool load(visual::NodeEditor * ed, AstElement * elmt) {
        auto currElemt = elmt->as<AstInternalDataElement>();
        if (! currElemt) return false;

        ed->clear();
        visual::NodeEditor::update_layout(core::RootContext::getRootContext());

        for (auto c : currElemt->getChilds()) {
            if (c->getClassName() == "Tag") loadTagColor(ed,c.get());
            else loadNode(ed,c.get());
        }

        elmt->bind(ed);
        return true;
    }

    bool save(visual::NodeEditor * ed, AstElement * elmt) {
        auto currElem = elmt->as<AstInternalDataElement>();
        if (! currElem) return false;

        for (auto d : ed->getParams()) {
            auto attr = AstAttribute::create(d->getName());
            attr->setValue(d->getValueString());
            currElem->addAttribute(attr);
        }

        for (auto it=ed->getTagColors().cbegin();it!=ed->getTagColors().cend();it++) {
            auto tag_child = AstInternalDataElement::create("Tag");
            currElem->addChild(tag_child);

            auto attr_tag = AstAttribute::create("tag");
            attr_tag->setValue(it->first);

            auto attr_color = AstAttribute::create("color");
            attr_color->setValue(it->second);

            tag_child->addAttribute(attr_tag);
            tag_child->addAttribute(attr_color);
        }

        auto ctx = core::RootContext::getRootContext();
        for (auto n : ctx->getNodes()) {
            auto gui = n->internalData().get<visual::BaseNodeGui>();
            if (gui == NULL) continue;

            auto child = AstInternalDataElement::create(gui->getClassName());

            auto attr = AstAttribute::create("name");
            attr->setValue(n->getName());
            attr->bind(gui);
            child->addAttribute(attr);

            if (AstSaveFactory::invoke(gui,child.get()))
                currElem->addChild(child);
        }

        currElem->bind(ed);
        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<visual::NodeEditor>(&load);
        AstSaveFactory::add<visual::NodeEditor>(&save);

    }

}
}

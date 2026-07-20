#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/visual/NodeEditor.h>

namespace assist::treeio {

namespace TreeIO_NodeEditor {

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

        std::string name;
        c->readAttribute("name",name);

        auto node = assist::core::Context::getRootContext()->getNode(name);
        if (node == NULL) {
            std::cerr << "Cannot find node with name " << name << std::endl;
            return;
        }

        auto gui = visual::NodeEditor::toGui(node);
        // node->internalData().get<visual::BaseNodeGui>();

        //if the node-component is not yet created, we save the TreeIO data
        //Indeed we don't know yet which class to create since we don't have any Factory to create the type
        //As soon as the component is created we load the data from the callback
        if (gui == NULL) {
            std::cerr << "CANNOT CREATE GUI fopr node " << node->getName() << std::endl;
            return;
        }
            // node->internalData().addNotifyer(TreeIOLoadingNodeGuiCallback::create(c));
        // else
        TreeIOLoadFactory::invoke(gui,c);
    }

    bool load(visual::NodeEditor * ed, TreeElement * elmt) {
        ed->clear();
        visual::NodeEditor::update_layout(core::Context::getRootContext());

        for (auto c : elmt->childs()) {
            if (c->Value() == "Tag") loadTagColor(ed,c);
            // else if (c->Value() == "Group") loadGroup(ed,c);
            else if (c->Value() == "Node") loadNode(ed,c);
            else std::cerr << c->Value() << " not valid in loading NodeEditor" << std::endl;
        }

        elmt->bind(ed);
        return true;
    }

    bool save(visual::NodeEditor * ed, TreeElement * currElem) {
        for (auto d : ed->getParams()) {
            currElem->writeAttribute(d->getName(), d->getValueString());
        }

        for (auto it=ed->getTagColors().cbegin();it!=ed->getTagColors().cend();it++) {
            TreeElement * t = currElem->addChild("Tag");
            t->writeAttribute("tag",it->first);
            t->writeAttribute("color",it->second);
        }

        auto ctx = core::Context::getRootContext();
        for (auto n : ctx->getNodes()) {
            auto gui = n->internalData().get<visual::BaseNodeGui>();
            if (gui == NULL) continue;

            TreeElement * _elem = currElem->addChild("Node");
            // TreeElement * _elem = TreeElement::create(gui->getClassName());

            _elem->writeAttribute("name",n->getName());
            TreeIOSaveFactory::invoke(gui,_elem);
        }

        currElem->bind(ed);
        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<visual::NodeEditor>(&load);
        TreeIOSaveFactory::add<visual::NodeEditor>(&save);

    }

}
}

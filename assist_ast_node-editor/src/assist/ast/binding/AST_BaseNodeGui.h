#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseNodeGui {

    bool save(visual::BaseNodeGui * gui, AstElement * elmt) {
        auto baseNodeGui = elmt->as<AstInternalDataElement>();
        if (! baseNodeGui) return false;

        AST_ParamsContainer::save(gui,baseNodeGui);

        // const auto & default_params = gui->getContextParams()[""];
        // baseNodeGui->writeAttribute("position",default_params.position);
        // baseNodeGui->writeAttribute("size",default_params.size);

        // const auto & params = gui->getContextParams();
        // for (auto it=params.cbegin();it!=params.cend();it++) {
        //    if (it->first.empty()) continue;

        //    auto view_node = baseNodeGui->addChild("Param");
        //    view_node->writeAttribute("context",it->first);
        //    view_node->writeAttribute("position",it->second.position);
        //    view_node->writeAttribute("size",it->second.size);
        // }

    //    save_pin_export(baseNodeGui);

    ////        auto node = getNode().lock();
    ////        if (node != NULL) {
    ////            if (node->internalData().has<HideWidget>()) {
    ////                baseNodeGui->insertEndChild(AstElement::create("HideWidget"));
    ////            }
    ////        }

        baseNodeGui->bind(gui);
        return true;
    }



    bool load(visual::BaseNodeGui * gui, AstElement * elmt) {
        auto loadedInternalData = elmt->as<AstInternalDataElement>();
        if (! loadedInternalData) return false;

        for (auto attr : loadedInternalData->getAttributes()) {
            if (attr.first == "name") attr.second->bind(gui);
            else if (auto p = gui->getParam(attr.first)) {
                AstLoadFactory::invoke(p,loadedInternalData);
            }
        }

        for (auto attr : loadedInternalData->getAttributes()) {
            if (! attr.second->getBind())
                std::cerr << "[AST Loader] Cannot restore GUI property '" << attr.second->getName()
                          << "' for node '" << gui->getName() << "' (GUI type: "
                          << gui->getClassName() << "): the property is not supported." << std::endl;
        }

        loadedInternalData->bind(gui);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<visual::BaseNodeGui>(&load);
        AstSaveFactory::add<visual::BaseNodeGui>(&save);
    }

}

}

#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/xml/core/Container.h>

namespace assist::xml {


namespace XML_BaseNodeGui {

    bool save(visual::BaseNodeGui * gui, TreeElement * baseNodeGui) {
        // std::cout << "SAVE " << gui->getClassName() << std::endl;

    ////        core::InternalDataContainer::InternalDataWithParams::saveToXml(currXmlElem);

    ////        auto baseNodeGui = TreeElement::create(getInternalDataName());

        XML_ParamsContainer::save(gui,baseNodeGui);

        const auto & default_params = gui->getContextParams()[""];
        baseNodeGui->setAttribute("position",default_params.position);
        baseNodeGui->setAttribute("size",default_params.size);

        const auto & params = gui->getContextParams();
        for (auto it=params.cbegin();it!=params.cend();it++) {
           if (it->first.empty()) continue;

           auto view_node = baseNodeGui->createChild("Param");
           view_node->setAttribute("context",it->first);
           view_node->setAttribute("position",it->second.position);
           view_node->setAttribute("size",it->second.size);
        }

    //    save_pin_export(baseNodeGui);

    ////        auto node = getNode().lock();
    ////        if (node != NULL) {
    ////            if (node->internalData().has<HideWidget>()) {
    ////                baseNodeGui->insertEndChild(TreeElement::create("HideWidget"));
    ////            }
    ////        }
    ///
        return true;
    }

    //virtual void save_pin_export(TreeElement * ) {}

    bool load(visual::BaseNodeGui * gui, TreeElement * loadedInternalData) {
        for (auto it=loadedInternalData->attributes().cbegin();it!=loadedInternalData->attributes().cend();it++) {
            if ((*it)->Value() == "position") continue;
            if ((*it)->Value() == "size") continue;
            if ((*it)->Value() == "name") continue;

            if (auto p = gui->getParam((*it)->Value())) {
                xml::XMLLoadFactory::invoke(p,loadedInternalData);
            } else {
                std::cerr << "BaseNodeGui has no attribute " << (*it)->Value() << ". cannot load attribute in node " << gui->getName() << std::endl;
            }
        }

        auto & p = gui->getContextParams()[""];
        loadedInternalData->getAttribute("position",p.position);
        loadedInternalData->getAttribute("size",p.size);

        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
            auto c = loadedInternalData->childs()[i];
            if (c->Value() == "Param") {
                std::string cid("");
                c->getAttribute("context",cid);
                auto & param = gui->getContextParams()[cid];
                c->getAttribute("position",param.position);
                c->getAttribute("size",param.size);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::BaseNodeGui>(&load);
        XMLSaveFactory::add<visual::BaseNodeGui>(&save);

    }

}

}

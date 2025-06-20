#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::xml {

bool save(visual::BaseNodeGui * gui, TreeElement::SPtr baseNodeGui) {
    // std::cout << "SAVE " << gui->getClassName() << std::endl;

////        core::InternalDataContainer::InternalDataWithParams::saveToXml(currXmlElem);

////        auto baseNodeGui = TreeElement::create(getInternalDataName());

    for (auto itdp = gui->getParams().cbegin(); itdp != gui->getParams().cend(); itdp++) {
       xml::XMLFactory::save(*itdp, baseNodeGui);
    }

    const auto & default_params = gui->getContextParams()[""];
    baseNodeGui->setAttribute("position",default_params.position);
    baseNodeGui->setAttribute("size",default_params.size);

    const auto & params = gui->getContextParams();
    for (auto it=params.cbegin();it!=params.cend();it++) {
       if (it->first.empty()) continue;

       auto view_node = TreeElement::create("Param");
       view_node->setAttribute("context",it->first);
       view_node->setAttribute("position",it->second.position);
       view_node->setAttribute("size",it->second.size);
       baseNodeGui->insertEndChild(view_node);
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

//virtual void save_pin_export(TreeElement::SPtr ) {}

bool load(visual::BaseNodeGui * gui, TreeElement::SPtr loadedInternalData) {
    for (auto it=loadedInternalData->attributes().cbegin();it!=loadedInternalData->attributes().cend();it++) {
        if (it->first == "position") continue;
        if (it->first == "size") continue;
        if (it->first == "name") continue;

        if (auto p = gui->getParam(it->first).lock()) {
            xml::XMLFactory::load(p,loadedInternalData);
        } else {
            std::cerr << "BaseNodeGui has no attribute " << it->first << ". cannot load attribute in node " << gui->getName() << std::endl;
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

}

#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/xml/XML_Container.h>

namespace assist::xml {


namespace XML_BaseNodeGui {

    bool save(visual::BaseNodeGui * gui, TreeElement * baseNodeGui) {
        // std::cout << "SAVE " << gui->getClassName() << std::endl;

    ////        core::InternalDataContainer::InternalDataWithParams::saveToXml(currXmlElem);

    ////        auto baseNodeGui = TreeElement::create(getInternalDataName());

        XML_ParamsContainer::save(gui,baseNodeGui);

        const auto & default_params = gui->getContextParams()[""];
        baseNodeGui->writeAttribute("position",default_params.position);
        baseNodeGui->writeAttribute("size",default_params.size);

        const auto & params = gui->getContextParams();
        for (auto it=params.cbegin();it!=params.cend();it++) {
           if (it->first.empty()) continue;

           auto view_node = baseNodeGui->addChild("Param");
           view_node->writeAttribute("context",it->first);
           view_node->writeAttribute("position",it->second.position);
           view_node->writeAttribute("size",it->second.size);
        }

    //    save_pin_export(baseNodeGui);

    ////        auto node = getNode().lock();
    ////        if (node != NULL) {
    ////            if (node->internalData().has<HideWidget>()) {
    ////                baseNodeGui->insertEndChild(TreeElement::create("HideWidget"));
    ////            }
    ////        }

        baseNodeGui->bind(gui);
        return true;
    }

    //virtual void save_pin_export(TreeElement * ) {}

    bool load(visual::BaseNodeGui * gui, TreeElement * loadedInternalData) {
        for (auto attr : loadedInternalData->attributes()) {
            if (attr->Value() == "position") continue;
            if (attr->Value() == "size") continue;
            if (attr->Value() == "name") continue;

            if (auto p = gui->getParam(attr->Value())) {
                xml::XMLLoadFactory::invoke(p,loadedInternalData);
            } else {
                std::cerr << "BaseNodeGui has no attribute " << attr->Value() << ". cannot load attribute in node " << gui->getName() << std::endl;
            }
        }

//        auto & p = gui->getContextParams()[""];
        Vec2d position;
        loadedInternalData->readAttribute("position",position);
        gui->setPosition("",position);

        Vec2d size;
        loadedInternalData->readAttribute("size",size);
        gui->resize("",size[0],size[1]);

        for (auto c : loadedInternalData->childs()) {
            if (c->Value() == "Param") {
                std::string cid("");
                c->readAttribute("context",cid);
                auto & param = gui->getContextParams()[cid];
                c->readAttribute("position",param.position);
                c->readAttribute("size",param.size);
            }
        }

        loadedInternalData->bind(gui);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::BaseNodeGui>(&load);
        XMLSaveFactory::add<visual::BaseNodeGui>(&save);

    }

}

}

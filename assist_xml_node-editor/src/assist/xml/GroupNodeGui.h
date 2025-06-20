#pramga once

//#include <assist/core/model/Base.h>
//#include <assist/xml/XMLFactory.h>

//namespace assist::xml::GroupNodeGui {

    
//  //    void saveToXml(TreeElement::SPtr currXmlElem) override {
//////        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
//////            auto view_node = TreeElement::create(getInternalDataName());
//////            view_node->setAttribute("context",it->first);
//////            view_node->setAttribute("position",it->second.position);
//////            view_node->setAttribute("size",it->second.size);
//////            currXmlElem->insertEndChild(view_node);
//////        }

////        auto baseNodeGui = TreeElement::create(getInternalDataName());


////        const auto & p = m_params[""];
////        baseNodeGui->setAttribute("position",p.position);
////        baseNodeGui->setAttribute("size",p.size);

////        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
////            if (it->first.empty()) continue;

////            auto view_node = TreeElement::create("Param");
////            view_node->setAttribute("context",it->first);
////            view_node->setAttribute("position",it->second.position);
////            view_node->setAttribute("size",it->second.size);
////            baseNodeGui->insertEndChild(view_node);
////        }

////        currXmlElem->insertEndChild(baseNodeGui);
////    }

////    void loadFromXml(TreeElement::SPtr loadedInternalData) override {
////        auto & p = m_params[""];
////        loadedInternalData->getAttribute("position",p.position);
////        loadedInternalData->getAttribute("size",p.size);

////        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
////            auto c = loadedInternalData->childs()[i];
////            if (c->Value() == "Param") {
////                std::string cid("");
////                c->getAttribute("context",cid);
////                auto & param = m_params[cid];
////                c->getAttribute("position",param.position);
////                c->getAttribute("size",param.size);
////            }
////        }

////    }

//    void save_pin_export(TreeElement::SPtr e) {
//#ifdef DISABLE_NOGROUP
//        auto node = getGroup().lock();
//        if (! node) return;

//        for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
//            if ((*it)->internalData().has<ParamExportIn>()) {
//                auto child = TreeElement::create("ParamExportIn");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<ParamExportOut>()) {
//                auto child = TreeElement::create("ParamExportOut");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<LinkHideIn>()) {
//                auto child = TreeElement::create("LinkHideIn");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<LinkHideOut>()) {
//                auto child = TreeElement::create("LinkHideOut");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }
//        }
//#endif
//    }
    
//int res = XMLFactory::add<core::BaseDataContainer>(&save,&load);

//}

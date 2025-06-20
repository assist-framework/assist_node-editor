#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::xml {

bool load(visual::NodeView * v, TreeElement::SPtr parent) {
//    m_menu.loadFromXml(c);

//    for (auto itd=v->getParams().cbegin();itd!=v->getParams().cend();itd++) {
//        xml::XMLFactory::load(*itd,c);
//    }

    for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
        if (it->first == "namespace") continue;
        if (it->first == "template") continue;

        if (auto p = v->getParam(it->first).lock()) {
            xml::XMLFactory::load(p,parent);
        } else {
            std::cerr << "NodeView has no attribute " << it->first << ". cannot load attribute in node " << v->getName() << std::endl;
        }
    }

    return true;
}

bool save(visual::NodeView * v,TreeElement::SPtr c) {
//    m_menu.saveToXml(c);
    for (auto itd=v->getParams().cbegin();itd!=v->getParams().cend();itd++) {
        xml::XMLFactory::save(*itd,c);
    }

    // xml::XMLFactory::save(v->getMenu(),typeid(*v->getMenu()),c);

    return true;
}

}

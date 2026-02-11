#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::xml {

namespace XML_NodeView {

    bool load(visual::NodeView * v, TreeElement * parent) {
        for (auto attr : parent->attributes()) {
            if (auto p = v->getParam(attr->Value())) {
                xml::XMLLoadFactory::invoke(p,parent);
            } else {
                std::cerr << "NodeView has no attribute " << attr->Value() << ". cannot load attribute in node " << v->getName() << std::endl;
            }
        }

        parent->bind(v);
        return true;
    }

    bool save(visual::NodeView * v,TreeElement * c) {
        if (v->get_save_view())
            v->d_viewLocation.setValue(v->getClipRect());

        for (auto itd=v->getParams().cbegin();itd!=v->getParams().cend();itd++) {
            xml::XMLSaveFactory::invoke(*itd,c);
        }

        c->bind(v);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::NodeView>(&load);
        XMLSaveFactory::add<visual::NodeView>(&save);
    }

}

}

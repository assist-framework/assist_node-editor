#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/visual/gui/NodeView.h>

namespace assist::treeio {

namespace TreeIO_NodeView {

    bool load(visual::NodeView * v, TreeElement * parent) {
        for (auto attr : parent->attributes()) {
            if (auto p = v->getParam(attr->Value())) {
                TreeIOLoadFactory::invoke(p,parent);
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

        for (auto p : v->getParams()) {
            TreeIOSaveFactory::invoke(p,c);
        }

        c->bind(v);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<visual::NodeView>(&load);
        TreeIOSaveFactory::add<visual::NodeView>(&save);
    }

}

}

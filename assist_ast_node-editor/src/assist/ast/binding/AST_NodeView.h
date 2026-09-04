#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/visual/gui/NodeView.h>

namespace assist::ast {

namespace AST_NodeView {

    bool load(visual::NodeView * v, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (! parent) return false;

        for (auto attr : parent->getAttributes()) {
            if (auto p = v->getParam(attr.first)) {
                AstLoadFactory::invoke(p,parent);
            } else {
                std::cerr << "[AST Loader] Cannot restore node-view property '" << attr.first
                          << "' for view '" << v->getName() << "': the property is not supported."
                          << std::endl;
            }
        }

        parent->bind(v);
        return true;
    }

    bool save(visual::NodeView * v,AstElement * c) {
        if (v->get_save_view())
            v->d_viewLocation.setValue(v->getClipRect());

        for (auto p : v->getParams()) {
            AstSaveFactory::invoke(p,c);
        }

        c->bind(v);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<visual::NodeView>(&load);
        AstSaveFactory::add<visual::NodeView>(&save);
    }

}

}

#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/xml/core/ParamsContainer.h>

namespace assist::xml {

bool save(visual::GroupNodeGui * gui, TreeElement::SPtr c) {
    save((visual::BaseNodeGui*)gui,c);

    size_t id = gui->getGroupId();
    c->setAttribute("id",id);

    return true;
}

bool load(visual::GroupNodeGui * gui, TreeElement::SPtr parent) {
    size_t id=0;
    parent->getAttribute("id",id);
    gui->setId(id);
    parent->delAttribute("id");

    load((visual::BaseNodeGui*)gui,parent);



    return true;
}

}

// #pragma once

// #include <assist/core/model/Base.h>
// #include <assist/xml/XMLFactory.h>
// #include <assist/xml/XML_BaseNodeGui.h>
// #include <assist/visual/drawing/GroupNodeGui.h>

// namespace assist::xml {

// namespace XML_GroupNodeGui {

//     bool save(visual::GroupNodeGui * gui, TreeElement * c) {
//         XML_BaseNodeGui::save(gui,c);

//         size_t id = gui->getGroupId();
//         c->writeAttribute("id",id);

//         return true;
//     }

//     bool load(visual::GroupNodeGui * gui, TreeElement * parent) {
//         size_t id=0;
//         if (auto attr = parent->Attribute("id")) {
//             parent->readAttribute("id",id);
//             gui->setId(id);
//             attr->bind(gui);
//         }

//         XML_BaseNodeGui::load(gui,parent);

//         return true;
//     }

//     static void initPlugin(void) __attribute__((constructor));
//     static void initPlugin(void) {
//         XMLLoadFactory::add<visual::GroupNodeGui>(&load);
//         XMLSaveFactory::add<visual::GroupNodeGui>(&save);
//     }

// }

// }

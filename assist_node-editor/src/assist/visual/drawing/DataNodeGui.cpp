#include "assist/core/model/Base.h"
#include "assist/visual/NodeEditor.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/Utils.h>
#include <assist/visual/VisualFactory.h>
#include <memory>

namespace assist::visual {

#define MINIMUM_WIDGET 30

void DataNodeGui::drawTreeMenu(NodeView * /*fw*/) {
    auto data = m_data;
    if (!data) return;

    TreeViewFactory::invoke(data);
}

const char * DataNodeGui::getName() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return "???";
    return n->getName();
}

void DataNodeGui::deleteNode() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return;

    core::Context::getRootContext()->delNode(n);
}

core::BaseNode::SPtr DataNodeGui::duplicate(NodeView * fw) {
    auto n = getNode();
    if (!n) return NULL;

    core::BaseObjectDescription currObject;
    currObject.className = n->getClassName();
    currObject.templateName = n->getTemplateName();

    auto res = core::ObjectFactory::create(&currObject);
    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setParam(param->getName(),param->getValueString());
        }

        BaseNodeGui * internalData = NodeEditor::toGui(res.get());
        if (internalData) {
            internalData->setPosition(fw->getContextId(),getPosition(fw->getContextId()) + Vec2d(50,0));
            internalData->resize(fw->getContextId(),getSize(fw->getContextId())[0],getSize(fw->getContextId())[1]);
        }
    }

    return res;
}

void DataNodeGui::menuAction(NodeView * /*fw*/) {
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_data->getName());
        ImGui::Separator();

        ImGui::Checkbox("Show Widget",&m_show_widget);

        auto widget = get_widget(m_data);
        if (widget) widget->draw();
        ImGui::SameLine();
        ImGui::Text("Value");

        // ActionMenuFactory::draw_as_tree((core::BaseNode::WPtr) m_data);

        ImGui::Separator();

        ImGui::EndPopup();
    }
}

void DataNodeGui::doubleClickAction(NodeView * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    if (mw) {
        auto d = m_data;
        mw->addPopupWidget([d]() {
            auto data = d;
            if (!data) return false;
            visual::TabViewFactory::invoke(data);
            return true;
        },m_data->getName());
    }
}

Vec4f DataNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            if (getGroup()) return it->second + Vec4f(0,0.1,0,0);
            else return it->second;
        }
    }

    if (getGroup()) return fw->get_data_color() + Vec4f(0,0.1,0,0);
    return fw->get_data_color();
}

//float DataNodeGui::drawHeader(float size) {
//    auto data = m_data;
//    if (!data) return 0.0;

//    float posc = ImGui::GetCursorPosX();

//    std::string fullName = data->getClassName();
//    if (std::string(data->getTemplateName()).size()) fullName += std::string("<") + data->getTemplateName() + ">";
//    std::string short_template_name = data->getClassName() + std::string("<...>");

//    double name_size = ImGui::CalcTextSize(data->getName()).x;
//    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
//    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

//    ImGui::SetCursorPosX(posc + (size - 20 - name_size) * 0.5);
//    bool save = data->hasFlag(core::BaseDataSignal::NO_SAVE);
//    ImColor color;
//    if (save) color = ImColor(255,0,0,255);
//    else color = ImColor(0,255,0,255);

//    ImGui::TextColored(color,"%s",data->getName());

//    //text
//    if (size>=(class_template_size + 20)) {
//        ImGui::SetCursorPosX(posc + (size - 15 - class_template_size) * 0.5);
//        ImGui::TextColored(color,"%s",fullName.c_str());
//    } else if(size>=(short_template_size + 20)) {
//        ImGui::SetCursorPosX(posc + (size - 15 - short_template_size) * 0.5);
//        ImGui::TextColored(color,"%s",(data->getClassName() + std::string("<...>")).c_str());
//    } else {
//        ImGui::SetCursorPosX(posc + (size - 15 - 15) * 0.5);
//        ImGui::TextColored(color,"%s",std::string("...").c_str());
//    }

//    return name_size + 80;
//}

void DataNodeGui::get_links(std::vector<LinkGui*> & links) {
    auto node = m_data;
    if (!node) return;

    auto pin_data_connection = NodeEditor::toPinGui((core::InternalDataOwner*)m_data);
    if(!pin_data_connection) return;

    pin_data_connection->get_links(links);

}

}

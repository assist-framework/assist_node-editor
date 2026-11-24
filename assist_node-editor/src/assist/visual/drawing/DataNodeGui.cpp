#include "assist/core/model/Base.h"
#include "assist/visual/NodeEditor.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/Utils.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/inspector/DataInspector.h>
#include <memory>
#include <cctype>
#include <algorithm>

namespace assist::visual {

namespace {
// Remove every C++ namespace qualification, including nested template types.
// Presentation-only: getDataTypeInfo and the serialized type stay untouched.
std::string withoutNamespaces(const std::string& name) {
    std::string result;
    for (std::size_t i = 0; i < name.size();) {
        const unsigned char ch = static_cast<unsigned char>(name[i]);
        if (std::isalpha(ch) || ch == '_') {
            const std::size_t begin = i++;
            while (i < name.size()) {
                const unsigned char next = static_cast<unsigned char>(name[i]);
                if (!std::isalnum(next) && next != '_') break;
                ++i;
            }
            if (i + 1 < name.size() && name[i] == ':' && name[i + 1] == ':') {
                i += 2;
                continue;
            }
            result.append(name, begin, i - begin);
        } else {
            result += name[i++];
        }
    }
    return result;
}
} // namespace

void DataNodeGui::buildFrame(FrameNode& frame) const {
    GeneralNodeGui::buildFrame(frame);
    frame.allowTreeWidget = false;
    frame.allowTreeResize = false;
    const auto* hint = m_data->internalData().get<SocketTypeColorHint>();
    frame.subtitle = withoutNamespaces(hint && !hint->typeName().empty()
        ? hint->typeName()
        : core::helper::NameDecoder::decodeFullName(m_data->getDataTypeInfo()));
}

void DataNodeGui::drawTreeMenu(BaseNodeViewer * /*fw*/) {
    auto data = m_data;
    if (!data) return;

    TreeViewFactory::invoke(data);
}
const char * DataNodeGui::getName() const {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return "Unknown data node";
    return n->getName();
}

void DataNodeGui::deleteNode() {
    m_node->setContainerContext(NULL);
}

core::BaseNode::SPtr DataNodeGui::duplicate(BaseNodeViewer * ) {
    auto n = getNode();
    if (!n) return NULL;

    core::BaseObjectDescription currObject;
    currObject.className = n->getClassName();
    currObject.templateName = n->getTemplateName();

    auto res = core::ObjectFactoryBase::create(&currObject);
    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setParam(param->getName(),param->getValueString());
        }

        BaseNodeGui * internalData = NodeEditor::toGui(res.get());
        if (internalData) {
            internalData->setPosition(getPosition() + Vec2d(50,0));
            internalData->resize(getSize());
        }
    }

    return res;
}

void DataNodeGui::menuAction(BaseNodeViewer * fw) {
    ImGui::Text("%s",m_data->getName());
    ImGui::Separator();

    if (fw && ImGui::MenuItem("Create Data View"))
        fw->requestDataView(m_data);
    ImGui::Separator();
    ImGui::Checkbox("Show value editor", &m_show_widget);

    ImGui::TextDisabled("Value");
    if (auto* widget = get_widget(m_data)) {
        // The node context menu is auto-sized. Drawing a vector/table widget
        // directly in that popup creates a feedback loop: the widget uses
        // GetContentRegionAvail(), which grows with the popup every frame.
        // A fixed child viewport breaks that loop and keeps the value editor
        // usable through its scrollbars.
        constexpr ImVec2 viewportSize(420.0f, 240.0f);
        if (ImGui::BeginChild("##data_value_popup", viewportSize,
                              ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_HorizontalScrollbar)) {
            const ImVec2 available = ImGui::GetContentRegionAvail();
            widget->drawInRegion(available.x, available.y);
        }
        ImGui::EndChild();
    }
}

void DataNodeGui::doubleClickAction(BaseNodeViewer * /*fw*/) {
    visual::open_data_inspector_popup(m_data);
}

Vec4f DataNodeGui::getColor(BaseNodeViewer *fw) {
    if (!getTag().empty()) {
        auto node_editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return categoryColor(m_data, typeid(core::BaseDataNode), fw->get_data_color());
}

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

void DataNodeGui::get_links(std::unordered_set<LinkGui *> &links) {
    auto node = m_data;
    if (!node) return;

    auto pin_data_connection = NodeEditor::toPinGui((core::InternalDataOwner*)m_data);
    if(!pin_data_connection) return;

    pin_data_connection->get_links(links);

    for (auto param : m_node->getParams()) {
        auto data_param = NodeEditor::toPinGui(param);
        if(!data_param) continue;
        data_param->get_links(links);
    }

}

}

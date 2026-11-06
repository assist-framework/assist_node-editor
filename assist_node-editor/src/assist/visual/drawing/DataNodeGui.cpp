#include "assist/core/model/Base.h"
#include <assist/core/model/nodes/DataView.h>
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
    frame.subtitle = withoutNamespaces(
        core::helper::NameDecoder::decodeFullName(m_data->getDataTypeInfo()));
    if (auto* view = dynamic_cast<const core::DataView*>(m_data)) {
        if (auto* source = view->source()) {
            core::BaseConnectable* endpoint =
                dynamic_cast<core::BaseConnectable*>(source);
            if (!endpoint)
                if (auto* param = dynamic_cast<core::BaseParams*>(source))
                    endpoint = param->toConnectable();
            const auto* owner = endpoint ? endpoint->getConnectableOwner() : nullptr;
            frame.subtitle = std::string("View of ") +
                (owner ? std::string(owner->getName()) + "." : "") +
                source->getName();
        } else if (!view->sourcePathNode().empty()) {
            frame.subtitle = "View | missing " + view->sourcePathNode() +
                (view->sourcePathAttribute().empty()
                    ? "" : "." + view->sourcePathAttribute());
        } else {
            frame.subtitle = "View | disconnected";
        }
    }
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

    auto res = core::ObjectFactory::create(&currObject);
    if (auto* originalView = dynamic_cast<core::DataView*>(m_data)) {
        if (auto* newView = dynamic_cast<core::DataView*>(res.get())) {
            newView->bind(originalView->source());
            newView->setPersistent(originalView->isPersistent());
        }
    }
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
    if (auto* view = dynamic_cast<core::DataView*>(m_data)) {
        if (auto* original = view->source()) {
            ImGui::TextDisabled("Source: %s", original->getName());
            if (auto* node = dynamic_cast<core::BaseNode*>(original)) {
                if (fw && ImGui::MenuItem("Reveal source"))
                    fw->revealNode(node);
            }
        } else {
            ImGui::TextDisabled("Source disconnected");
        }
    }
    ImGui::Separator();
    ImGui::Checkbox("Show value editor", &m_show_widget);

    auto widget = get_widget(m_data);
    if (widget) widget->draw();
    ImGui::SameLine();
    ImGui::Text("Value");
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

    // Distinguish an alias from an owning DataNode without changing tag colors.
    if (dynamic_cast<const core::DataView*>(m_data)) {
        const Vec4f original = fw->get_data_color();
        // A small tint relative to the user's configured DataNode color.
        return Vec4f(std::min(1.0f, original[0] + 0.08f),
                     std::min(1.0f, original[1] + 0.12f),
                     std::min(1.0f, original[2] + 0.15f),
                     original[3]);
    }
    return fw->get_data_color();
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

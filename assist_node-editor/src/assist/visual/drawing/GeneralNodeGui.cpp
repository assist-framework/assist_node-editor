#include "assist/core/model/Base.h"
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/NodeEditor.h>
#include <assist/core/model/Context.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/core/model/links/Interface.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace assist::visual {

Vec4f categoryColor(const core::BaseNode* node,
                    std::type_index structuralCategory,
                    const Vec4f& structuralColor) {
    if (!node || node->getCategoryType() == structuralCategory)
        return structuralColor;

    // Context categories are part of the graph's vocabulary.  Keep their
    // colours explicit instead of making users learn a hash-derived tint:
    // LinearSystem is the blue numerical-system context, while
    // ConstraintProblem is the warm, dark constraint-resolution context.
    // Compare RTTI names here so the generic editor stays independent from
    // the solver and constraint-geometry plugins.
    const std::string_view categoryName(node->getCategoryType().name());
    if (categoryName.find("LinearSystem") != std::string_view::npos)
        return Vec4f{0.10, 0.34, 0.72, structuralColor[3]};
    if (categoryName.find("ConstraintProblem") != std::string_view::npos)
        return Vec4f{0.43, 0.24, 0.07, structuralColor[3]};

    // Hash the RTTI name rather than the address/hash_code so colours remain
    // stable between editor runs produced by the same toolchain.
    std::uint32_t hash = 2166136261u;
    for (const unsigned char byte : std::string_view(node->getCategoryType().name())) {
        hash ^= byte;
        hash *= 16777619u;
    }

    // Pick a stable, saturated hue.  The former 28% blend of three dark
    // channels was technically different but visually indistinguishable from
    // the structural block colour (notably for LinearSystem).
    const unsigned sector = hash % 6u;
    const float fraction = static_cast<float>((hash >> 8) & 0xffu) / 255.0f;
    constexpr float low = 0.10f;
    constexpr float high = 0.58f;
    const float rising = low + (high - low) * fraction;
    const float falling = high - (high - low) * fraction;
    float accent[3] = {low, low, low};
    switch (sector) {
    case 0: accent[0] = high;   accent[1] = rising; break;
    case 1: accent[0] = falling; accent[1] = high; break;
    case 2: accent[1] = high;   accent[2] = rising; break;
    case 3: accent[1] = falling; accent[2] = high; break;
    case 4: accent[0] = rising; accent[2] = high; break;
    default: accent[0] = high;  accent[2] = falling; break;
    }

    Vec4f color = structuralColor;
    constexpr float blend = 0.72f;
    for (int channel = 0; channel < 3; ++channel)
        color[channel] = (1.0f - blend) * color[channel] + blend * accent[channel];
    return color;
}

std::string BaseNodeGui::hierarchyType() const {
    return core::helper::NameDecoder::decodeClassName(
        const_cast<BaseNodeGui*>(this)->getOwnerType());
}

std::vector<ImGuiHierarchyNode*> BaseNodeGui::hierarchyChildren() const {
    std::vector<ImGuiHierarchyNode*> out;

    // The frame graph is the authoritative presentation tree. It includes
    // external SOFA wrapper children which are not Assist BaseNodes.
    if (auto* graph = NodeEditor::getActiveFrameGraph()) {
        if (auto* frame = graph->findNode(const_cast<BaseNodeGui*>(this))) {
            for (auto* child : frame->children)
                if (child && child->gui) out.push_back(child->gui);
            return out;
        }
    }

    // Compatibility for models not yet materialized by the current viewer.
    if (auto* general = dynamic_cast<const GeneralNodeGui*>(this)) {
        if (auto* context = dynamic_cast<core::ContainerContext*>(general->getNode()))
            for (auto* child : context->getNodes())
                if (auto* gui = NodeEditor::toGui(child)) out.push_back(gui);
    }
    return out;
}

bool BaseNodeGui::hierarchyIsBlock() const {
    return dynamic_cast<const ExpandableNodeGui*>(this) != nullptr ||
           !hierarchyChildren().empty();
}


bool BaseNodeGui::drawLayoutMenu() {
    if (!ImGui::BeginMenu("Layout")) return false;
    const auto current = getLayout();
    bool changed = false;
    if (ImGui::MenuItem("No layout", nullptr, current == FrameNodeLayout::NoLayout))
        setLayout(FrameNodeLayout::NoLayout), changed = true;
    if (ImGui::MenuItem("Graph view", nullptr, current == FrameNodeLayout::ChildCanvas))
        setLayout(FrameNodeLayout::ChildCanvas), changed = true;
    if (ImGui::MenuItem("Tree view", nullptr, current == FrameNodeLayout::TreeRoot))
        setLayout(FrameNodeLayout::TreeRoot), changed = true;
    ImGui::EndMenu();
    return changed;
}

void GeneralNodeGui::buildFrame(FrameNode& frame) const {
    auto* self = const_cast<GeneralNodeGui*>(this);
    auto* relay = dynamic_cast<core::BaseSignalRelayNode*>(m_node);
    frame.resolveColor = [self](BaseNodeViewer* view) { return self->getColor(view); };
    frame.drawResize = [self](BaseNodeViewer* view) {
        self->m_resize.draw_resize(view->get_resizePadding());
    };
    frame.translatePersistent = [self](Vec2d offset) { self->translate(offset); };
    frame.layout = getLayout();
    frame.title = m_node->getName();
    frame.subtitle = relay ? "" : m_node->getClassName();
    for (auto* parameter : m_node->getParams()) frame.addPin(parameter->toConnectable());
    if (auto* data = dynamic_cast<core::BaseDataNode*>(m_node))
        frame.addPin(data, true);
    auto* registeredTasks = dynamic_cast<core::TaskContainer*>(m_node);
    for (auto* connectable : m_node->getConnectable()) {
        if (auto* interface = dynamic_cast<core::BaseDataInterface*>(connectable))
            frame.addPin(interface, false, true);
        if (auto* signal = dynamic_cast<core::BaseSignalOut*>(connectable)) {
            // Registered task outputs are drawn in their owning task row,
            // never again as a standalone output in the data-pin section.
            bool hasTaskRow = false;
            if (registeredTasks) {
                const auto& tasks = registeredTasks->getTasks();
                hasTaskRow = std::find(tasks.begin(), tasks.end(), signal->getOwner()) != tasks.end();
            }
            // Keep signals that have no registered task row connectable.
            // A relay is just a named signal endpoint: put its sole socket in
            // the header, without repeating the generic "out" label below.
            if (!hasTaskRow) {
                if (relay && signal == relay->relayOutput()) {
                    if (auto* pin = frame.addPin(signal, false, true)) {
                        pin->layout = FramePinLayout::Interface;
                        pin->label.clear();
                    }
                } else {
                    frame.addPin(signal);
                }
            }
        }
    }
    // All Assist BaseNodes now own links; a second interface cast is unnecessary.
    for (auto* pin : m_node->getLinks()) frame.addPin(pin);
    for (auto* pin : m_node->getDataIn()) frame.addPin(pin);
    for (auto* pin : m_node->getDataOut()) frame.addPin(pin);
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto* task : tasks->getTasks()) {
            frame.addPin(task);
            for (auto* input : task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    frame.addPin(owner, false);
            for (auto* output : task->getOutputSignals()) frame.addPin(output, false);
        }
    }
    frame.finalizePins();
}

void GeneralNodeGui::drawTreeMenu(BaseNodeViewer * /*fw*/) {
    auto node = getNode();
    if (!node) return;

    TreeViewFactory::invoke(node);
}
const char * GeneralNodeGui::getName() const {
    return m_node->getName();
}

void GeneralNodeGui::deleteNode() {
    m_node->setContainerContext(NULL);
}

core::BaseNode::SPtr GeneralNodeGui::duplicate(BaseNodeViewer * ) {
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
    }

    BaseNodeGui * internalData = NodeEditor::toGui(res.get());
    if (internalData) {
        internalData->setPosition(getPosition() + Vec2d(50,0));
    }

    return res;
}

void GeneralNodeGui::resizeAction(BaseNodeViewer * fw) {
    Vec2d pos = {ed::GetNodePosition(m_ID).x, ed::GetNodePosition(m_ID).y};
    Vec2d max_pos = pos + m_header_size;
    Vec2d min_pos = pos + p_size.getValue() - m_header_size;
    doResizeAction(fw, min_pos, max_pos);
}

void GeneralNodeGui::doResizeAction(BaseNodeViewer * /*fw*/, Vec2d min_box, Vec2d max_box) {
    // Use the node-editor position from the current interaction frame.  The
    // cached absolute position is refreshed by rendering and can otherwise be
    // one frame old while dragging an edge, especially at non-unit zoom.
    const ImVec2 canvas_pos = ed::GetNodePosition(m_ID);
    Vec2d cur_pos = {canvas_pos.x, canvas_pos.y};
    Vec2d & position = p_position.beginEdit();
    Vec2d & size = p_size.beginEdit();
    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (m_resize.m_resizing[0]) {
        float max_displacement = min_box[0] - cur_pos[0];
        float displacement = std::min(mouse_pos[0] - (float) cur_pos[0], max_displacement);
        
        size[0] -= displacement;
        position[0] += displacement;
    }

    if (m_resize.m_resizing[1]) {
        float max_displacement = min_box[1] - cur_pos[1];
        float displacement = std::min(mouse_pos[1] - (float) cur_pos[1], max_displacement);
        
        size[1] -= displacement;
        position[1] += displacement;
    }

    if (m_resize.m_resizing[2]) {
        float min_displacement = max_box[0] - (cur_pos[0] + size[0]);
        float displacement = std::max(mouse_pos[0] - ((float) cur_pos[0] + (float)size[0]), min_displacement);
        
        size[0] += displacement;
    }

    if (m_resize.m_resizing[3]) {
        float min_displacement = max_box[1] - (cur_pos[1] + size[1]);
        float displacement = std::max(mouse_pos[1] - ((float) cur_pos[1] + (float)size[1]), min_displacement);
        
        size[1] += displacement;
    }
    
    p_position.endEdit();
    p_size.endEdit();
}

void GeneralNodeGui::menuAction(BaseNodeViewer * fw) {
    ImGui::Text("%s",m_node->getName());
    ImGui::Separator();

    if (fw && ImGui::BeginMenu("Create Data View")) {
        for (core::BaseParams* param : m_node->getParams()) {
            if (param && ImGui::MenuItem(param->getName()))
                fw->requestDataView(param);
        }
        for (core::BaseDataOut* data : m_node->getDataOut())
            if (data && ImGui::MenuItem(data->getName()))
                fw->requestDataView(data);
        for (core::BaseDataIn* data : m_node->getDataIn())
            if (data && ImGui::MenuItem(data->getName()))
                fw->requestDataView(data);
        for (core::BaseDataLinkInOut* data : m_node->getInOutputLinks())
            if (data && ImGui::MenuItem(data->getName()))
                fw->requestDataView(data);
        ImGui::EndMenu();
    }

    if (ImGui::TreeNode("Parameters")) {
        for(core::BaseParams * p : m_node->getParams()) {
            auto pin = NodeEditor::toPinGui(p->toConnectable());
            if (!pin) continue;
            ImGui::PushID(p);
            bool b = pin->isVisible();
            if (ImGui::Checkbox(p->getName(), &b)) {
                pin->setVisible(b);
            }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
}

void GeneralNodeGui::doubleClickAction(BaseNodeViewer * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    auto n_wptr = m_node->getWptr();
    if (mw) {
        mw->addPopupWidget([n_wptr]() {
            auto node = n_wptr.lock();
            if (!node) return false;
            visual::draw_inspector_tabs({node.get(), "node-editor", NodeEditor::toGui(node.get()), {}, {}, {}, {}});
            return true;
        },m_node->getName());
    }
}

void GeneralNodeGui::get_links(std::unordered_set<LinkGui *> & links) {
    // Include signal connections owned by nodes without a TaskContainer.
    for (auto* connectable : m_node->getConnectable()) {
        if (auto* signal = dynamic_cast<core::BaseSignalOut*>(connectable)) {
            if (auto* pin = NodeEditor::toPinGui(signal))
                pin->get_links(links);
        }
    }
    for (auto param : m_node->getParams()) {
        auto data_param = NodeEditor::toPinGui(param);
        if(!data_param) continue;
        data_param->get_links(links);
    }

    for (auto link : m_node->getLinks()) {
        auto data_link = NodeEditor::toPinGui(link);
        if (!data_link) continue;
        data_link->get_links(links);
    }

    if (auto* task_container = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto it=task_container->getTasks().cbegin();it!=task_container->getTasks().cend();it++) {
            auto * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            data_link->get_links(links);
        }
    }
}

Vec4f GeneralNodeGui::getColor(BaseNodeViewer * fw) {
    if (dynamic_cast<core::BaseSignalRelayNode*>(m_node))
        return Vec4f(0.16f, 0.37f, 0.45f, 1.0f);
    if (!getTag().empty()) {
        auto node_editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return categoryColor(m_node, typeid(core::BaseNode), fw->get_task_color());
}

}

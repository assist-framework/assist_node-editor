#pragma once

#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/NodeLayout.h>
#include <assist/visual/NodeGeometry.h>
#include <assist/visual/navigation/NavigationTree.h>
#include <iterator>

namespace assist::visual {

template<class Range>
std::size_t frameRangeSize(Range range) { return std::distance(range.begin(), range.end()); }

#define VALID_ALPHA 255
#define INVALID_ALPHA 150
#define HOVER_TIME 0
#define PIN_RIGHT_SHIFT 32
#define PIN_ICON_SIZE 24
#define MINIMUM_WIDGET 30

class BaseNodeViewer;
class LinkGui;
class NodePinGui;
class BaseSocket;
struct FrameNode;

/**
 * Preserve the view's structural colour for ordinary nodes and derive a
 * subtle, deterministic tint when a node advertises a semantic category.
 * Explicit editor tags remain higher priority in each GUI implementation.
 */
Vec4f categoryColor(const core::BaseNode* node,
                    std::type_index structuralCategory,
                    const Vec4f& structuralColor);

inline double size_padding_x() {
    // NodePadding is (left, top, right, bottom).  Using .y here fed vertical
    // padding into horizontal size reconciliation and could make the saved
    // width diverge from the width actually measured by node-editor.
    return ed::GetStyle().NodePadding.x + ed::GetStyle().NodePadding.z;
}

inline double size_padding_y() {
    return  ed::GetStyle().NodePadding.y + ed::GetStyle().NodePadding.w;
}

// Tiny class allowing to open and close node
class ExpandableNodeGui : public virtual core::ParamsContainer {
public:
    Params<bool> is_expanded;

    ExpandableNodeGui()
    : is_expanded(_init(false, "expanded", "Display the node's detailed content and controls."))
    {}

    bool isExpanded() const { return is_expanded.getValue(); }
    void expand() { is_expanded.setValue(true); }
    void shrink() { is_expanded.setValue(false); }
};

class NodeActionGui {
public:

    typedef std::shared_ptr<NodeActionGui> SPtr;

    virtual void dragAction(BaseNodeViewer * fw, Vec2d displacement) = 0;

    virtual void resizeAction(BaseNodeViewer * /*fw*/) = 0;

    virtual void menuAction(BaseNodeViewer * /*fw*/) = 0;

    virtual void doubleClickAction(BaseNodeViewer * /*fw*/) = 0;

    virtual void drawTreeMenu(BaseNodeViewer * fw) = 0;

    virtual bool drawLayoutMenu() { return false; }

    virtual ed::NodeId getId() const = 0;

    virtual void deleteNode() {}

};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalData, public ImGuiHierarchyNode {
    friend class ResizeArea;
    friend class NodeEditor;
    friend struct FrameNode;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;
    typedef std::weak_ptr<BaseNodeGui> WPtr;

    // A popup may outlive the transient editor frame or even its model.
    // The opaque lifetime handle lets window callbacks validate a captured
    // GUI pointer without dereferencing it after the owner is destroyed.
    std::weak_ptr<void> popupLifetime() const { return m_popup_lifetime; }

    // External GUI implementations (e.g. native SOFA nodes/objects) provide
    // their actual owner without teaching assist_node-editor about SOFA.
    virtual core::InternalDataOwner* inspectorOwner() const { return nullptr; }

    // Optional view-only attachment capability. The generic editor does not
    // need to know SOFA types to present Attach/Detach controls.
    virtual bool canToggleAttachment() const { return false; }
    virtual bool presentationDetached() const { return false; }
    virtual void setPresentationDetached(bool /*detached*/) {}

    // `p_position` is the historical/default (merged) canvas position.
    // Split projections deliberately keep their own persistent positions so a
    // graph can be arranged for data inspection without destroying the layout
    // used to inspect execution/signals.
    Params<Vec2d> p_position;
    Params<bool> p_position_initialized;
    Params<Vec2d> p_data_position;
    Params<bool> p_data_position_initialized;
    Params<Vec2d> p_signal_position;
    Params<bool> p_signal_position_initialized;
    Params<Vec2d> p_size;
    Params<bool> p_visible;
    Params<std::string> p_tag;
    Params<unsigned> p_layout;

    ~BaseNodeGui() override {
        ed::DeleteNode(m_ID);
    }

    virtual void get_links(std::unordered_set<LinkGui*> & links) = 0;

    virtual const char * getName() const = 0;
    const void* hierarchyId() const override { return this; }
    std::string hierarchyName() const override { return getName(); }
    std::string hierarchyType() const override;
    std::vector<ImGuiHierarchyNode*> hierarchyChildren() const override;
    bool hierarchyVisible() const override { return p_visible.getValue(); }
    void setHierarchyVisible(bool value) override { p_visible.setValue(value); }
    bool hierarchyIsBlock() const override;


    virtual const std::type_info & getOwnerType() = 0;

    virtual core::BaseNode::SPtr duplicate(BaseNodeViewer * fw) = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    /// Configure the transient scene record rebuilt for the current frame.
    /// Implementations must not issue ImGui calls; FrameNode owns rendering.
    virtual void buildFrame(FrameNode&) const {}

    /// Whether model children must be materialized in the transient frame.
    /// This is a construction hint, not a rendering hook.
    virtual bool frameChildrenVisible() const { return false; }
    virtual std::vector<core::BaseNode*> frameChildren() const { return {}; }
    virtual std::size_t framePinCount() const { return 0; }

    FrameNodeLayout getLayout() const {
        const unsigned value = p_layout.getValue();
        return value <= static_cast<unsigned>(FrameNodeLayout::TreeLeaf)
            ? static_cast<FrameNodeLayout>(value) : FrameNodeLayout::NoLayout;
    }

    void setLayout(FrameNodeLayout layout) {
        p_layout.setValue(static_cast<unsigned>(layout));
    }
    bool drawLayoutMenu() override;

    void dragAction(BaseNodeViewer * /*fw*/, Vec2d displacement) final{ translate(displacement); }

    ed::NodeId getId() const override { return m_ID; }

    void resize(double w,double h) {
        if (w<m_header_size[0]) w = m_header_size[0];
        if (h<m_header_size[1]) h = m_header_size[1];

        p_size.beginEdit() = Vec2d(w,h);
        p_size.endEdit();
    }

    void resize(ImVec2 size) {
        resize(size.x,size.y);
    }

    void resize(Vec2f size) {
        resize(size.x(),size.y());
    }

    inline double width() const {
        return p_size.getValue()[0];
    }

    inline double height() const {
        return p_size.getValue()[1];
    }

    inline Vec2d getSize() {
        if (p_size.isValid()) return p_size.getValue();
        return Vec2d(0,0);
    }

    inline Vec2d const& getPosition() const {
        return p_position.getValue();
    }

    void setPosition(double x,double y) {
        p_position.beginEdit() = Vec2d(x,y);
        p_position.endEdit();
        p_position_initialized.setValue(true);
    }

    void translate(const Vec2d & t) {
        p_position.beginEdit() += t;
        p_position.endEdit();
        p_position_initialized.setValue(true);
    }

    void setPosition(const Vec2d & pos) {
        setPosition(pos[0], pos[1]);
    }

    void setTag(const std::string & tag) {
        p_tag.setValue(tag);
    }

    void clearTag() {
        p_tag.setValue("");
    }

    const std::string & getTag() {
        return p_tag.getValue();
    }

    Vec2d const& getHeaderSize() const { return m_header_size; }

    virtual core::ContainerContext * getContext() const = 0;

    Vec2d get_absolute_position() const { return m_absolute_position; }

    bool hasInitializedPosition() const {
        return p_position_initialized.getValue() || p_position.getValue().norm() != 0;
    }

    Vec2d projectedPosition(bool signalProjection) const {
        const auto& initialized = signalProjection ? p_signal_position_initialized : p_data_position_initialized;
        const auto& position = signalProjection ? p_signal_position : p_data_position;
        return geometry::selectProjectedPosition(initialized.getValue(), position.getValue(), p_position.getValue());
    }

    bool hasProjectedPosition(bool signalProjection) const {
        return (signalProjection ? p_signal_position_initialized : p_data_position_initialized).getValue();
    }

    void setProjectedPosition(bool signalProjection, const Vec2d& position) {
        auto& projected = signalProjection ? p_signal_position : p_data_position;
        auto& initialized = signalProjection ? p_signal_position_initialized : p_data_position_initialized;
        projected.setValue(position);
        initialized.setValue(true);
    }

protected:

    Vec2d m_header_size;
    ed::NodeId m_ID;
    Vec2d m_absolute_position;
    std::shared_ptr<void> m_popup_lifetime = std::make_shared<int>(0);

    BaseNodeGui()
    : p_position(_init(Vec2d{0, 0}, "position", "Saved position of the node in the merged editor canvas."))
    , p_position_initialized(_init(false, "position_initialized", "Whether the saved merged editor position is intentional."))
    , p_data_position(_init(Vec2d{0, 0}, "data_position", "Saved position of the node in the split data canvas."))
    , p_data_position_initialized(_init(false, "data_position_initialized", "Whether the split data position is intentional."))
    , p_signal_position(_init(Vec2d{0, 0}, "signal_position", "Saved position of the node in the split signal/task canvas."))
    , p_signal_position_initialized(_init(false, "signal_position_initialized", "Whether the split signal/task position is intentional."))
    , p_size(_init(Vec2d{0, 0}, "size", "Saved width and height of the node in the editor canvas."))
    , p_visible(_init(true, "visible", "Whether this node is visible in the node editor canvas."))
    , p_tag(_init("tag", "Optional visual tag used to categorize and color the node."))
    , p_layout(_init(static_cast<unsigned>(FrameNodeLayout::NoLayout), "layout", "Node child layout."))
    , m_ID(this)
    {}

};




}

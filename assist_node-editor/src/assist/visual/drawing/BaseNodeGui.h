#pragma once

#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/visual/widget/WidgetData.h>

namespace assist::visual {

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

inline double size_padding_x() {
    return  ed::GetStyle().NodePadding.x + ed::GetStyle().NodePadding.y;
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

    virtual ed::NodeId getId() const = 0;

    virtual void deleteNode() {}

};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalData {
    friend class ResizeArea;
    friend class NodeEditor;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;
    typedef std::weak_ptr<BaseNodeGui> WPtr;

    Params<Vec2d> p_position;
    Params<Vec2d> p_size;
    Params<std::string> p_tag;

    virtual ~BaseNodeGui() {
        ed::DeleteNode(m_ID);
    }

    float doDrawHeader(float size, const char * name, const char * subname = "") {
        double name_size = ImGui::CalcTextSize(name).x;
        double subname_size = ImGui::CalcTextSize(subname).x;

        float px = ImGui::GetCursorPosX();

        float extra_space = 0;
        if(auto * expandable = dynamic_cast<ExpandableNodeGui*>(this)) {
            ImGui::PushID(expandable->getParam("expanded"));
            if (expandable->isExpanded()) {
                if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) expandable->shrink();
            } else {
                if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expandable->expand();
            }
            ImGui::PopID();

            ImGui::SameLine();
            extra_space += PIN_ICON_SIZE;
        }

        ImGui::SetCursorPosX(px + extra_space + (size - extra_space - name_size) * 0.5);
        ImGui::TextUnformatted(name);

        if(subname_size > 0) {
            ImGui::SetCursorPosX(px + extra_space + (size - extra_space - subname_size) * 0.5);
            ImGui::TextUnformatted(subname);
        }

        return std::max(name_size,subname_size) + extra_space;
    }

    virtual void get_links(std::unordered_set<LinkGui*> & links) = 0;

    virtual const char * getName() const = 0;

    virtual const std::type_info & getOwnerType() = 0;

    virtual core::BaseNode::SPtr duplicate(BaseNodeViewer * fw) = 0;

    virtual void renderWidget(int tabs_y, BaseNodeViewer * fw) = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    void dragAction(BaseNodeViewer * /*fw*/, Vec2d displacement) override final{ translate(displacement); }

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
    }

    void translate(const Vec2d & t) {
        p_position.beginEdit() += t;
        p_position.endEdit();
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

    virtual void draw(BaseNodeViewer * fw) = 0;

    Vec2d const& getHeaderSize() const { return m_header_size; }

    virtual core::ContainerContext * getContext() const = 0;

    Vec2d get_absolute_position() const { return m_absolute_position; }

protected:
    Vec2d m_header_size;
    ed::NodeId m_ID;
    Vec2d m_absolute_position;

    BaseNodeGui()
    : p_position(_init(Vec2d{0, 0}, "position", "Saved position of the node in the editor canvas."))
    , p_size(_init(Vec2d{0, 0}, "size", "Saved width and height of the node in the editor canvas."))
    , p_tag(_init("tag", "Optional visual tag used to categorize and color the node."))
    , m_ID(this)
    {}

};




}

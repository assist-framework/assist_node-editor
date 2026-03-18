#pragma once

#include <assist/core/model/Base.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/widget/WidgetData.h>

namespace assist::visual {

#define VALID_ALPHA 255
#define INVALID_ALPHA 150
#define HOVER_TIME 0

class NodeView;
class LinkGui;
class NodePinGui;
class BaseSocket;

// Tiny class allowing to open and close node
class ExpandableNodeGui : public virtual core::ParamsContainer {
public:
    Params<bool> is_expanded;

    ExpandableNodeGui() 
        : is_expanded(_init(false,"expanded",""))
    {}

    bool isExpanded() const { return is_expanded.getValue(); }
    void expand() { is_expanded.setValue(true); }
    void shrink() { is_expanded.setValue(false); }
};

class NodeActionGui {
public:

    typedef std::shared_ptr<NodeActionGui> SPtr;

    virtual void dragAction(NodeView * fw, Vec2d displacement) = 0;

    virtual void resizeAction(NodeView * /*fw*/) = 0;

    virtual void menuAction(NodeView * /*fw*/) = 0;

    virtual void doubleClickAction(NodeView * /*fw*/) = 0;

    virtual void drawTreeMenu(NodeView * fw) = 0;

    virtual ed::NodeId getId() const = 0;

    virtual void deleteNode() {}
};

struct ContextParam {
    Vec2d position;
    Vec2d size;

    friend std::ostream& operator<<(std::ostream& stream, ContextParam const& param) {
        stream << param.position << ' ' << param.size;
        return stream;
    }

    friend std::istream& operator>>(std::istream& stream, ContextParam & param) {
        stream >> param.position >> param.size;
        return stream;
    }
};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalData {
    friend class ResizeArea;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;
    typedef std::weak_ptr<BaseNodeGui> WPtr;

    Params<ContextParam> p_params;
    Params<std::string> p_tag;

    virtual ~BaseNodeGui() {
        ed::DeleteNode(m_ID);
    }

    float doDrawHeader(float size, const char * name, const char * subname = "");

    virtual float drawHeader(float size) = 0;

    virtual void get_links(std::vector<LinkGui*> & links) = 0;

    virtual const char * getName() const = 0;

    virtual const std::type_info & getOwnerType() = 0;

    virtual core::BaseNode::SPtr duplicate(NodeView * fw) = 0;

    virtual void renderWidget(int tabs_y, NodeView * fw) = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    void dragAction(NodeView * fw, Vec2d displacement) override final;

    ed::NodeId getId() const override { return m_ID; }

    void resize(double w,double h) {
        if (w<m_header_size[0]) w = m_header_size[0];
        if (h<m_header_size[1]) h = m_header_size[1];

        p_params.beginEdit().size = Vec2d(w,h);
        p_params.endEdit();
    }

    void resize(ImVec2 size) {
        resize(size.x,size.y);
    }

    void resize(Vec2f size) {
        resize(size.x(),size.y());
    }

    inline double width() const {
        return p_params.getValue().size[0];
    }

    inline double height() const {
        return p_params.getValue().size[1];
    }

    inline Vec2d const& getSize() const {
        return p_params.getValue().size;
    }

    inline Vec2d const& getPosition() const {
        return p_params.getValue().position;
    }

    void setPosition(double x,double y) {
        p_params.beginEdit().position = Vec2d(x,y);
        p_params.endEdit();
    }

    void translate(const Vec2d & t) {
        p_params.beginEdit().position += t;
        p_params.endEdit();
    }

    void setPosition(const Vec2d & pos) {
        setPosition(pos[0], pos[1]);
    }

    inline double size_padding_x() {
        return  ed::GetStyle().NodePadding.x + ed::GetStyle().NodePadding.y;
    }

    inline double size_padding_y() {
        return  ed::GetStyle().NodePadding.y + ed::GetStyle().NodePadding.w;
    }

    // inline bool isInContext(const std::string & cid) const {
    //     if (cid.empty()) return true;

    //     auto it=m_params.find(cid);
    //     return it!=m_params.cend();
    // }

    // void getActiveContexts(std::set<std::string> & ctx) {
    //     for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
    //         ctx.insert(it->first);
    //     }
    // }

    void setTag(const std::string & tag) {
        p_tag.setValue(tag);
    }

    void clearTag() {
        p_tag.setValue("");
    }

    const std::string & getTag() {
        return p_tag.getValue();
    }

    virtual void draw(NodeView * fw) = 0;

    Vec2d const& getHeaderSize() const { return m_header_size; }

protected:
    Vec2d m_header_size;
    ed::NodeId m_ID;
    

    BaseNodeGui()
    : p_params(_init("context_params", ""))
    , p_tag(_init("tag",""))
    , m_ID(this) {}
};


// class ExportedPinOwner {
// public:


//     // ------------------------------------------------------------
//     // Generate unique name automatically
//     // ------------------------------------------------------------
//     inline std::string makeUniqueName(const std::string& base) const
//     {
//         if (!nameExists(base))
//             return base;

//         int i = 1;
//         while (true)
//         {
//             std::string candidate = base + "_" + std::to_string(i);
//             if (!nameExists(candidate))
//                 return candidate;
//             ++i;
//         }
//     }

//     virtual bool nameExists(const std::string & n) const = 0;

// };

}


#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/InternalData.h>

namespace assist::visual {


class NodePinGui : public core::InternalData {
public :
    /* This may seems overkill, and it is a bit, but this is allows less invasive code elsewhere.
     * This "shared pointer" approach is justified by the fact that not all pins know all their connections
     * so forced visibility have to be determine on LinkGui creation / destruction,
     * but because some pins can have multiple connection, it is not a simple on/off switch.
     */
    struct Visibility {
        Visibility(bool const& v) : m_is_visible(v) {}
        Visibility& operator=(bool const& v) { m_is_visible = v; return *this; }
        operator bool& () { return m_is_visible; }
        operator bool const& () const { return m_is_visible; }
        bool* operator&() { return &m_is_visible; }
        operator bool() = delete;

        inline void lock() { ++m_connection_count; }
        inline void unlock() {
            if(m_connection_count > 0)
                --m_connection_count;
        }
        inline bool is_forced() const { return m_connection_count > 0; }

    private:
        size_t m_connection_count = 0;
        bool m_is_visible;
    } visibility = true;

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    float draw(NodeView* node, unsigned sz) const {
        if(visibility || visibility.is_forced())
            return do_draw(node, sz);
        return 0.0;
    }

    virtual void get_links(std::vector<LinkGui*> & links) = 0;

protected:
    virtual float do_draw(NodeView * ,unsigned sz) const = 0;
};

struct PinFactoryTag{};

using PinFactory = assist::core::TreeFactory<
    PinFactoryTag,
    std::shared_ptr<NodePinGui>
>;


}

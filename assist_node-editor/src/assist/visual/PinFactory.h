#pragma once

#include "assist/visual/drawing/Links.h"
#include <assist/core/model/Base.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/InternalData.h>

namespace assist::visual {


class NodePinGui : public core::InternalData {
public :
    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    float draw(NodeView* node, unsigned sz) const {
        if(visibility || is_forced_visible)
            return do_draw(node, sz);
        return 0.0;
    }

    virtual void gather_sockets(std::vector<BaseSocket*> & sockets) = 0;

    virtual void get_links(std::vector<LinkGui*> & links) = 0;

    bool is_forced_visible = false;
    bool visibility = true;
protected:
    virtual float do_draw(NodeView * ,unsigned sz) const = 0;
};

struct PinFactoryTag{

    static visual::NodePinGui* defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[PinFactoryTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;
        return NULL;
    }

};

using PinFactory = assist::core::TreeFactory<PinFactoryTag,visual::NodePinGui*>;

}

#pragma once

#include "assist/visual/drawing/Links.h"
#include <assist/core/model/Base.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/InternalData.h>

namespace assist::visual {


class NodePinGui : public core::InternalData {
public :
    enum PinType {
        PIN_INPUT,
        PIN_OUTPUT,
        PIN_INOUT,
        PIN_TASK
    };

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    float draw(NodeView* fw, unsigned sz) {
        if (! isVisible()) return 0.0;
        return do_draw(fw, sz);
    }

    virtual PinType getPinType() = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    virtual void get_links(std::unordered_set<LinkGui*> & links) = 0;

    virtual bool isVisible() const = 0;

    virtual void setVisible(bool ) = 0;

    virtual const char * getName() const = 0;

protected:

    virtual float do_draw(NodeView * ,unsigned sz) = 0;
};

struct PinFactoryTag {

    static visual::NodePinGui* defaultHandler(void * /*data*/, const std::type_info & /*runtime_type*/) {
        // std::cerr << "[PinFactoryTag] : Cannot find handler for type "
                  // << core::helper::NameDecoder::decodeFullName(runtime_type)
                  // << std::endl;
        return NULL;
    }

};

using PinFactory = assist::core::TreeFactory<PinFactoryTag,visual::NodePinGui*>;

}

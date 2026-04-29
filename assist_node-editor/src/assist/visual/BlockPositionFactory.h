#pragma once

#include <assist/core/factory/TreeFactory.h>
#include <assist/core/type/Vec.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <unordered_map>

namespace assist::visual {

struct BlockPositionTag{
    static void defaultHandler(void * , const std::type_info & /*runtime_type*/) {
        // std::cerr << "[BlockPositionFactory] : Cannot find handler for type "
        //           << core::helper::NameDecoder::decodeFullName(runtime_type)
        //           << std::endl;
    }
};

typedef core::TreeFactory<BlockPositionTag, void> BlockPositionFactory;

} // namespace assist::visual

#include <assist/core/factory/TreeFactory.h>
#include <assist/core/type/Vec.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <unordered_map>

namespace assist::visual {

namespace BlockPosition {

struct Offset : public core::InternalData{
    Offset(float x, float y) : offset(x, y) {}

    Vec2f offset;
    operator Vec2f&() {
        return offset;
    }
}; // to be register as an internalData

struct BlockPositionTag{
    static void defaultHandler(void * , const std::type_info & runtime_type) {
        std::cerr << "[BlockPositionFactory] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;
    }
};

typedef core::TreeFactory<BlockPositionTag, void> Factory;

}

} // namespace assist::visual

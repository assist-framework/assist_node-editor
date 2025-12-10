#include <assist/core/factory/TreeFactory.h>
#include <assist/core/type/Vec.h>
#include <unordered_map>

namespace assist::visual {
struct BlockPosition;

namespace BlockPositionFactory {

struct Layout {

    Vec2f get(std::string_view const& node_name, float last_y_offset) {
        auto it = m_offsets.find(node_name);
        if(it != m_offsets.end())
            return it->second;

        m_current_y_offset += last_y_offset + 20;
        return Vec2f(0, m_current_y_offset);
    }

    inline void try_emplace(std::string_view&& node_name, Vec2f&& offset) {
        m_offsets.try_emplace(
            std::forward<std::string_view&&>(node_name),
            std::forward<Vec2f&&>(offset)
        );
    }

private:
    std::unordered_map<std::string_view, Vec2f> m_offsets;
    float m_current_y_offset = 0;
};

struct BlockPositionTag{
    static BlockPositionFactory::Layout defaultHandler(void * , const std::type_info & runtime_type) {
        std::cerr << "[BlockPositionFactory] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return BlockPositionFactory::Layout();
    }
};

typedef core::TreeFactory<BlockPositionTag, Layout> Factory;

template<typename Block_t>
struct Setter {
    friend struct assist::visual::BlockPosition;

    Setter& set(std::string_view && node_name, Vec2f && offset) {
        m_layout.try_emplace(std::forward<std::string_view&&>(node_name), std::forward<Vec2f&&>(offset));

        return *this;
    }

    ~Setter() {
        m_factory->add<Block_t>([](Layout const& layout) {
            return [layout](Block_t*) { // map captured by copy otherwise would be destroyed
                return layout;
            };
        }(m_layout));
    }

    operator int() { return 0; }

private:
    Setter(Factory * factory
    ) : m_factory(factory)
    {}

    Factory * m_factory;
    Layout m_layout;
};

} // namespace BlockFactory

struct BlockPosition : BlockPositionFactory::Factory {
public:
    template<typename Block_t>
    static BlockPositionFactory::Setter<Block_t> block() {
        return BlockPositionFactory::Setter<Block_t>(getRoot());
    }
};

} // namespace assist::visual

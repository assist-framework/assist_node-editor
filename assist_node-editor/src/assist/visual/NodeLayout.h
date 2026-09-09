#pragma once
#include <cstdint>

namespace assist::visual {

enum class FrameNodeLayout : std::uint8_t {
    NoLayout,
    ChildCanvas,
    TreeRoot,
    TreeBranch,
    TreeLeaf
};

}

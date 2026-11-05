#pragma once

#include <assist/visual/NodeLayout.h>

namespace assist::visual {

// Presentation is a view of existing connections, never a change to the
// BlockNode / GroupNode / SofaRoot public proxy interface.
enum class ContainerDrawingMode { Preview, Graph };

constexpr ContainerDrawingMode containerDrawingMode(FrameNodeLayout layout) {
    return layout == FrameNodeLayout::TreeRoot ||
           layout == FrameNodeLayout::TreeBranch ||
           layout == FrameNodeLayout::TreeLeaf
        ? ContainerDrawingMode::Preview
        : ContainerDrawingMode::Graph;
}

constexpr bool showContainerProxyPins(FrameNodeLayout layout, bool expanded,
                                     bool hiddenSofaExports = false) {
    // An expanded preview shows child pins, except exports from descendants
    // hidden under a folded SOFA node. Keep these existing proxies visible.
    return containerDrawingMode(layout) == ContainerDrawingMode::Graph ||
           !expanded || hiddenSofaExports;
}

constexpr bool showContainerInternalLinks(FrameNodeLayout layout, bool expanded) {
    return containerDrawingMode(layout) == ContainerDrawingMode::Graph && expanded;
}

constexpr bool directContainerPreviewLinks(FrameNodeLayout layout, bool expanded) {
    return containerDrawingMode(layout) == ContainerDrawingMode::Preview && expanded;
}

// All containers, including SofaRoot, must pass this same truth table.
static_assert(!showContainerProxyPins(FrameNodeLayout::TreeRoot, true));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, true, true));
static_assert(!showContainerProxyPins(FrameNodeLayout::TreeRoot, true, false));
static_assert(!showContainerProxyPins(FrameNodeLayout::TreeLeaf, true));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, false));
static_assert(!showContainerInternalLinks(FrameNodeLayout::TreeBranch, true));
static_assert(!showContainerInternalLinks(FrameNodeLayout::TreeRoot, false));
static_assert(directContainerPreviewLinks(FrameNodeLayout::TreeRoot, true));
static_assert(!directContainerPreviewLinks(FrameNodeLayout::TreeRoot, false));
static_assert(showContainerProxyPins(FrameNodeLayout::ChildCanvas, true));
static_assert(showContainerProxyPins(FrameNodeLayout::ChildCanvas, false));
static_assert(showContainerInternalLinks(FrameNodeLayout::ChildCanvas, true));
static_assert(!showContainerInternalLinks(FrameNodeLayout::ChildCanvas, false));
static_assert(!directContainerPreviewLinks(FrameNodeLayout::ChildCanvas, true));

} // namespace assist::visual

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
    // Public proxy pins are the persistent interface of a container.  Showing
    // its children must never make connections to the outside disappear: the
    // preview may additionally draw the direct child path, but it does not
    // replace the public endpoint.
    (void)layout;
    (void)expanded;
    (void)hiddenSofaExports;
    return true;
}

constexpr bool showContainerInternalLinks(FrameNodeLayout layout, bool expanded) {
    return containerDrawingMode(layout) == ContainerDrawingMode::Graph && expanded;
}

constexpr bool directContainerPreviewLinks(FrameNodeLayout layout, bool expanded) {
    // TreeView may reveal the children, but cross-boundary links still end on
    // the block's persistent public pins. Bypassing the proxy made a cable
    // disappear whenever its child row switched to the minimalist form.
    (void)layout;
    (void)expanded;
    return false;
}

// All containers, including SofaRoot, must pass this same truth table.
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, true));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, true, true));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, true, false));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeLeaf, true));
static_assert(showContainerProxyPins(FrameNodeLayout::TreeRoot, false));
static_assert(!showContainerInternalLinks(FrameNodeLayout::TreeBranch, true));
static_assert(!showContainerInternalLinks(FrameNodeLayout::TreeRoot, false));
static_assert(!directContainerPreviewLinks(FrameNodeLayout::TreeRoot, true));
static_assert(!directContainerPreviewLinks(FrameNodeLayout::TreeRoot, false));
static_assert(showContainerProxyPins(FrameNodeLayout::ChildCanvas, true));
static_assert(showContainerProxyPins(FrameNodeLayout::ChildCanvas, false));
static_assert(showContainerInternalLinks(FrameNodeLayout::ChildCanvas, true));
static_assert(!showContainerInternalLinks(FrameNodeLayout::ChildCanvas, false));
static_assert(!directContainerPreviewLinks(FrameNodeLayout::ChildCanvas, true));

} // namespace assist::visual

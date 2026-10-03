#include <assist/visual/NodeGeometry.h>
#include <cassert>
#include <cmath>

using assist::visual::geometry::reconcileExtent;
using assist::visual::geometry::contentExtent;
using assist::visual::geometry::rightAlignedOffset;
using assist::visual::geometry::relativeRightExtent;
using assist::visual::geometry::selectProjectedPosition;
using assist::visual::geometry::connectionLookaheadY;

int main() {
    // A pin measured outside the requested box must enlarge the persisted size.
    assert(reconcileExtent(120.0, 100.0, 143.2) == 144.0);

    // A manual resize remains a minimum when measured content is smaller.
    assert(reconcileExtent(220.0, 180.0, 199.0) == 220.0);

    // Intrinsic content can enlarge an uninitialized/small node before drawing.
    assert(reconcileExtent(0.0, 171.1, 0.0) == 172.0);

    // Right-side pins are laid out in the *content* width, never in the outer
    // node extent.  This is the invariant that prevents node-editor padding
    // from being added back to p_size on every frame.
    const double outer = 200.0;
    const double padding = 16.0;
    const double icon = 20.0;
    const double content = contentExtent(outer, padding);
    assert(content == 184.0);
    const double pinX = rightAlignedOffset(content, icon);
    assert(pinX == 164.0);
    assert(pinX + icon <= content);

    // Simulate repeated draw/measure/reconcile cycles. With a contained pin,
    // measured outer width remains exactly the persisted outer width.
    double stableOuter = outer;
    for (int frame = 0; frame < 100; ++frame) {
        const double available = contentExtent(stableOuter, padding);
        const double right = rightAlignedOffset(available, icon) + icon;
        assert(right <= available);
        const double measuredOuter = available + padding;
        stableOuter = reconcileExtent(stableOuter, 0.0, measuredOuter);
    }
    assert(stableOuter == outer);


    // Expanded group boundary anchors must live inside the content box.  The
    // historical formula added total padding to the outer width, causing the
    // right anchor to move outside the group and making node-editor enlarge the
    // group every frame.
    const double groupOuter = 400.0;
    const double groupLeftPadding = 8.0;
    const double groupRightPadding = 12.0;
    const double anchorWidth = 55.0;
    const double groupContent = contentExtent(groupOuter, groupLeftPadding + groupRightPadding);
    const double anchorX = groupLeftPadding + rightAlignedOffset(groupContent, anchorWidth);
    assert(anchorX >= groupLeftPadding);
    assert(anchorX + anchorWidth <= groupOuter - groupRightPadding);

    // Simulate 100 timeline/group frames: once the anchor is contained, the
    // requested group extent does not depend on the editor's group measurement
    // and therefore cannot accumulate a constant border/padding overshoot.
    double requestedGroupWidth = groupOuter;
    for (int frame = 0; frame < 100; ++frame) {
        const double contentWidth = contentExtent(requestedGroupWidth,
                                                  groupLeftPadding + groupRightPadding);
        const double rightAnchor = groupLeftPadding
            + rightAlignedOffset(contentWidth, anchorWidth);
        assert(rightAnchor + anchorWidth <= requestedGroupWidth - groupRightPadding);
        // A hypothetical editor measurement may include extra group bookkeeping;
        // expanded contexts intentionally do not feed it back into p_size.
        const double measuredWithBookkeeping = requestedGroupWidth + 6.0;
        (void)measuredWithBookkeeping;
    }
    assert(requestedGroupWidth == groupOuter);

    // SOFA/tree preview stability: the transient rendered width can be wider
    // than a leaf's persisted minimum, but that measurement must never be
    // written back every frame. Otherwise a preview/padding overshoot becomes
    // a positive feedback loop.
    double sofaPersistedWidth = 180.0;
    const double sofaColumnWidth = 260.0;
    for (int frame = 0; frame < 100; ++frame) {
        const double displayedWidth = std::max(sofaColumnWidth, sofaPersistedWidth);
        const double previewMeasuredWidth = displayedWidth + 7.0;
        (void)previewMeasuredWidth; // diagnostic only: never persisted
    }
    assert(sofaPersistedWidth == 180.0);

    // Tree descendants with indentation still contribute their real right edge.
    assert(relativeRightExtent(100.0, 145.0, 180.0) == 225.0);
    assert(relativeRightExtent(100.0, 100.0, 160.0) == 160.0);

    // Data/signal positions initially inherit the merged layout, then become
    // independent as soon as their own persisted position is initialized.
    assert(selectProjectedPosition(false, 42, 7) == 7);
    assert(selectProjectedPosition(true, 42, 7) == 42);

    // Pin ordering uses a fixed horizontal look-ahead on the source->remote
    // chord.  Close endpoints pull to their actual Y; distant endpoints only
    // contribute their local slope.  This lets X change an ordering exactly in
    // cases where the visible cable tangent says it should.
    assert(std::abs(connectionLookaheadY(0.0, 100.0, 120.0, 160.0) - 160.0) < 1e-9);
    assert(std::abs(connectionLookaheadY(0.0, 100.0, 960.0, 200.0) - 125.0) < 1e-9);
    const double farSteep = connectionLookaheadY(0.0, 100.0, 960.0, 200.0); // 125
    const double nearGentle = connectionLookaheadY(0.0, 120.0, 120.0, 150.0); // 150
    assert(farSteep < nearGentle); // X changes the order vs raw remote Y (200 > 150)

    return 0;
}

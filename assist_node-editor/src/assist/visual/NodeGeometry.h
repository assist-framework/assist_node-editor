#pragma once

#include <algorithm>
#include <cmath>

namespace assist::visual::geometry {

/// Reconcile an ASSIST-persisted extent with both the requested minimum and
/// the size actually measured by the canvas backend.  The result is deliberately
/// monotonic: rendering must never be larger than the size saved by ASSIST.
inline double reconcileExtent(double persisted, double minimum, double measured) {
    return std::ceil(std::max({0.0, persisted, minimum, measured}));
}

/// Compute the right edge of a rendered tree item relative to the tree root.
/// Used by tree decoration code so hierarchy indentation cannot make the
/// enclosing rectangle stop before an actual node edge.
inline double relativeRightExtent(double rootX, double nodeX, double nodeWidth) {
    return std::max(0.0, nodeX - rootX + nodeWidth);
}

/// Convert an outer node width (the extent persisted by ASSIST and reported by
/// canvas backend) to the width available to ImGui contents.  Pins must be
/// laid out inside this extent; placing a right pin at outerWidth feeds the
/// node-editor padding back into the next measured size and makes the node grow
/// every frame.
inline double contentExtent(double outer, double horizontalPadding) {
    return std::max(1.0, outer - std::max(0.0, horizontalPadding));
}

/// Right-align an item inside a content extent without letting its right edge
/// cross the node's content box.
inline double rightAlignedOffset(double contentWidth, double itemWidth) {
    return std::max(0.0, contentWidth - std::max(0.0, itemWidth));
}

/// Select a projection-specific position, falling back to the historical
/// merged position until that projection has been moved at least once.
template<class T>
inline T selectProjectedPosition(bool initialized, const T& projected, const T& merged) {
    return initialized ? projected : merged;
}

/// Return the vertical coordinate reached by the straight source->remote chord
/// after a fixed horizontal look-ahead from the local pin.  This is a compact
/// proxy for the cable's visible departure slope: nearby endpoints pull fully
/// toward their Y, while very distant endpoints influence ordering only through
/// their local slope.  Using canvas coordinates makes the criterion zoom-invariant.
inline double connectionLookaheadY(double localX, double localY,
                                   double remoteX, double remoteY,
                                   double horizontalLookahead = 240.0) {
    const double dx = std::abs(remoteX - localX);
    if (!std::isfinite(localX) || !std::isfinite(localY)
        || !std::isfinite(remoteX) || !std::isfinite(remoteY))
        return localY;
    if (dx <= 1e-9) return remoteY;
    const double t = std::clamp(std::max(0.0, horizontalLookahead) / dx, 0.0, 1.0);
    return localY + (remoteY - localY) * t;
}

} // namespace assist::visual::geometry

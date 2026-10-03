#pragma once

#include <assist/visual/gui/NodeView.h>

namespace assist::visual {

/// Compatibility wrapper kept for source users of the former split GUI.
/// The implementation now lives entirely in NodeView; this class simply opens
/// the unified editor in split mode and is intentionally no longer registered
/// as a separate CustomGUI.
class SplitNodeView : public NodeView {
public:
    static const char* getDescription() {
        return "Compatibility wrapper for NodeView split data/signals mode.";
    }

    SplitNodeView() {
        d_data_view.setValue(true);
        d_signal_view.setValue(true);
    }
};

} // namespace assist::visual

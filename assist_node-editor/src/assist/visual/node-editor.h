#pragma once

#include <config.h>

#include <utilities/widgets.h>
#include <utilities/drawing.h>

//#include <imgui_node_editor_internal.h>
#undef IMGUI_DEFINE_MATH_OPERATORS

#pragma GCC diagnostic push
#pragma GCC system_header
#include <imgui_node_editor_internal.inl>
#pragma GCC diagnostic pop

namespace ed = ax::NodeEditor;


#pragma once

# define HAVE_GLFW3 1
# define HAVE_OPENGL 1

#define ImGuiKey_ ImGuiKey

enum ImGuiKey : int;
struct ImVec2;

namespace ImGui {

bool IsKeyPressed(int key, bool repeat = true);

}


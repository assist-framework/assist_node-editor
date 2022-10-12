#pragma once

# define HAVE_GLFW3 1
# define HAVE_OPENGL 1

//#ifdef IMGUI_USER_CONFIG

#define ImGuiKey_ ImGuiKey

enum ImGuiKey : int;
struct ImVec2;

typedef int ImGuiColorEditFlags;
extern ImGuiColorEditFlags ImGuiColorEditFlags_RGB;
extern ImGuiColorEditFlags ImGuiColorEditFlags_HSV;
extern ImGuiColorEditFlags ImGuiColorEditFlags_HEX;

namespace ImGui {

bool IsKeyPressed(int key, bool repeat = true);

void BeginHorizontal(const char* str_id);

void BeginHorizontal(const char* str_id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

void BeginHorizontal(const void* ptr_id);

void BeginHorizontal(const void* ptr_id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

void BeginHorizontal(int id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

void EndHorizontal();

void BeginVertical(const char* str_id);

void BeginVertical(const char* str_id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

void BeginVertical(const void* ptr_id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

void BeginVertical(int id, const ImVec2& size/* = ImVec2(0, 0)*/, float align = -1);

int GetContentRegionAvailWidth();

void EndVertical();

void Spring(float weight = 1.0f, float spacing = -1.0f);

}

//#endif

#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void MultiplexLinkPinInput::drawIcon() {
    ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (ImGui::IsRectVisible(size)) {
       ImVec2 cursorPos = ImGui::GetCursorScreenPos();
       ImDrawList* drawList = ImGui::GetWindowDrawList();

       ImRect rect(cursorPos, cursorPos + size);

       int alpha = VALID_ALPHA;
       ImColor color = type_to_color(m_owner->getOwnerTypeInfo(), alpha);

        PinIcon::drawMuxLink(drawList,rect,color,INPUT);
    }
}

void MultiplexSignalPinInput::drawIcon() {
    ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (ImGui::IsRectVisible(size)) {
       ImVec2 cursorPos = ImGui::GetCursorScreenPos();
       ImDrawList* drawList = ImGui::GetWindowDrawList();

       ImRect rect(cursorPos, cursorPos + size);

       int alpha = VALID_ALPHA;
       ImColor color = type_to_color(m_owner->getOwnerTypeInfo(), alpha);

       PinIcon::drawMuxSignal(drawList,rect,color,INPUT);
    }
}


void MultiplexLinkPinOutput::drawIcon() {
    ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (ImGui::IsRectVisible(size)) {
       ImVec2 cursorPos = ImGui::GetCursorScreenPos();
       ImDrawList* drawList = ImGui::GetWindowDrawList();

       ImRect rect(cursorPos, cursorPos + size);

       int alpha = VALID_ALPHA;
       ImColor color = type_to_color(m_owner->getOwnerTypeInfo(), alpha);

       PinIcon::drawMuxLink(drawList,rect,color,OUTPUT);
    }
}

void MultiplexSignalPinOutput::drawIcon() {
    ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (ImGui::IsRectVisible(size)) {
       ImVec2 cursorPos = ImGui::GetCursorScreenPos();
       ImDrawList* drawList = ImGui::GetWindowDrawList();

       ImRect rect(cursorPos, cursorPos + size);

       int alpha = VALID_ALPHA;
       ImColor color = type_to_color(m_owner->getOwnerTypeInfo(), alpha);

       PinIcon::drawMuxSignal(drawList,rect,color,OUTPUT);
    }
}

}


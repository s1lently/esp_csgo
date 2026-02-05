#pragma once
#include "imgui/imgui.h"

inline void RenderHelloWindow() {
    ImGui::SetNextWindowSize(ImVec2(320.0f, 180.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(50.0f, 50.0f), ImGuiCond_FirstUseEver);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;

    if (ImGui::Begin("CS2 Overlay", nullptr, flags)) {
        ImGui::TextUnformatted("Hello, world!");
    }
    ImGui::End();
}



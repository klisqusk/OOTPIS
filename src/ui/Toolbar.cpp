#include "Toolbar.hpp"

namespace ui {

bool Toolbar::render(Tool &currentTool) {
  bool toolChanged = false;

  const ImGuiIO &io = ImGui::GetIO();
  const float panelHeight = 92.f;
  ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, panelHeight), ImGuiCond_Always);

  ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                           ImGuiWindowFlags_NoResize |
                           ImGuiWindowFlags_NoMove |
                           ImGuiWindowFlags_NoCollapse |
                           ImGuiWindowFlags_NoScrollbar |
                           ImGuiWindowFlags_NoScrollWithMouse;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.f, 14.f));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.f, 8.f));
  ImGui::Begin("Лента инструментов", nullptr, flags);

  ImGui::TextUnformatted("Инструменты");
  ImGui::Separator();

  struct ToolButton {
    const char *label;
    Tool tool;
  };

  const ToolButton buttons[] = {
      {"Выбор", Tool::Select},         {"Прямоугольник", Tool::Rectangle},
      {"Треугольник", Tool::Triangle}, {"Шестиугольник", Tool::Hexagon},
      {"Ромб", Tool::Rhombus},         {"Трапеция", Tool::Trapezoid},
      {"Круг", Tool::Circle},
  };

  const float buttonWidth = 155.f;
  const float buttonHeight = 34.f;

  for (int i = 0; i < static_cast<int>(sizeof(buttons) / sizeof(buttons[0])); ++i) {
    const bool isActive = (currentTool == buttons[i].tool);
    if (isActive) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
    }

    if (ImGui::Button(buttons[i].label, ImVec2(buttonWidth, buttonHeight))) {
      if (!isActive) {
        currentTool = buttons[i].tool;
        toolChanged = true;
      }
    }

    if (isActive) {
      ImGui::PopStyleColor(2);
    }

    if (i + 1 < static_cast<int>(sizeof(buttons) / sizeof(buttons[0]))) {
      ImGui::SameLine();
    }
  }

  ImGui::End();
  ImGui::PopStyleVar(2);
  return toolChanged;
}

} // namespace ui

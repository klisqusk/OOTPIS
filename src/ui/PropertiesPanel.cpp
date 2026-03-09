#include "PropertiesPanel.hpp"
#include "core/Figures.hpp"
#include <algorithm>
#include <cstdio>
#include <string>

namespace ui {

bool PropertiesPanel::render(core::Scene &scene, core::Viewport &viewport) {
  core::Figure *selectedFigure = scene.getSelectedFigure();
  bool fitRequested = false;
  static bool isCollapsed = false;

  const ImGuiIO &io = ImGui::GetIO();
  const float collapsedHeight = 48.f;
  const float expandedHeight = 220.f;
  const float panelHeight = isCollapsed ? collapsedHeight : expandedHeight;

  ImGui::SetNextWindowPos(ImVec2(12.f, io.DisplaySize.y - panelHeight - 12.f), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x - 24.f, panelHeight), ImGuiCond_Always);

  ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
                           ImGuiWindowFlags_NoMove |
                           ImGuiWindowFlags_NoCollapse |
                           ImGuiWindowFlags_NoBringToFrontOnFocus;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.f, 12.f));
  ImGui::Begin("Пульт параметров", nullptr, flags);

  ImGui::TextUnformatted("Пульт управления сценой и выбранной фигурой");
  ImGui::SameLine();
  ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 130.f);
  if (ImGui::Button(isCollapsed ? "Развернуть" : "Свернуть", ImVec2(110.f, 0.f))) {
    isCollapsed = !isCollapsed;
  }

  if (isCollapsed) {
    ImGui::End();
    ImGui::PopStyleVar();
    return fitRequested;
  }

  ImGui::Separator();

  const float leftWidth = 260.f;
  ImGui::BeginChild("scene_controls", ImVec2(leftWidth, 0), true);
  ImGui::TextUnformatted("Сцена");

  float origin[2] = {viewport.worldOrigin.x, viewport.worldOrigin.y};
  if (ImGui::DragFloat2("Смещение вида", origin, 1.0f)) {
    viewport.worldOrigin.x = origin[0];
    viewport.worldOrigin.y = origin[1];
  }
  if (ImGui::Button("Вернуть вид к (0;0)", ImVec2(-1.f, 0.f))) {
    viewport.worldOrigin = sf::Vector2f(0.f, 0.f);
  }

  float zoomPct = viewport.zoom * 100.f;
  if (ImGui::DragFloat("Масштаб, %", &zoomPct, 5.0f, 5.0f, 5000.0f, "%.0f")) {
    float oldZoom = viewport.zoom;
    viewport.zoom = std::clamp(zoomPct / 100.f, 0.05f, 50.f);
    sf::Vector2f screenCenter(io.DisplaySize.x / 2.f, io.DisplaySize.y / 2.f);
    sf::Vector2f worldPoint = (screenCenter - viewport.worldOrigin) / oldZoom;
    viewport.worldOrigin = screenCenter - worldPoint * viewport.zoom;
  }

  if (ImGui::Button("Подогнать всё в окно", ImVec2(-1.f, 0.f))) {
    fitRequested = true;
  }

  ImGui::Separator();
  ImGui::TextUnformatted("Начало координат");
  if (!scene.customOriginActive) {
    ImGui::TextDisabled("Глобальное начало: (0; 0)");
  } else {
    ImGui::TextUnformatted("Пользовательская точка активна");
    float custOrigin[2] = {scene.customOriginPos.x, scene.customOriginPos.y};
    ImGui::InputFloat2("Координаты", custOrigin, "%.1f", ImGuiInputTextFlags_ReadOnly);
    if (ImGui::Button("Сбросить точку", ImVec2(-1.f, 0.f))) {
      scene.resetCustomOrigin();
    }
  }
  ImGui::Checkbox("Показывать поверх фигур", &m_drawOriginsOverFigures);
  ImGui::EndChild();

  ImGui::SameLine();

  ImGui::BeginChild("figure_controls", ImVec2(0, 0), true);
  if (!selectedFigure) {
    ImGui::TextUnformatted("Фигура не выбрана");
    ImGui::Separator();
    ImGui::TextWrapped("Выберите объект инструментом «Выбор», чтобы увидеть его параметры.");
    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleVar();
    return fitRequested;
  }

  ImGui::TextUnformatted("Свойства фигуры");
  ImGui::Separator();

  float anchor[2] = {selectedFigure->anchor.x, selectedFigure->anchor.y};
  ImGui::Checkbox("Фиксировать якорь", &m_lockAnchor);
  if (ImGui::DragFloat2("Якорная точка", anchor, 1.0f)) {
    if (m_lockAnchor) {
      selectedFigure->anchor = sf::Vector2f(anchor[0], anchor[1]);
    } else {
      selectedFigure->setAnchorKeepAbsolute(sf::Vector2f(anchor[0], anchor[1]));
    }
  }
  ImGui::SameLine();
  if (ImGui::Button("Сбросить якорь")) {
    selectedFigure->resetAnchor();
  }

  float fill[4] = {
      selectedFigure->fillColor.r / 255.f, selectedFigure->fillColor.g / 255.f,
      selectedFigure->fillColor.b / 255.f, selectedFigure->fillColor.a / 255.f};
  ImGui::ColorEdit4("Цвет заливки", fill);
  selectedFigure->fillColor.r = static_cast<sf::Uint8>(fill[0] * 255.f);
  selectedFigure->fillColor.g = static_cast<sf::Uint8>(fill[1] * 255.f);
  selectedFigure->fillColor.b = static_cast<sf::Uint8>(fill[2] * 255.f);
  selectedFigure->fillColor.a = static_cast<sf::Uint8>(fill[3] * 255.f);

  float rotation = selectedFigure->rotationAngle;
  if (ImGui::DragFloat("Поворот, градусы", &rotation, 1.0f, -360.0f, 360.0f, "%.1f")) {
    selectedFigure->rotationAngle = rotation;
  }
  ImGui::SameLine();
  if (ImGui::Button("Сбросить поворот")) {
    selectedFigure->rotationAngle = 0.f;
  }

  ImGui::Checkbox("Сохранять пропорции", &m_lockProportions);
  float scalePct[2] = {selectedFigure->scale.x * 100.f, selectedFigure->scale.y * 100.f};
  if (ImGui::DragFloat2("Масштаб фигуры, %", scalePct, 1.0f, 1.0f, 10000.f, "%.1f")) {
    if (m_lockProportions) {
      if (scalePct[0] != selectedFigure->scale.x * 100.f) {
        scalePct[1] = scalePct[0];
      } else if (scalePct[1] != selectedFigure->scale.y * 100.f) {
        scalePct[0] = scalePct[1];
      }
    }
    selectedFigure->scale.x = scalePct[0] / 100.f;
    selectedFigure->scale.y = scalePct[1] / 100.f;
  }
  ImGui::SameLine();
  if (ImGui::Button("Сбросить масштаб")) {
    selectedFigure->scale = sf::Vector2f(1.f, 1.f);
  }
  ImGui::SameLine();
  if (ImGui::Button("Применить масштаб")) {
    selectedFigure->applyScale();
  }

  if (!selectedFigure->edges.empty()) {
    ImGui::Separator();
    if (ImGui::TreeNodeEx("Грани", ImGuiTreeNodeFlags_DefaultOpen)) {
      if (selectedFigure->hasUniformEdge()) {
        float width = selectedFigure->edges[0].width;
        float edgeColor[4] = {
            selectedFigure->edges[0].color.r / 255.f,
            selectedFigure->edges[0].color.g / 255.f,
            selectedFigure->edges[0].color.b / 255.f,
            selectedFigure->edges[0].color.a / 255.f};
        if (ImGui::DragFloat("Толщина контура", &width, 0.5f, 0.f, 100.f, "%.1f")) {
          for (auto &edge : selectedFigure->edges)
            edge.width = width;
        }
        if (ImGui::ColorEdit4("Цвет контура", edgeColor)) {
          sf::Color c(static_cast<sf::Uint8>(edgeColor[0] * 255.f),
                      static_cast<sf::Uint8>(edgeColor[1] * 255.f),
                      static_cast<sf::Uint8>(edgeColor[2] * 255.f),
                      static_cast<sf::Uint8>(edgeColor[3] * 255.f));
          for (auto &edge : selectedFigure->edges)
            edge.color = c;
        }
      } else {
        for (size_t i = 0; i < selectedFigure->edges.size(); ++i) {
          ImGui::PushID(static_cast<int>(i));
          std::string name = "Грань " + std::to_string(i + 1);
          if (ImGui::TreeNode(name.c_str())) {
            ImGui::DragFloat("Толщина", &selectedFigure->edges[i].width, 0.5f, 0.f, 100.f, "%.1f");
            float edgeColor[4] = {
                selectedFigure->edges[i].color.r / 255.f,
                selectedFigure->edges[i].color.g / 255.f,
                selectedFigure->edges[i].color.b / 255.f,
                selectedFigure->edges[i].color.a / 255.f};
            if (ImGui::ColorEdit4("Цвет", edgeColor)) {
              selectedFigure->edges[i].color = sf::Color(
                  static_cast<sf::Uint8>(edgeColor[0] * 255.f),
                  static_cast<sf::Uint8>(edgeColor[1] * 255.f),
                  static_cast<sf::Uint8>(edgeColor[2] * 255.f),
                  static_cast<sf::Uint8>(edgeColor[3] * 255.f));
            }
            ImGui::TreePop();
          }
          ImGui::PopID();
        }
      }
      ImGui::TreePop();
    }
  }

  ImGui::EndChild();
  ImGui::End();
  ImGui::PopStyleVar();
  return fitRequested;
}

} // namespace ui

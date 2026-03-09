#include "PropertiesPanel.hpp"
#include "core/Figures.hpp"
#include <algorithm>

namespace ui {

bool PropertiesPanel::render(core::Scene &scene, core::Viewport &viewport) {
  core::Figure *selectedFigure = scene.getSelectedFigure();
  bool fitRequested = false;

  const float margin = 16.f;
  const float height = 292.f;
  ImGui::SetNextWindowPos(
      ImVec2(margin, ImGui::GetIO().DisplaySize.y - height - margin),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(ImGui::GetIO().DisplaySize.x - margin * 2.f, height),
      ImGuiCond_Always);

  ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                           ImGuiWindowFlags_NoCollapse;

  ImGui::Begin("Панель параметров", nullptr, flags);
  ImGui::TextUnformatted("Пульт управления сценой и выбранной фигурой");
  ImGui::Separator();

  ImGui::BeginChild("Сцена", ImVec2(300.f, 0), true);
  ImGui::TextUnformatted("Сцена");
  ImGui::Separator();

  float origin[2] = {viewport.worldOrigin.x, viewport.worldOrigin.y};
  if (ImGui::DragFloat2("Смещение вида", origin, 1.0f, -100000.f, 100000.f,
                        "%.1f")) {
    viewport.worldOrigin.x = origin[0];
    viewport.worldOrigin.y = origin[1];
  }

  if (ImGui::Button("Вернуть вид к (0;0)", ImVec2(-1.f, 0.f))) {
    viewport.worldOrigin = sf::Vector2f(0.f, 0.f);
  }

  float zoomPct = viewport.zoom * 100.f;
  if (ImGui::DragFloat("Масштаб, %", &zoomPct, 5.0f, 5.0f, 5000.0f,
                       "%.0f")) {
    float oldZoom = viewport.zoom;
    viewport.zoom = std::clamp(zoomPct / 100.f, 0.05f, 50.f);
    sf::Vector2f screenCenter(ImGui::GetIO().DisplaySize.x / 2.f,
                              ImGui::GetIO().DisplaySize.y / 2.f);
    sf::Vector2f worldPoint = (screenCenter - viewport.worldOrigin) / oldZoom;
    viewport.worldOrigin = screenCenter - worldPoint * viewport.zoom;
  }

  if (ImGui::Button("Подогнать всё в окно", ImVec2(-1.f, 0.f))) {
    fitRequested = true;
  }

  ImGui::Separator();
  ImGui::TextUnformatted("Начало координат");
  if (!scene.customOriginActive) {
    ImGui::TextDisabled("Используется глобальная точка (0;0)");
  } else {
    ImGui::Text("Пользовательская точка: %.1f ; %.1f", scene.customOriginPos.x,
                scene.customOriginPos.y);
    if (ImGui::Button("Сбросить пользовательскую точку", ImVec2(-1.f, 0.f))) {
      scene.resetCustomOrigin();
    }
  }
  ImGui::Checkbox("Показывать поверх фигур", &m_drawOriginsOverFigures);
  ImGui::EndChild();

  ImGui::SameLine();

  ImGui::BeginChild("Фигура", ImVec2(0, 0), true);
  if (!selectedFigure) {
    ImGui::TextUnformatted("Фигура не выбрана");
    ImGui::Separator();
    ImGui::TextDisabled("Выберите объект инструментом «Выбор», чтобы увидеть его параметры.");
    ImGui::EndChild();
    ImGui::End();
    return fitRequested;
  }

  ImGui::TextUnformatted("Выбранная фигура");
  ImGui::Separator();

  ImGui::Columns(2, "Колонки свойств", false);

  ImGui::TextUnformatted("Положение и трансформация");
  ImGui::Separator();
  ImGui::Checkbox("Фиксировать якорь относительно фигуры", &m_lockAnchor);

  float anchor[2] = {selectedFigure->anchor.x, selectedFigure->anchor.y};
  if (ImGui::DragFloat2("Якорь", anchor, 1.0f, -100000.f, 100000.f, "%.1f")) {
    if (m_lockAnchor) {
      selectedFigure->anchor = sf::Vector2f(anchor[0], anchor[1]);
    } else {
      selectedFigure->setAnchorKeepAbsolute(sf::Vector2f(anchor[0], anchor[1]));
    }
  }

  if (ImGui::Button("Сбросить якорь", ImVec2(-1.f, 0.f))) {
    selectedFigure->resetAnchor();
  }

  float rotation = selectedFigure->rotationAngle;
  if (ImGui::DragFloat("Поворот, градусы", &rotation, 1.0f, -360.0f, 360.0f,
                       "%.1f")) {
    selectedFigure->rotationAngle = rotation;
  }

  if (ImGui::Button("Сбросить поворот", ImVec2(-1.f, 0.f))) {
    selectedFigure->rotationAngle = 0.f;
  }

  ImGui::Checkbox("Сохранять пропорции", &m_lockProportions);
  float scalePct[2] = {selectedFigure->scale.x * 100.f,
                       selectedFigure->scale.y * 100.f};
  if (ImGui::DragFloat2("Масштаб X/Y, %", scalePct, 1.0f, 1.0f, 10000.f,
                        "%.1f")) {
    if (m_lockProportions) {
      if (scalePct[0] != selectedFigure->scale.x * 100.f)
        scalePct[1] = scalePct[0];
      else if (scalePct[1] != selectedFigure->scale.y * 100.f)
        scalePct[0] = scalePct[1];
    }
    selectedFigure->scale.x = scalePct[0] / 100.f;
    selectedFigure->scale.y = scalePct[1] / 100.f;
  }

  if (ImGui::Button("Сбросить масштаб", ImVec2(-1.f, 0.f))) {
    selectedFigure->scale = sf::Vector2f(1.f, 1.f);
  }
  if (ImGui::Button("Применить масштаб", ImVec2(-1.f, 0.f))) {
    selectedFigure->applyScale();
  }

  sf::FloatRect bounds = selectedFigure->getBoundingBox();
  ImGui::TextDisabled("ЛВ угол: %.1f ; %.1f", bounds.left, bounds.top);
  ImGui::TextDisabled("ПН угол: %.1f ; %.1f", bounds.left + bounds.width,
                      bounds.top + bounds.height);

  ImGui::NextColumn();

  ImGui::TextUnformatted("Оформление и грани");
  ImGui::Separator();

  float fill[4] = {
      selectedFigure->fillColor.r / 255.f, selectedFigure->fillColor.g / 255.f,
      selectedFigure->fillColor.b / 255.f, selectedFigure->fillColor.a / 255.f};
  if (ImGui::ColorEdit4("Цвет заливки", fill)) {
    selectedFigure->fillColor.r = static_cast<sf::Uint8>(fill[0] * 255.f);
    selectedFigure->fillColor.g = static_cast<sf::Uint8>(fill[1] * 255.f);
    selectedFigure->fillColor.b = static_cast<sf::Uint8>(fill[2] * 255.f);
    selectedFigure->fillColor.a = static_cast<sf::Uint8>(fill[3] * 255.f);
  }

  bool hasLengths = selectedFigure->hasSideLengths();
  if (selectedFigure->hasUniformEdge() && !selectedFigure->edges.empty()) {
    float width = selectedFigure->edges[0].width;
    if (ImGui::DragFloat("Толщина контура", &width, 0.5f, 0.f, 100.f,
                         "%.1f")) {
      for (auto &edge : selectedFigure->edges)
        edge.width = width;
    }

    float eCol[4] = {selectedFigure->edges[0].color.r / 255.f,
                     selectedFigure->edges[0].color.g / 255.f,
                     selectedFigure->edges[0].color.b / 255.f,
                     selectedFigure->edges[0].color.a / 255.f};
    if (ImGui::ColorEdit4("Цвет контура", eCol)) {
      for (auto &edge : selectedFigure->edges) {
        edge.color.r = static_cast<sf::Uint8>(eCol[0] * 255.f);
        edge.color.g = static_cast<sf::Uint8>(eCol[1] * 255.f);
        edge.color.b = static_cast<sf::Uint8>(eCol[2] * 255.f);
        edge.color.a = static_cast<sf::Uint8>(eCol[3] * 255.f);
      }
    }
  } else if (!selectedFigure->edges.empty()) {
    auto actualLengths = hasLengths ? selectedFigure->getSideLengths()
                                    : std::vector<float>();
    auto &lockedSides = selectedFigure->lockedSides;
    auto &lockedLengths = selectedFigure->lockedLengths;

    if (lockedSides.size() != selectedFigure->edges.size()) {
      lockedSides.resize(selectedFigure->edges.size(), false);
      lockedLengths.resize(selectedFigure->edges.size(), 1.0f);
      for (size_t i = 0; i < actualLengths.size() && i < lockedLengths.size();
           ++i) {
        lockedLengths[i] = actualLengths[i];
      }
    }

    std::vector<float> displayLengths = actualLengths;
    for (size_t i = 0; i < displayLengths.size(); ++i) {
      if (lockedSides[i])
        displayLengths[i] = lockedLengths[i];
    }

    bool anyLengthChanged = false;
    if (ImGui::BeginTable("Грани", hasLengths ? 5 : 4,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_SizingStretchProp)) {
      ImGui::TableSetupColumn("Грань");
      if (hasLengths)
        ImGui::TableSetupColumn("Длина");
      ImGui::TableSetupColumn("Толщина");
      ImGui::TableSetupColumn("Цвет");
      ImGui::TableSetupColumn("Фиксация");
      ImGui::TableHeadersRow();

      for (size_t i = 0; i < selectedFigure->edges.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(selectedFigure->getSideName(static_cast<int>(i)));

        int col = 1;
        if (hasLengths && i < displayLengths.size()) {
          ImGui::TableSetColumnIndex(col++);
          ImGui::SetNextItemWidth(-1.f);
          if (ImGui::InputFloat("##len", &displayLengths[i], 1.f, 10.f, "%.1f",
                                ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (displayLengths[i] < 1.f)
              displayLengths[i] = 1.f;
            if (lockedSides[i])
              lockedLengths[i] = displayLengths[i];
            anyLengthChanged = true;
          }
        }

        ImGui::TableSetColumnIndex(col++);
        float width = selectedFigure->edges[i].width;
        ImGui::SetNextItemWidth(-1.f);
        if (ImGui::DragFloat("##w", &width, 0.5f, 0.f, 100.f, "%.1f")) {
          selectedFigure->edges[i].width = width;
        }

        ImGui::TableSetColumnIndex(col++);
        float eCol[4] = {selectedFigure->edges[i].color.r / 255.f,
                         selectedFigure->edges[i].color.g / 255.f,
                         selectedFigure->edges[i].color.b / 255.f,
                         selectedFigure->edges[i].color.a / 255.f};
        if (ImGui::ColorEdit4("##c", eCol,
                              ImGuiColorEditFlags_NoInputs |
                                  ImGuiColorEditFlags_NoLabel)) {
          selectedFigure->edges[i].color.r = static_cast<sf::Uint8>(eCol[0] * 255.f);
          selectedFigure->edges[i].color.g = static_cast<sf::Uint8>(eCol[1] * 255.f);
          selectedFigure->edges[i].color.b = static_cast<sf::Uint8>(eCol[2] * 255.f);
          selectedFigure->edges[i].color.a = static_cast<sf::Uint8>(eCol[3] * 255.f);
        }

        ImGui::TableSetColumnIndex(col);
        bool isLocked = hasLengths && i < lockedSides.size() ? lockedSides[i] : false;
        if (hasLengths && i < lockedSides.size()) {
          if (ImGui::Checkbox("##lock", &isLocked)) {
            lockedSides[i] = isLocked;
            if (isLocked)
              lockedLengths[i] = displayLengths[i];
          }
        } else {
          ImGui::TextDisabled("—");
        }
        ImGui::PopID();
      }
      ImGui::EndTable();
    }

    if (anyLengthChanged) {
      selectedFigure->applyScale();
      bool anyLockedNow = false;
      for (bool l : selectedFigure->lockedSides)
        if (l)
          anyLockedNow = true;
      if (anyLockedNow)
        selectedFigure->applyGenericSideLengths(displayLengths);
      else
        selectedFigure->setSideLengths(displayLengths);
    }
  }

  ImGui::Columns(1);
  ImGui::EndChild();
  ImGui::End();
  return fitRequested;
}

} // namespace ui

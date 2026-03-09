#include "CreateFigureModal.hpp"
#include "core/Figures.hpp"
#include <imgui.h>

namespace ui {

static const char *kFigureNames[] = {"Прямоугольник", "Треугольник",
                                     "Шестиугольник", "Ромб",
                                     "Трапеция",      "Эллипс"};
static int kEdgeCounts[] = {4, 3, 6, 4, 4, 1};

void CreateFigureModal::open(sf::Vector2f pos) {
  m_open = true;
  m_createPos = pos;
  resetDefaults();
}

void CreateFigureModal::resetDefaults() {
  m_figureType = 0;
  m_radiusX = 50.f;
  m_radiusY = 50.f;
  m_fillColor[0] = 0.6f;
  m_fillColor[1] = 0.6f;
  m_fillColor[2] = 0.6f;
  m_fillColor[3] = 1.0f;
  reinitEdges();
}

void CreateFigureModal::reinitEdges() {
  int n = kEdgeCounts[m_figureType];
  m_edges.resize(n);
  for (auto &e : m_edges) {
    e.length = 100.f;
    e.width = 2.0f;
    e.color[0] = 0.f;
    e.color[1] = 0.f;
    e.color[2] = 0.f;
    e.color[3] = 1.f;
  }
}

std::unique_ptr<core::Figure> CreateFigureModal::createConfiguredFigure() {
  std::unique_ptr<core::Figure> fig;
  std::vector<float> lengths;
  for (auto &e : m_edges)
    lengths.push_back(e.length);

  switch (m_figureType) {
  case 0:
    fig = std::make_unique<core::Rectangle>(lengths[0], lengths[3]);
    break;
  case 1:
    fig = std::make_unique<core::Triangle>(lengths[0], 100.f);
    break;
  case 2: {
    float avg = 0.f;
    for (auto l : lengths)
      avg += l;
    avg /= lengths.size();
    fig = std::make_unique<core::Hexagon>(avg * 2.f, avg * 2.f);
    break;
  }
  case 3: {
    float avg = 0.f;
    for (auto l : lengths)
      avg += l;
    avg /= lengths.size();
    fig = std::make_unique<core::Rhombus>(avg * 2.f, avg * 2.f);
    break;
  }
  case 4:
    fig = std::make_unique<core::Trapezoid>(lengths[0], lengths[2], 100.f);
    break;
  case 5:
    fig = std::make_unique<core::Circle>(m_radiusX, m_radiusY);
    break;
  }

  if (!fig)
    return nullptr;

  if (fig->hasSideLengths())
    fig->setSideLengths(lengths);

  fig->fillColor = sf::Color(static_cast<sf::Uint8>(m_fillColor[0] * 255),
                             static_cast<sf::Uint8>(m_fillColor[1] * 255),
                             static_cast<sf::Uint8>(m_fillColor[2] * 255),
                             static_cast<sf::Uint8>(m_fillColor[3] * 255));

  for (size_t i = 0; i < m_edges.size() && i < fig->edges.size(); ++i) {
    fig->edges[i].width = m_edges[i].width;
    fig->edges[i].color =
        sf::Color(static_cast<sf::Uint8>(m_edges[i].color[0] * 255),
                  static_cast<sf::Uint8>(m_edges[i].color[1] * 255),
                  static_cast<sf::Uint8>(m_edges[i].color[2] * 255),
                  static_cast<sf::Uint8>(m_edges[i].color[3] * 255));
  }

  return fig;
}

static const char *getSideName(int figureType, int idx) {
  static const char *rect4[] = {"Верх", "Правая", "Низ", "Левая"};
  static const char *trap4[] = {"Верх", "Правая боковая", "Низ",
                                "Левая боковая"};
  static const char *tri3[] = {"Основание", "Правая сторона",
                               "Левая сторона"};
  static const char *hex6[] = {"Грань 1", "Грань 2", "Грань 3",
                               "Грань 4", "Грань 5", "Грань 6"};
  static const char *rho4[] = {"Верх-правая", "Низ-правая", "Низ-левая",
                               "Верх-левая"};
  switch (figureType) {
  case 0:
    return idx < 4 ? rect4[idx] : "?";
  case 1:
    return idx < 3 ? tri3[idx] : "?";
  case 2:
    return idx < 6 ? hex6[idx] : "?";
  case 3:
    return idx < 4 ? rho4[idx] : "?";
  case 4:
    return idx < 4 ? trap4[idx] : "?";
  default:
    return "Контур";
  }
}

void CreateFigureModal::render(core::Scene &scene) {
  if (m_open)
    ImGui::OpenPopup("Новая фигура##Modal");

  ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f,
                                 ImGui::GetIO().DisplaySize.y * 0.5f),
                          ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSizeConstraints(ImVec2(640, 420), ImVec2(820, 780));

  if (ImGui::BeginPopupModal("Новая фигура##Modal", &m_open,
                             ImGuiWindowFlags_NoResize)) {
    ImGui::TextUnformatted("Создание фигуры");
    ImGui::Separator();

    int previousType = m_figureType;
    ImGui::SetNextItemWidth(260.f);
    if (ImGui::Combo("Тип фигуры", &m_figureType, kFigureNames,
                     IM_ARRAYSIZE(kFigureNames))) {
      if (m_figureType != previousType)
        reinitEdges();
    }

    ImGui::SameLine();
    ImGui::TextDisabled("Точка вставки: %.1f ; %.1f", m_createPos.x,
                        m_createPos.y);

    ImGui::Spacing();
    ImGui::BeginChild("Левая колонка", ImVec2(250.f, 0), true);
    ImGui::TextUnformatted("Общий вид");
    ImGui::Separator();
    ImGui::ColorEdit4("Цвет заливки", m_fillColor);

    if (m_figureType == 5) {
      ImGui::Spacing();
      ImGui::TextUnformatted("Размеры эллипса");
      ImGui::DragFloat("Радиус по X", &m_radiusX, 1.f, 5.f, 2000.f, "%.0f");
      ImGui::DragFloat("Радиус по Y", &m_radiusY, 1.f, 5.f, 2000.f, "%.0f");
      ImGui::Spacing();
      ImGui::TextUnformatted("Контур");
      ImGui::DragFloat("Толщина", &m_edges[0].width, 0.5f, 0.f, 100.f,
                       "%.1f");
      ImGui::ColorEdit4("Цвет контура", m_edges[0].color);
    } else {
      ImGui::Spacing();
      ImGui::TextWrapped(
          "Для многоугольников каждая грань может иметь свою длину, толщину и цвет.");
    }
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("Правая колонка", ImVec2(0, 0), true);
    if (m_figureType == 5) {
      ImGui::TextUnformatted("Параметры готовы к созданию.");
    } else {
      ImGui::TextUnformatted("Настройка граней");
      ImGui::Separator();
      ImGui::Columns(4, "Таблица граней", false);
      ImGui::SetColumnWidth(0, 150.f);
      ImGui::SetColumnWidth(1, 110.f);
      ImGui::SetColumnWidth(2, 110.f);
      ImGui::Text("Грань");
      ImGui::NextColumn();
      ImGui::Text("Длина");
      ImGui::NextColumn();
      ImGui::Text("Толщина");
      ImGui::NextColumn();
      ImGui::Text("Цвет");
      ImGui::NextColumn();
      ImGui::Separator();

      for (int i = 0; i < static_cast<int>(m_edges.size()); ++i) {
        ImGui::PushID(i);
        ImGui::TextUnformatted(getSideName(m_figureType, i));
        ImGui::NextColumn();
        ImGui::SetNextItemWidth(-1.f);
        ImGui::DragFloat("##длина", &m_edges[i].length, 1.f, 10.f, 2000.f,
                         "%.0f");
        ImGui::NextColumn();
        ImGui::SetNextItemWidth(-1.f);
        ImGui::DragFloat("##толщина", &m_edges[i].width, 0.5f, 0.f, 100.f,
                         "%.1f");
        ImGui::NextColumn();
        ImGui::ColorEdit4("##цвет", m_edges[i].color,
                          ImGuiColorEditFlags_NoInputs |
                              ImGuiColorEditFlags_NoLabel);
        ImGui::NextColumn();
        ImGui::PopID();
      }
      ImGui::Columns(1);
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Создать фигуру", ImVec2(170.f, 0))) {
      auto fig = createConfiguredFigure();
      if (fig) {
        if (scene.customOriginActive) {
          fig->parentOrigin = scene.customOriginPos;
          fig->anchor = m_createPos - scene.customOriginPos;
        } else {
          fig->parentOrigin = sf::Vector2f(0.f, 0.f);
          fig->anchor = m_createPos;
        }
        scene.setSelectedFigure(fig.get());
        scene.addFigure(std::move(fig));
      }
      m_open = false;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Отмена", ImVec2(140.f, 0))) {
      m_open = false;
      ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
  }
}

} // namespace ui

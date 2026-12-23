#include "binary_editor.hpp"
#include "binary_theme.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace ModuleUI {

using namespace BinUI;

void FormatWindow::draw() {
  MisterBin::BinarySession &s = *m_state->session;
  const Palette &p = palette();

  const std::vector<std::string> names = s.format_names();
  const int sel = s.format_selection();
  const std::string preview = sel < 0 ? "Auto (" + s.detected_format() + ")"
                                      : names[static_cast<size_t>(sel)];

  ImGui::SetNextItemWidth(-1.0f);
  if (ImGui::BeginCombo("##format", preview.c_str())) {
    if (ImGui::Selectable("Auto", sel < 0)) {
      s.set_format_selection(-1);
    }
    for (size_t i = 0; i < names.size(); ++i) {
      if (ImGui::Selectable(names[i].c_str(), sel == static_cast<int>(i))) {
        s.set_format_selection(static_cast<int>(i));
      }
    }
    ImGui::EndCombo();
  }

  const MisterBin::DecodeResult &result = s.decode_result();
  if (result.fields.empty()) {
    ImGui::TextDisabled("No format detected. Pick one in the list above.");
    return;
  }

  if (ImGui::BeginTable("##fields", 5,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter |
                            ImGuiTableFlags_Resizable |
                            ImGuiTableFlags_SizingStretchProp |
                            ImGuiTableFlags_ScrollY)) {
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 8.0f);
    ImGui::TableSetupColumn("Field");
    ImGui::TableSetupColumn("Offset");
    ImGui::TableSetupColumn("Size");
    ImGui::TableSetupColumn("Value");
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    for (size_t i = 0; i < result.fields.size(); ++i) {
      const MisterBin::Field &f = result.fields[i];
      ImGui::PushID(static_cast<int>(i));
      ImGui::TableNextRow();

      ImGui::TableSetColumnIndex(0);
      if (f.color >= 0) {
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const float h = ImGui::GetTextLineHeight();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x, pos.y + 1.0f), ImVec2(pos.x + 4.0f, pos.y + h - 1.0f),
            field_color(f.color, 255), 2.0f);
      }

      ImGui::TableSetColumnIndex(1);
      if (ImGui::Selectable(f.name.c_str(), false,
                            ImGuiSelectableFlags_SpanAllColumns)) {
        s.select_range(f.offset, f.length);
        m_state->scroll_to_cursor = true;
      }
      push_mono(m_state->mono_font, kUiScale);
      ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("0x%llX", static_cast<unsigned long long>(f.offset));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%llu", static_cast<unsigned long long>(f.length));
      ImGui::PopStyleColor();
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(f.value.c_str());
      pop_mono(m_state->mono_font);
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
}

} // namespace ModuleUI
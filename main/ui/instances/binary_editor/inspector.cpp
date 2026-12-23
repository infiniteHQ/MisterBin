#include "binary_editor.hpp"
#include "binary_theme.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace ModuleUI {

using namespace BinUI;

void InspectorWindow::draw() {
  MisterBin::BinarySession &s = *m_state->session;
  const Palette &p = palette();
  const bool little = s.endian() == MisterBin::Endian::Little;

  if (segment("Little endian", little)) {
    s.set_endian(MisterBin::Endian::Little);
  }
  ImGui::SameLine(0.0f, 2.0f);
  if (segment("Big endian", !little)) {
    s.set_endian(MisterBin::Endian::Big);
  }

  ImGui::TextDisabled("Offset 0x%llX (%llu)",
                      static_cast<unsigned long long>(s.cursor()),
                      static_cast<unsigned long long>(s.cursor()));

  if (ImGui::BeginTable("##inspector", 2,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter |
                            ImGuiTableFlags_SizingStretchProp)) {
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 2.0f);
    for (const MisterBin::Field &f : s.inspector()) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextDisabled("%s", f.name.c_str());
      ImGui::TableNextColumn();
      ImGui::PushID(f.name.c_str());
      if (ImGui::Selectable("##copy", false,
                            ImGuiSelectableFlags_SpanAllColumns)) {
        ImGui::SetClipboardText(f.value.c_str());
      }
      tip("Click to copy");
      ImGui::SameLine(0.0f, 0.0f);
      push_mono(m_state->mono_font, kUiScale);
      ImGui::TextUnformatted(f.value.c_str());
      pop_mono(m_state->mono_font);
      ImGui::PopID();
    }
    ImGui::EndTable();
  }

  ImGui::Spacing();
  const std::pair<const char *, ImU32> legend[] = {
      {"00", p.zero},         {"Text", p.printable}, {"Space", p.space},
      {"Control", p.control}, {"80-FE", p.high},     {"FF", p.full}};
  for (int i = 0; i < IM_ARRAYSIZE(legend); ++i) {
    if (i > 0) {
      ImGui::SameLine(0.0f, 12.0f);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, legend[i].second);
    ImGui::TextUnformatted(legend[i].first);
    ImGui::PopStyleColor();
  }
}

} // namespace ModuleUI
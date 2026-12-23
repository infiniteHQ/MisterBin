#include "binary_editor.hpp"
#include "binary_theme.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace ModuleUI {

using namespace BinUI;

void DisassemblyWindow::draw() {
  MisterBin::BinarySession &s = *m_state->session;
  const Palette &p = palette();

  const std::vector<std::string> names = s.disassembler_names();
  if (names.empty()) {
    ImGui::TextDisabled("No disassembler registered.");
    return;
  }

  const int sel = s.disassembler_selection();
  const std::string preview =
      sel >= 0 ? names[static_cast<size_t>(sel)] : std::string("None");
  ImGui::SetNextItemWidth(-1.0f);
  if (ImGui::BeginCombo("##arch", preview.c_str())) {
    for (size_t i = 0; i < names.size(); ++i) {
      if (ImGui::Selectable(names[i].c_str(), sel == static_cast<int>(i))) {
        s.set_disassembler_selection(static_cast<int>(i));
      }
    }
    ImGui::EndCombo();
  }

  const std::vector<MisterBin::Instruction> &code = s.disassembly();
  if (code.empty()) {
    return;
  }

  push_mono(m_state->mono_font, kUiScale);
  if (ImGui::BeginTable("##disasm", 3,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter |
                            ImGuiTableFlags_Resizable |
                            ImGuiTableFlags_SizingStretchProp |
                            ImGuiTableFlags_ScrollY)) {
    ImGui::TableSetupColumn("Address");
    ImGui::TableSetupColumn("Bytes");
    ImGui::TableSetupColumn("Instruction");
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(code.size()));
    while (clipper.Step()) {
      for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
        const MisterBin::Instruction &ins = code[static_cast<size_t>(i)];
        ImGui::TableNextRow();

        char label[48];
        std::snprintf(label, sizeof(label), "%08llX##ins%d",
                      static_cast<unsigned long long>(ins.address), i);
        ImGui::TableSetColumnIndex(0);
        ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
        if (ImGui::Selectable(label, ins.address == s.cursor(),
                              ImGuiSelectableFlags_SpanAllColumns)) {
          s.select_range(static_cast<size_t>(ins.address), ins.size);
          m_state->scroll_to_cursor = true;
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(ins.bytes.c_str());
        ImGui::PopStyleColor();
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(ins.text.c_str());
      }
    }
    ImGui::EndTable();
  }
  pop_mono(m_state->mono_font);
}

} // namespace ModuleUI
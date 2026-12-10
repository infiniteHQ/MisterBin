#include "binary_converter.hpp"
#include "../../../src/module.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace ModuleUI {

BinaryConverterAppWindow::BinaryConverterAppWindow(const std::string &name) {
  m_AppWindow = std::make_shared<Cherry::AppWindow>(name, name);

  m_AppWindow->SetLeftMenubarCallback([this]() { left_menubar(); });
  m_AppWindow->SetLeftBottombarCallback([this]() { left_bottombar(); });

  m_AppWindow->m_CloseCallback = [=]() {
    Cherry::DeleteAppWindow(m_AppWindow);
    m_AppWindow->SetVisibility(false);
  };

  refresh_all();
}

std::shared_ptr<Cherry::AppWindow> &BinaryConverterAppWindow::GetAppWindow() {
  return m_AppWindow;
}

std::shared_ptr<BinaryConverterAppWindow>
BinaryConverterAppWindow::Create(const std::string &name) {
  auto instance =
      std::shared_ptr<BinaryConverterAppWindow>(new BinaryConverterAppWindow(name));
  instance->SetupRenderCallback();
  return instance;
}

void BinaryConverterAppWindow::SetupRenderCallback() {
  auto self = shared_from_this();
  m_AppWindow->SetRenderCallback([self]() {
    if (self) {
      self->render();
    }
  });
}

int BinaryConverterAppWindow::base_of(int field) const {
  static const int fixed[4] = {2, 8, 10, 16};
  return field < 4 ? fixed[field] : m_custom_base;
}

void BinaryConverterAppWindow::refresh_one(int field) {
  const std::string s = m_conv.format(base_of(field), m_group);
  std::snprintf(m_buf[field], kBufSize, "%s", s.c_str());
  m_field_error[field].clear();
}

void BinaryConverterAppWindow::refresh_all() {
  for (int k = 0; k < kFieldCount; ++k) {
    refresh_one(k);
  }
}

void BinaryConverterAppWindow::render() {
  Cherry::PushFont("JetBrainsMono");
  CherryStyle::PushFontSize(0.6f);

  const ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x > 720.0f) {
    ImGui::BeginChild("##conv_main", ImVec2(avail.x * 0.58f, 0.0f), false);
    render_fields();
    ImGui::Spacing();
    render_bits();
    ImGui::Spacing();
    render_operations();
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("##conv_side", ImVec2(0.0f, 0.0f), true);
    render_side_panel();
    ImGui::EndChild();
  } else {
    render_fields();
    ImGui::Spacing();
    render_bits();
    ImGui::Spacing();
    render_operations();
    ImGui::Spacing();
    render_side_panel();
  }

  CherryStyle::PopFontSize();
  Cherry::PopFont();
}

void BinaryConverterAppWindow::render_fields() {
  static const char *names[4] = {"Binary (2)", "Octal (8)", "Decimal (10)",
                                 "Hexadecimal (16)"};
  const ImGuiStyle &style = ImGui::GetStyle();
  const float copy_w = ImGui::CalcTextSize("Copy").x +
                       style.FramePadding.x * 2.0f + style.ItemSpacing.x;

  for (int k = 0; k < kFieldCount; ++k) {
    ImGui::PushID(k);

    if (k < 4) {
      ImGui::TextUnformatted(names[k]);
    } else {
      ImGui::TextUnformatted("Custom base");
      ImGui::SameLine();
      ImGui::SetNextItemWidth(140.0f);
      if (ImGui::SliderInt("##base", &m_custom_base,
                           MisterBin::BitConverter::kMinBase,
                           MisterBin::BitConverter::kMaxBase)) {
        refresh_one(4);
      }
    }

    ImGui::SetNextItemWidth(-copy_w);
    if (ImGui::InputText("##value", m_buf[k], kBufSize)) {
      std::string err;
      if (m_conv.set_from_text(m_buf[k], base_of(k), &err)) {
        m_field_error[k].clear();
        for (int o = 0; o < kFieldCount; ++o) {
          if (o != k) {
            refresh_one(o);
          }
        }
      } else {
        m_field_error[k] = err;
      }
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) {
      refresh_one(k);
    }

    ImGui::SameLine();
    if (ImGui::Button("Copy")) {
      ImGui::SetClipboardText(m_buf[k]);
    }

    if (!m_field_error[k].empty()) {
      ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.4f, 1.0f), "%s",
                         m_field_error[k].c_str());
    }

    ImGui::PopID();
  }
}

void BinaryConverterAppWindow::render_bits() {
  ImGui::Separator();
  ImGui::TextDisabled("Bits (click to toggle)");

  const int width = m_conv.width();
  const float cell = 22.0f;
  const float gap = 2.0f;
  const float group_gap = 8.0f;
  const ImU32 on_col = IM_COL32(70, 130, 220, 255);
  const ImU32 off_col = IM_COL32(45, 45, 52, 255);
  const ImU32 hover_col = IM_COL32(255, 255, 255, 140);

  ImDrawList *dl = ImGui::GetWindowDrawList();
  bool changed = false;

  for (int hi = width - 1; hi >= 0; hi -= 16) {
    const int lo = std::max(hi - 15, 0);
    const ImVec2 line_start = ImGui::GetCursorScreenPos();

    char label[16];
    std::snprintf(label, sizeof(label), "%2d-%2d", hi, lo);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", label);
    ImGui::SameLine();
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    for (int b = hi; b >= lo; --b) {
      const int idx = hi - b;
      const float x = origin.x + static_cast<float>(idx) * (cell + gap) +
                      static_cast<float>(idx / 4) * group_gap;
      ImGui::SetCursorScreenPos(ImVec2(x, origin.y));

      ImGui::PushID(b);
      if (ImGui::InvisibleButton("##bit", ImVec2(cell, cell))) {
        m_conv.flip_bit(b);
        changed = true;
      }
      ImGui::PopID();

      const bool set = m_conv.bit(b);
      const ImVec2 pmin(x, origin.y);
      const ImVec2 pmax(x + cell, origin.y + cell);
      dl->AddRectFilled(pmin, pmax, set ? on_col : off_col, 3.0f);
      if (ImGui::IsItemHovered()) {
        dl->AddRect(pmin, pmax, hover_col, 3.0f);
        ImGui::SetTooltip("bit %d  (2^%d = %llu)", b, b,
                          static_cast<unsigned long long>(1ull << b));
      }

      const char ch = set ? '1' : '0';
      const ImVec2 ts = ImGui::CalcTextSize(&ch, &ch + 1);
      dl->AddText(ImVec2(x + (cell - ts.x) * 0.5f, origin.y + (cell - ts.y) * 0.5f),
                  set ? IM_COL32_WHITE : IM_COL32(130, 130, 130, 255), &ch,
                  &ch + 1);
    }

    ImGui::SetCursorScreenPos(ImVec2(line_start.x, origin.y + cell + 4.0f));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
  }

  if (changed) {
    refresh_all();
  }
}

void BinaryConverterAppWindow::render_operations() {
  ImGui::Separator();
  ImGui::TextDisabled("Operations");

  const ImGuiStyle &style = ImGui::GetStyle();
  bool first = true;

  auto button = [&](const char *label, auto &&action) {
    const float w = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2.0f;
    if (!first) {
      const float right_limit =
          ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - 16.0f;
      if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + w < right_limit) {
        ImGui::SameLine();
      }
    }
    first = false;
    if (ImGui::Button(label)) {
      action();
      refresh_all();
    }
  };

  auto unary = [&](const char *label, MisterBin::ConvOp op) {
    button(label, [&]() {
      m_conv.apply(op);
      m_op_error.clear();
    });
  };

  unary("NOT", MisterBin::ConvOp::Not);
  unary("NEG", MisterBin::ConvOp::Neg);
  unary("<<1", MisterBin::ConvOp::Shl);
  unary(">>1", MisterBin::ConvOp::Shr);
  unary("SAR", MisterBin::ConvOp::Sar);
  unary("ROL", MisterBin::ConvOp::Rol);
  unary("ROR", MisterBin::ConvOp::Ror);
  unary("BSWAP", MisterBin::ConvOp::ByteSwap);
  unary("Clear", MisterBin::ConvOp::Clear);
  unary("Set all", MisterBin::ConvOp::SetAll);

  ImGui::Spacing();
  ImGui::SetNextItemWidth(160.0f);
  ImGui::InputTextWithHint("##operand", "operand (hex)", m_operand,
                           sizeof(m_operand),
                           ImGuiInputTextFlags_CharsHexadecimal |
                               ImGuiInputTextFlags_CharsUppercase);
  ImGui::SameLine();

  auto binary = [&](const char *label, MisterBin::ConvOp op, bool same_line) {
    if (same_line) {
      ImGui::SameLine();
    }
    if (ImGui::Button(label)) {
      uint64_t operand = 0;
      std::string err;
      if (MisterBin::BitConverter::parse(m_operand, 16, m_conv.width(), operand, err)) {
        m_conv.apply(op, operand);
        m_op_error.clear();
        refresh_all();
      } else {
        m_op_error = err;
      }
    }
  };

  binary("AND", MisterBin::ConvOp::And, false);
  binary("OR", MisterBin::ConvOp::Or, true);
  binary("XOR", MisterBin::ConvOp::Xor, true);
  binary("+", MisterBin::ConvOp::Add, true);
  binary("-", MisterBin::ConvOp::Sub, true);

  if (!m_op_error.empty()) {
    ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.4f, 1.0f), "%s", m_op_error.c_str());
  }
}

void BinaryConverterAppWindow::render_side_panel() {
  if (ImGui::BeginTabBar("##conv_tabs")) {
    if (ImGui::BeginTabItem("Details")) {
      render_details_tab();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("History")) {
      render_history_tab();
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }
}

void BinaryConverterAppWindow::render_details_tab() {
  if (ImGui::BeginTable("##conv_details", 2,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                            ImGuiTableFlags_SizingStretchProp)) {
    ImGui::TableSetupColumn("Property");
    ImGui::TableSetupColumn("Value");
    ImGui::TableHeadersRow();
    for (const MisterBin::ConvRow &row : m_conv.details()) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.name.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.value.c_str());
    }
    ImGui::EndTable();
  }
}

void BinaryConverterAppWindow::render_history_tab() {
  if (ImGui::Button("Save current")) {
    m_conv.push_history();
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear")) {
    m_conv.clear_history();
  }

  const auto &history = m_conv.history();
  if (history.empty()) {
    ImGui::TextDisabled("Nothing yet. Operations are recorded automatically.");
    return;
  }

  for (size_t i = history.size(); i-- > 0;) {
    const MisterBin::ConvHistoryEntry &e = history[i];
    char label[96];
    std::snprintf(label, sizeof(label), "0x%llX  (%llu)  [%d bit]##h%zu",
                  static_cast<unsigned long long>(e.value),
                  static_cast<unsigned long long>(e.value), e.width, i);
    if (ImGui::Selectable(label)) {
      m_conv.restore_history(i);
      refresh_all();
    }
  }
}

void BinaryConverterAppWindow::left_menubar() {
  ImGui::TextUnformatted("Width");
  for (int w : MisterBin::BitConverter::width_options()) {
    ImGui::SameLine();
    const std::string label = std::to_string(w) + " bit";
    if (ImGui::RadioButton(label.c_str(), m_conv.width() == w)) {
      m_conv.set_width(w);
      refresh_all();
    }
  }

  if (ImGui::Checkbox("Group digits", &m_group)) {
    refresh_all();
  }

  if (ImGui::Button("Reset")) {
    m_conv.set_value(0);
    m_op_error.clear();
    refresh_all();
  }
}

void BinaryConverterAppWindow::left_bottombar() {
  ImGui::Separator();
  ImGui::Text("0x%s | %d bit | unsigned %llu | signed %lld",
              m_conv.format(16, false).c_str(), m_conv.width(),
              static_cast<unsigned long long>(m_conv.value()),
              static_cast<long long>(m_conv.as_signed()));
}

}; // namespace ModuleUI
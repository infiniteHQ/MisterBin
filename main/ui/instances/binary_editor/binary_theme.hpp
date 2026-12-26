#pragma once

#include <utility>

#include "../../../src/module.hpp"

namespace ModuleUI::BinUI {

constexpr size_t kNpos = static_cast<size_t>(-1);
constexpr float kHexScale = 0.54f;
constexpr float kUiScale = 0.95f;
inline const char *kHexDigits = "0123456789ABCDEF";

constexpr ImU32 rgb(unsigned hex, int alpha = 255) {
  return IM_COL32((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF, alpha);
}

struct Palette {
  ImU32 bg, panel, raised, border, text, muted;
  ImU32 zero, printable, space, control, high, full;
  ImU32 selection, cursor, hover, stripe, accent, error;
  int field_alpha;
};

inline const Palette kDark = {rgb(0x1B1B1B),
                              rgb(0x242424),
                              rgb(0x333333),
                              rgb(0x474747),
                              rgb(0xECECEC),
                              rgb(0x9C9C9C),
                              rgb(0x5C5C5C),
                              rgb(0x3DF06A),
                              rgb(0x2BC8FF),
                              rgb(0xFFB000),
                              rgb(0xD27CFF),
                              rgb(0xFF4F4F),
                              rgb(0x1E8FFF, 140),
                              rgb(0xFFE600),
                              rgb(0xFFFFFF, 16),
                              rgb(0xFFFFFF, 9),
                              rgb(0xFFE600),
                              rgb(0xFF4F4F),
                              85};

inline const Palette kLight = {rgb(0xFAFAFA),
                               rgb(0xEFEFEF),
                               rgb(0xE2E2E2),
                               rgb(0xC4C4C4),
                               rgb(0x161616),
                               rgb(0x636363),
                               rgb(0xB0B0B0),
                               rgb(0x008A2B),
                               rgb(0x0066E0),
                               rgb(0xD06000),
                               rgb(0x8E14E0),
                               rgb(0xE00000),
                               rgb(0x1E8FFF, 100),
                               rgb(0xE6007E),
                               rgb(0x000000, 16),
                               rgb(0x000000, 10),
                               rgb(0xE6007E),
                               rgb(0xE00000),
                               75};

const ImU32 kBlue = rgb(0x1473E6);
const ImU32 kOrange = rgb(0xFF9500);
const ImU32 kGreen = rgb(0x2FD15A);
const ImU32 kRed = rgb(0xE5262E);
const ImU32 kOnBright = rgb(0x111111);
const ImU32 kOnDark = rgb(0xFFFFFF);

inline int g_theme = 0;

inline bool host_is_dark() {
  const ImVec4 bg = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
  return bg.x * 0.299f + bg.y * 0.587f + bg.z * 0.114f < 0.5f;
}

inline const Palette &palette() {
  const bool dark = g_theme == 0 ? host_is_dark() : g_theme == 1;
  return dark ? kDark : kLight;
}

inline int push_theme(const Palette &p) {
  const std::pair<ImGuiCol, ImU32> colors[] = {
      {ImGuiCol_Text, p.text},
      {ImGuiCol_TextDisabled, p.muted},
      {ImGuiCol_ChildBg, p.bg},
      {ImGuiCol_PopupBg, p.panel},
      {ImGuiCol_Border, p.border},
      {ImGuiCol_FrameBg, p.raised},
      {ImGuiCol_FrameBgHovered, p.border},
      {ImGuiCol_FrameBgActive, p.border},
      {ImGuiCol_Button, p.raised},
      {ImGuiCol_ButtonHovered, p.border},
      {ImGuiCol_ButtonActive, p.selection},
      {ImGuiCol_Header, p.selection},
      {ImGuiCol_HeaderHovered, p.hover},
      {ImGuiCol_HeaderActive, p.selection},
      {ImGuiCol_Tab, p.panel},
      {ImGuiCol_TabHovered, p.border},
      {ImGuiCol_TabActive, p.selection},
      {ImGuiCol_TabUnfocused, p.panel},
      {ImGuiCol_TabUnfocusedActive, p.selection},
      {ImGuiCol_TableHeaderBg, p.raised},
      {ImGuiCol_TableBorderStrong, p.border},
      {ImGuiCol_TableBorderLight, p.border},
      {ImGuiCol_TableRowBg, 0},
      {ImGuiCol_TableRowBgAlt, p.stripe},
      {ImGuiCol_ScrollbarBg, p.bg},
      {ImGuiCol_ScrollbarGrab, p.border},
      {ImGuiCol_ScrollbarGrabHovered, p.muted},
      {ImGuiCol_ScrollbarGrabActive, p.muted},
      {ImGuiCol_TextSelectedBg, p.selection},
  };
  for (const auto &[slot, color] : colors) {
    ImGui::PushStyleColor(slot, color);
  }
  return IM_ARRAYSIZE(colors);
}

inline ImU32 class_color(MisterBin::ByteClass c, const Palette &p) {
  switch (c) {
  case MisterBin::ByteClass::Null:
    return p.zero;
  case MisterBin::ByteClass::Full:
    return p.full;
  case MisterBin::ByteClass::Whitespace:
    return p.space;
  case MisterBin::ByteClass::Printable:
    return p.printable;
  case MisterBin::ByteClass::Control:
    return p.control;
  case MisterBin::ByteClass::High:
    return p.high;
  }
  return p.text;
}

inline ImU32 field_color(int index, int alpha) {
  static const unsigned colors[8] = {0xFF4D4D, 0xFF9500, 0xFFD600, 0x32D74B,
                                     0x00D1D1, 0x2F8CFF, 0xB45CFF, 0xFF4FA3};
  return rgb(colors[index & 7], alpha);
}

inline void toolbar_separator() {
  CherryGUI::PushStyleColor(ImGuiCol_Separator, Cherry::HexToRGBA("#444444AA"));
  CherryStyle::RemoveMarginY(3.0f);
  CherryGUI::Separator();
  CherryStyle::AddMarginY(3.0f);
  CherryGUI::PopStyleColor();
}

inline void flat_next_button() {
  CherryNextComponent.SetProperty("color_border", "#00000000");
  CherryNextComponent.SetProperty("color_border_hovered", "#00000000");
  CherryNextComponent.SetProperty("color_border_pressed", "#00000000");
  CherryNextComponent.SetProperty("padding_y", "6.0f");
}

inline bool segment(const char *label, bool active, ImU32 color = kBlue,
                    ImU32 text = kOnDark) {
  if (active) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
  } else {
    ImGui::PushStyleColor(ImGuiCol_Button, 0);
  }
  const bool clicked = ImGui::Button(label);
  ImGui::PopStyleColor(active ? 4 : 1);
  return clicked;
}

inline void badge(const char *label, ImU32 color, ImU32 text) {
  const ImVec2 pos = ImGui::GetCursorScreenPos();
  const ImVec2 size = ImGui::CalcTextSize(label);
  ImGui::GetWindowDrawList()->AddRectFilled(
      pos, ImVec2(pos.x + size.x + 14.0f, pos.y + size.y + 2.0f), color, 4.0f);
  ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x + 7.0f, pos.y + 1.0f), text,
                                      label);
  ImGui::Dummy(ImVec2(size.x + 14.0f, size.y + 2.0f));
}

inline void tip(const char *text) {
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
    ImGui::SetTooltip("%s", text);
  }
}

inline void push_mono(ImFont *font, float scale) {
  if (font) {
    ImGui::PushFont(font);
  } else {
    Cherry::PushFont("JetBrainsMono");
  }
  CherryStyle::PushFontSize(scale);
}

inline void pop_mono(ImFont *font) {
  CherryStyle::PopFontSize();
  if (font) {
    ImGui::PopFont();
  } else {
    Cherry::PopFont();
  }
}

} // namespace ModuleUI::BinUI
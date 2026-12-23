#include "binary_editor.hpp"
#include "binary_theme.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace ModuleUI {

using namespace BinUI;

void DataViewerWindow::start_edit(size_t offset) {
  if (!m_state->session->editable() || offset >= m_state->session->document().size()) {
    return;
  }
  m_edit_active = true;
  m_edit_focus = true;
  m_edit_offset = offset;
  std::snprintf(m_edit_buf, sizeof(m_edit_buf), "%02X",
                m_state->session->document().at(offset));
  m_state->session->set_cursor(offset);
}

void DataViewerWindow::draw() {
  if (m_edit_active && !m_state->session->editable()) {
    cancel_edit();
  }

  MisterBin::BinarySession &s = *m_state->session;
  const Palette &p = palette();

  push_mono(m_state->mono_font, kHexScale);

  const size_t cols = s.columns();
  const size_t total = s.document().size();
  const size_t rows = (total + cols - 1) / cols;
  const int digits = total > 0xFFFFFFFFull ? 16 : 8;

  const float char_w = ImGui::CalcTextSize("F").x;
  const float text_h = ImGui::GetTextLineHeight();
  const float line_h = text_h + 5.0f;
  const float pad_y = 2.5f;

  auto hex_x = [&](size_t i) {
    return char_w * static_cast<float>(digits + 4) +
           char_w * 3.0f * static_cast<float>(i) +
           char_w * static_cast<float>(i / 8);
  };
  const float ascii_x = hex_x(cols) + char_w * 2.0f;
  const float content_w = ascii_x + char_w * static_cast<float>(cols + 1);

  ImGui::BeginChild("##hex_view", ImVec2(0.0f, 0.0f), false,
                    ImGuiWindowFlags_HorizontalScrollbar);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

  ImDrawList *dl = ImGui::GetWindowDrawList();
  const ImVec2 win_pos = ImGui::GetWindowPos();
  const ImVec2 win_size = ImGui::GetWindowSize();
  const ImVec2 mouse = ImGui::GetIO().MousePos;
  const bool hovered = ImGui::IsWindowHovered();
  const bool focused = ImGui::IsWindowFocused();
  const float content_top = ImGui::GetCursorPosY();
  const float origin_x = ImGui::GetCursorScreenPos().x;

  if (focused && !m_edit_active) {
    const bool shift = ImGui::GetIO().KeyShift;
    const int64_t page = static_cast<int64_t>(
        std::max(1.0f, ImGui::GetWindowHeight() / line_h - 2.0f));
    const int64_t step = static_cast<int64_t>(cols);
    auto move = [&](int64_t delta) {
      s.move_cursor(delta, shift);
      m_state->scroll_to_cursor = true;
    };
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) move(1);
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) move(-1);
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) move(step);
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) move(-step);
    if (ImGui::IsKeyPressed(ImGuiKey_PageDown)) move(page * step);
    if (ImGui::IsKeyPressed(ImGuiKey_PageUp)) move(-page * step);
    const int64_t cursor = static_cast<int64_t>(s.cursor());
    const bool ctrl = ImGui::GetIO().KeyCtrl;
    if (ImGui::IsKeyPressed(ImGuiKey_Home)) {
      move(ctrl ? -cursor : -(cursor % step));
    }
    if (ImGui::IsKeyPressed(ImGuiKey_End)) {
      move(ctrl ? static_cast<int64_t>(total) - 1 - cursor
                : step - 1 - cursor % step);
    }
    if (s.editable() && ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
      start_edit(s.cursor());
    }
  }

  dl->AddRectFilled(
      win_pos,
      ImVec2(origin_x + hex_x(0) - char_w * 1.5f, win_pos.y + win_size.y),
      p.panel);
  const float split_x = origin_x + ascii_x - char_w;
  dl->AddLine(ImVec2(split_x, win_pos.y),
              ImVec2(split_x, win_pos.y + win_size.y), p.border);

  // Space reserved for the sticky header drawn at the end.
  ImGui::Dummy(ImVec2(content_w, line_h));

  size_t hit = kNpos;
  bool hit_hex = false;
  bool commit_edit = false;
  bool cancel_pending = false;

  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(rows), line_h);
  while (clipper.Step()) {
    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
      const ImVec2 rp = ImGui::GetCursorScreenPos();
      const size_t row_off = static_cast<size_t>(row) * cols;
      const float ty = rp.y + pad_y;

      const bool row_hot = hovered && mouse.y >= rp.y &&
                           mouse.y < rp.y + line_h &&
                           mouse.y >= win_pos.y + line_h;
      if (row_hot) {
        dl->AddRectFilled(ImVec2(win_pos.x, rp.y),
                          ImVec2(win_pos.x + win_size.x, rp.y + line_h),
                          p.hover);
      }

      const bool cursor_row =
          s.cursor() >= row_off && s.cursor() < row_off + cols;
      char off_txt[24];
      std::snprintf(off_txt, sizeof(off_txt), "%0*llX", digits,
                    static_cast<unsigned long long>(row_off));
      dl->AddText(ImVec2(rp.x + char_w, ty), cursor_row ? p.accent : p.muted,
                  off_txt);

      for (size_t i = 0; i < cols; ++i) {
        const size_t off = row_off + i;
        if (off >= total) {
          break;
        }

        const float hx = rp.x + hex_x(i);
        const float ax = rp.x + ascii_x + char_w * static_cast<float>(i);

        if (row_hot) {
          if (mouse.x >= hx - char_w * 0.5f && mouse.x < hx + char_w * 2.5f) {
            hit = off;
            hit_hex = true;
          } else if (mouse.x >= ax && mouse.x < ax + char_w) {
            hit = off;
            hit_hex = false;
          }
        }

        const uint8_t b = s.document().at(off);
        const MisterBin::ByteStyle style = s.byte_style(off);
        const ImVec2 hmin(hx - char_w * 0.5f, rp.y + 1.0f);
        const ImVec2 hmax(hx + char_w * 2.5f, rp.y + line_h - 1.0f);
        const ImVec2 amin(ax, rp.y + 1.0f);
        const ImVec2 amax(ax + char_w, rp.y + line_h - 1.0f);

        if (style.color >= 0) {
          const ImU32 bg = field_color(style.color, p.field_alpha);
          dl->AddRectFilled(hmin, hmax, bg);
          dl->AddRectFilled(amin, amax, bg);
        }
        if (s.is_selected(off)) {
          const bool joined =
              i + 1 < cols && off + 1 < total && s.is_selected(off + 1);
          const float right =
              joined ? rp.x + hex_x(i + 1) - char_w * 0.5f : hmax.x;
          dl->AddRectFilled(hmin, ImVec2(right, hmax.y), p.selection);
          dl->AddRectFilled(amin, amax, p.selection);
        }

        const bool editing_here = m_edit_active && off == m_edit_offset;
        if (off == s.cursor() && !editing_here) {
          dl->AddRect(hmin, hmax, p.cursor, 3.0f, 0, 2.0f);
          dl->AddRect(amin, amax, p.cursor, 2.0f, 0, 2.0f);
        }

        const ImU32 col = class_color(style.cls, p);
        const char ch = (b >= 0x20 && b < 0x7F) ? static_cast<char>(b) : '.';
        dl->AddText(ImVec2(ax, ty), col, &ch, &ch + 1);

        if (editing_here) {
          ImGui::PushID(static_cast<int>(off & 0x7FFFFFFF));
          ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
          ImGui::PushStyleColor(ImGuiCol_FrameBg, p.selection);
          ImGui::SetCursorScreenPos(ImVec2(hx, ty));
          ImGui::SetNextItemWidth(char_w * 2.0f + 2.0f);
          if (m_edit_focus) {
            ImGui::SetKeyboardFocusHere();
            m_edit_focus = false;
          }
          const bool edited = ImGui::InputText(
              "##byte", m_edit_buf, sizeof(m_edit_buf),
              ImGuiInputTextFlags_CharsHexadecimal |
                  ImGuiInputTextFlags_CharsUppercase |
                  ImGuiInputTextFlags_AutoSelectAll |
                  ImGuiInputTextFlags_NoHorizontalScroll);
          const bool deactivated = ImGui::IsItemDeactivated();
          const bool enter = ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                             ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
          const size_t len = std::strlen(m_edit_buf);
          if ((edited && len >= 2) || (deactivated && enter && len >= 1)) {
            commit_edit = true;
          } else if (deactivated) {
            cancel_pending = true;
          }
          ImGui::PopStyleColor();
          ImGui::PopStyleVar();
          ImGui::PopID();
          ImGui::SetCursorScreenPos(rp);
        } else {
          const char hex_txt[2] = {kHexDigits[b >> 4], kHexDigits[b & 0x0F]};
          dl->AddText(ImVec2(hx, ty), col, hex_txt, hex_txt + 2);
        }
      }

      ImGui::Dummy(ImVec2(content_w, line_h));
    }
  }

  if (hovered && ImGui::IsMouseClicked(0)) {
    const bool on_editor = m_edit_active && hit == m_edit_offset;
    if (m_edit_active && !on_editor) {
      cancel_edit();
    }
    if (hit != kNpos && !on_editor) {
      s.begin_selection(hit);
      if (ImGui::IsMouseDoubleClicked(0) && hit_hex && s.editable()) {
        start_edit(hit);
      } else {
        m_dragging = true;
      }
    }
  }
  const bool open_menu =
      hovered && hit != kNpos && ImGui::IsMouseClicked(1);
  if (open_menu) {
    cancel_edit();
    m_menu_offset = hit;
    s.set_cursor(hit);
  }
  if (m_dragging) {
    if (ImGui::IsMouseDown(0)) {
      if (hit != kNpos) {
        s.extend_selection(hit);
      }
    } else {
      m_dragging = false;
    }
  }

  if (commit_edit) {
    const size_t off = m_edit_offset;
    s.write_hex(off, m_edit_buf);
    if (off + 1 < total && s.editable()) {
      start_edit(off + 1);
      m_state->scroll_to_cursor = true;
    } else {
      cancel_edit();
    }
  } else if (cancel_pending) {
    cancel_edit();
  }

  if (m_state->scroll_to_cursor) {
    const float y = content_top + line_h +
                    static_cast<float>(s.cursor() / cols) * line_h;
    const float scroll = ImGui::GetScrollY();
    float view = ImGui::GetWindowHeight();
    if (ImGui::GetScrollMaxX() > 0.0f) {
      view -= ImGui::GetStyle().ScrollbarSize;
    }
    if (y < scroll + line_h) {
      ImGui::SetScrollY(y - line_h);
    } else if (y + line_h > scroll + view) {
      ImGui::SetScrollY(y + line_h - view);
    }
    m_state->scroll_to_cursor = false;
  }

  // Sticky header drawn last so it covers the rows scrolling under it.
  const ImVec2 head_max(win_pos.x + win_size.x, win_pos.y + line_h);
  dl->AddRectFilled(win_pos, head_max, p.panel);
  dl->AddLine(ImVec2(win_pos.x, head_max.y - 1.0f),
              ImVec2(head_max.x, head_max.y - 1.0f), p.border);
  const float head_y = win_pos.y + pad_y;
  dl->AddText(ImVec2(origin_x + char_w, head_y), p.muted, "Offset");
  for (size_t i = 0; i < cols; ++i) {
    char tmp[8];
    std::snprintf(tmp, sizeof(tmp), "%02X", static_cast<unsigned>(i));
    dl->AddText(ImVec2(origin_x + hex_x(i), head_y),
                i == s.cursor() % cols ? p.accent : p.muted, tmp);
  }
  dl->AddText(ImVec2(origin_x + ascii_x, head_y), p.muted, "Text");

  if (s.edit_mode()) {
    dl->AddRect(win_pos,
                ImVec2(win_pos.x + win_size.x, win_pos.y + win_size.y),
                kOrange, 6.0f, 0, 3.0f);
  }

  ImGui::PopStyleVar();
  ImGui::EndChild();
  pop_mono(m_state->mono_font);

  if (open_menu) {
    ImGui::OpenPopup("##byte_menu");
  }
  if (ImGui::BeginPopup("##byte_menu")) {
    if (ImGui::MenuItem("Edit byte", "Enter", false, s.editable())) {
      start_edit(m_menu_offset);
    }
    if (ImGui::MenuItem("Copy offset")) {
      char text[24];
      std::snprintf(text, sizeof(text), "%llX",
                    static_cast<unsigned long long>(m_menu_offset));
      ImGui::SetClipboardText(text);
    }
    if (ImGui::MenuItem("Copy value") && m_menu_offset < total) {
      char text[3];
      std::snprintf(text, sizeof(text), "%02X",
                    s.document().at(m_menu_offset));
      ImGui::SetClipboardText(text);
    }
    ImGui::EndPopup();
  }
}

} // namespace ModuleUI
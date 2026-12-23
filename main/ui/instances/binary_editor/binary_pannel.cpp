#include "binary_editor.hpp"
#include "binary_theme.hpp"

namespace ModuleUI {

using namespace BinUI;

BinaryPanelWindow::BinaryPanelWindow(const std::string &parent_name,
                                     const std::string &title,
                                     const std::string &dock,
                                     std::shared_ptr<BinaryEditorState> state)
    : m_state(std::move(state)), parent_name_(parent_name), title_(title) {
  app_window_ = std::make_shared<Cherry::AppWindow>(title, title);
  app_window_->SetDefaultBehavior(DefaultAppWindowBehaviors::DefaultDocking,
                                  dock);
  app_window_->SetInternalPaddingX(6.0f);
  app_window_->SetInternalPaddingY(6.0f);
  app_window_->SetIcon(GetPath("resources/imgs/icons/misc/icon_save.png"));
  app_window_->SetClosable(true);
  app_window_->m_CloseCallback = [this]() { set_visible(false); };
}

void BinaryPanelWindow::set_visible(bool visible) {
  visible_ = visible;
  app_window_->SetVisibility(visible);
}

void BinaryPanelWindow::setup_render_callback() {
  auto self = shared_from_this();
  app_window_->SetRenderCallback([self]() { self->render(); });
}

void BinaryPanelWindow::render() {
  if (!parented_) {
    auto parent = Cherry::GetAppWindowByName(parent_name_);
    if (parent) {
      app_window_->SetParent(parent);
      app_window_->m_WindowRebuilded = false;
      parented_ = true;
    }
  }

  if (!m_state->session) {
    ImGui::TextUnformatted("Unable to open this file.");
    return;
  }

  handle_shortcuts();

  const Palette &p = palette();
  const ImVec2 win_pos = ImGui::GetWindowPos();
  const ImVec2 win_size = ImGui::GetWindowSize();
  ImGui::GetWindowDrawList()->AddRectFilled(
      ImVec2(win_pos.x,
             ImGui::GetCursorScreenPos().y - ImGui::GetStyle().WindowPadding.y),
      ImVec2(win_pos.x + win_size.x, win_pos.y + win_size.y), p.bg);

  const int color_count = push_theme(p);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f);
  CherryStyle::PushFontSize(kUiScale);

  draw();

  CherryStyle::PopFontSize();
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(color_count);
}

void BinaryPanelWindow::handle_shortcuts() {
  if (ImGui::GetIO().WantTextInput ||
      !ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
    return;
  }

  const ImGuiIO &io = ImGui::GetIO();
  if (!io.KeyCtrl) {
    return;
  }

  if (ImGui::IsKeyPressed(ImGuiKey_S, false)) {
    m_state->session->save();
  } else if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
    if (io.KeyShift ? m_state->session->redo() : m_state->session->undo()) {
      m_state->scroll_to_cursor = true;
    }
  } else if (ImGui::IsKeyPressed(ImGuiKey_G, false)) {
    m_state->focus_goto = true;
  } else if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
    if (m_state->session->redo()) {
      m_state->scroll_to_cursor = true;
    }
  }
}

} // namespace ModuleUI
#include "binary_editor.hpp"
#include "binary_theme.hpp"

#include <string>

namespace ModuleUI {

using namespace BinUI;

BinaryEditorAppWindow::BinaryEditorAppWindow(const std::string &path,
                                             const std::string &name) {
  m_AppWindow = std::make_shared<Cherry::AppWindow>(name, name);
  m_AppWindow->SetDockingMode(true);
  m_AppWindow->SetClosable(true);
  m_AppWindow->SetSaveMode(true);
  m_AppWindow->SetInternalPaddingX(0.0f);
  m_AppWindow->SetInternalPaddingY(7.0f);
  m_AppWindow->SetIcon(GetPath("resources/imgs/icons/misc/icon_save.png"));

  this->ctx = vxe::get_current_context();
  m_state = std::make_shared<BinaryEditorState>();
  m_state->session = MisterBin::create_binary_session(path);
}

std::shared_ptr<BinaryEditorAppWindow>
BinaryEditorAppWindow::Create(const std::string &path,
                              const std::string &name) {
  auto instance = std::make_shared<BinaryEditorAppWindow>(path, name);
  instance->setup(name);
  return instance;
}

void BinaryEditorAppWindow::setup(const std::string &name) {
  auto self = shared_from_this();
  m_AppWindow->SetLeftMenubarCallback([self]() {
    if (self->m_state->session) {
      self->render_view_menu();
      self->render_toolbar();
    }
  });
  m_AppWindow->SetLeftBottombarCallback([self]() {
    if (self->m_state->session) {
      self->render_status_bar();
    }
  });
  m_AppWindow->m_CloseCallback = [this]() { close(); };

  m_data_viewer = std::make_shared<DataViewerWindow>(name, m_state);
  m_panels = {std::make_shared<InspectorWindow>(name, m_state),
              std::make_shared<FormatWindow>(name, m_state),
              std::make_shared<DisassemblyWindow>(name, m_state)};

  m_data_viewer->get_app_window()->SetClosable(false);
  m_data_viewer->setup_render_callback();
  Cherry::AddAppWindow(m_data_viewer->get_app_window());

  for (auto &panel : m_panels) {
    panel->setup_render_callback();
    Cherry::AddAppWindow(panel->get_app_window());
  }
}

void BinaryEditorAppWindow::close() {
  Cherry::DeleteAppWindow(m_data_viewer->get_app_window());
  for (auto &panel : m_panels) {
    Cherry::DeleteAppWindow(panel->get_app_window());
  }
  Cherry::DeleteAppWindow(m_AppWindow);
  m_AppWindow->SetVisibility(false);
}

void BinaryEditorAppWindow::render_view_menu() {
  if (ImGui::BeginMenu("View")) {
    for (auto &panel : m_panels) {
      if (ImGui::MenuItem(panel->title().c_str(), nullptr, panel->visible())) {
        panel->set_visible(!panel->visible());
      }
    }
    ImGui::EndMenu();
  }
  toolbar_separator();
}

void BinaryEditorAppWindow::render_toolbar() {
  MisterBin::BinarySession &s = *m_state->session;

  CherryGUI::SetCursorPosX(CherryGUI::GetCursorPosX() + 3.0f);

  ImGui::BeginDisabled(!s.document().is_dirty());
  CherryNextComponent.SetProperty("padding_y", "6.0f");
  CherryNextComponent.SetProperty("padding_x", "10.0f");
  CherryStyle::AddMarginY(1.0f);
  if (CherryKit::ButtonImageText(
          "Save", GetPath("resources/imgs/icons/misc/icon_save.png"))
          .GetDataAs<bool>("isClicked")) {
    s.save();
  }
  CherryStyle::RemoveMarginY(1.0f);
  tip("Ctrl+S");
  ImGui::EndDisabled();

  ImGui::BeginDisabled(!s.can_undo());
  flat_next_button();
  CherryStyle::AddMarginY(1.0f);
  if (CherryKit::ButtonImageText(
          "Undo", GetPath("resources/imgs/icons/misc/icon_undo.png"))
          .GetDataAs<bool>("isClicked")) {
    if (s.undo()) {
      m_state->scroll_to_cursor = true;
    }
  }
  CherryStyle::RemoveMarginY(1.0f);
  tip("Ctrl+Z");
  ImGui::EndDisabled();

  ImGui::BeginDisabled(!s.can_redo());
  flat_next_button();
  CherryStyle::AddMarginY(1.0f);
  if (CherryKit::ButtonImageText(
          "Redo", GetPath("resources/imgs/icons/misc/icon_redo.png"))
          .GetDataAs<bool>("isClicked")) {
    if (s.redo()) {
      m_state->scroll_to_cursor = true;
    }
  }
  CherryStyle::RemoveMarginY(1.0f);
  tip("Ctrl+Y");
  ImGui::EndDisabled();

  toolbar_separator();

  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(9.0f, 4.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

  CherryStyle::AddMarginY(3.0f);

  if (segment("Browse", !s.edit_mode())) {
    s.set_edit_mode(false);
  }

  tip("Browse without changing bytes");

  ImGui::BeginDisabled(s.read_only());
  if (segment("Edit", s.edit_mode(), kOrange, kOnBright)) {
    s.set_edit_mode(true);
  }
  tip(s.read_only() ? "Uncheck Read-only to edit"
                    : "Double-click a byte or press Enter");
  ImGui::EndDisabled();

  bool read_only = s.read_only();
  if (ImGui::Checkbox("Read-only", &read_only)) {
    s.set_read_only(read_only);
  }

  CherryStyle::RemoveMarginY(3.0f);
  toolbar_separator();

  ImGui::SetNextItemWidth(160.0f);
  if (m_state->focus_goto) {
    ImGui::SetKeyboardFocusHere();
    m_state->focus_goto = false;
  }

  CherryStyle::AddMarginY(4.0f);

  if (ImGui::InputTextWithHint("##goto", "Go to hex (Ctrl+G)", m_goto_buf,
                               sizeof(m_goto_buf),
                               ImGuiInputTextFlags_EnterReturnsTrue |
                                   ImGuiInputTextFlags_CharsHexadecimal)) {
    if (s.goto_text(m_goto_buf)) {
      m_state->scroll_to_cursor = true;
    }
  }

  ImGui::SetNextItemWidth(90.0f);
  const std::string cols_label = std::to_string(s.columns()) + " cols";
  if (ImGui::BeginCombo("##cols", cols_label.c_str())) {
    for (size_t option : MisterBin::BinarySession::column_options()) {
      if (ImGui::Selectable(std::to_string(option).c_str(),
                            option == s.columns())) {
        s.set_columns(option);
      }
    }
    ImGui::EndCombo();
  }

  ImGui::SetNextItemWidth(90.0f);
  ImGui::Combo("##theme", &g_theme, "Auto\0Dark\0Light\0");

  CherryStyle::RemoveMarginY(4.0f);
  ImGui::PopStyleVar(2);
}

void BinaryEditorAppWindow::render_status_bar() {
  MisterBin::BinarySession &s = *m_state->session;
  const Palette &p = host_is_dark() ? kDark : kLight;
  const bool dirty = s.document().is_dirty();
  CherryStyle::PushFontSize(kUiScale);
  CherryGUI::SetCursorPosX(CherryGUI::GetCursorPosX() + 6.0f);

  if (s.read_only()) {
    badge("READ-ONLY", kBlue, kOnDark);
  } else if (s.edit_mode()) {
    badge("EDITING", kOrange, kOnBright);
  } else {
    badge("VIEWING", p.raised, p.text);
  }
  badge(dirty ? "UNSAVED" : "SAVED", dirty ? kRed : kGreen,
        dirty ? kOnDark : kOnBright);
  toolbar_separator();

  ImGui::TextUnformatted(s.status_text().c_str());
  toolbar_separator();

  ImGui::TextDisabled("%s", s.detected_format().c_str());

  if (!s.last_error().empty()) {
    toolbar_separator();
    badge(s.last_error().c_str(), kRed, kOnDark);
  }

  CherryStyle::PopFontSize();
}

} // namespace ModuleUI
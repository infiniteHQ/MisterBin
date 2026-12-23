#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <vxcore/include/vortex.h>
#include <vxcore/include/vortex_internals.h>

namespace MisterBin {
class BinarySession;
}

namespace ModuleUI {

struct BinaryEditorState {
  std::shared_ptr<MisterBin::BinarySession> session;
  ImFont *mono_font = nullptr;
  bool scroll_to_cursor = false;
  bool focus_goto = false;
};

class BinaryPanelWindow
    : public std::enable_shared_from_this<BinaryPanelWindow> {
public:
  BinaryPanelWindow(const std::string &parent_name, const std::string &title,
                    const std::string &dock,
                    std::shared_ptr<BinaryEditorState> state);
  virtual ~BinaryPanelWindow() = default;

  std::shared_ptr<Cherry::AppWindow> &get_app_window() { return app_window_; }
  const std::string &title() const { return title_; }
  bool visible() const { return visible_; }
  void set_visible(bool visible);
  void setup_render_callback();

protected:
  virtual void draw() = 0;
  std::shared_ptr<BinaryEditorState> m_state;

private:
  void render();
  void handle_shortcuts();

  std::shared_ptr<Cherry::AppWindow> app_window_;
  std::string parent_name_;
  std::string title_;
  bool parented_ = false;
  bool visible_ = true;
};

class DataViewerWindow : public BinaryPanelWindow {
public:
  DataViewerWindow(const std::string &parent_name,
                   std::shared_ptr<BinaryEditorState> state)
      : BinaryPanelWindow(parent_name, "Data viewer", "center",
                          std::move(state)) {}

protected:
  void draw() override;

private:
  void start_edit(size_t offset);
  void cancel_edit() { m_edit_active = false; }

  bool m_dragging = false;
  bool m_edit_active = false;
  bool m_edit_focus = false;
  size_t m_edit_offset = 0;
  size_t m_menu_offset = 0;
  char m_edit_buf[3] = {0, 0, 0};
};

class InspectorWindow : public BinaryPanelWindow {
public:
  InspectorWindow(const std::string &parent_name,
                  std::shared_ptr<BinaryEditorState> state)
      : BinaryPanelWindow(parent_name, "Inspector", "right", std::move(state)) {
  }

protected:
  void draw() override;
};

class FormatWindow : public BinaryPanelWindow {
public:
  FormatWindow(const std::string &parent_name,
               std::shared_ptr<BinaryEditorState> state)
      : BinaryPanelWindow(parent_name, "Format", "right", std::move(state)) {}

protected:
  void draw() override;
};

class DisassemblyWindow : public BinaryPanelWindow {
public:
  DisassemblyWindow(const std::string &parent_name,
                    std::shared_ptr<BinaryEditorState> state)
      : BinaryPanelWindow(parent_name, "Disassembly", "right",
                          std::move(state)) {}

protected:
  void draw() override;
};

class BinaryEditorAppWindow
    : public std::enable_shared_from_this<BinaryEditorAppWindow> {
public:
  BinaryEditorAppWindow(const std::string &path, const std::string &name);

  std::shared_ptr<Cherry::AppWindow> &GetAppWindow() { return m_AppWindow; }
  static std::shared_ptr<BinaryEditorAppWindow> Create(const std::string &path,
                                                       const std::string &name);
  void SetMonoFont(ImFont *font) { m_state->mono_font = font; }

private:
  void setup(const std::string &name);
  void close();
  void render_view_menu();
  void render_toolbar();
  void render_status_bar();

  std::shared_ptr<VxContext> ctx;
  std::shared_ptr<BinaryEditorState> m_state;
  std::shared_ptr<Cherry::AppWindow> m_AppWindow;
  std::shared_ptr<BinaryPanelWindow> m_data_viewer;
  std::vector<std::shared_ptr<BinaryPanelWindow>> m_panels;
  char m_goto_buf[20] = {0};
};

} // namespace ModuleUI
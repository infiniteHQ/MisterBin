#pragma once

#include <memory>
#include <string>

#include <vxcore/include/vortex.h>
#include <vxcore/include/vortex_internals.h>

#include "../../../src/core/binary_converter.hpp"

#ifndef BINARY_CONVERTER_HPP
#define BINARY_CONVERTER_HPP

namespace ModuleUI {

class BinaryConverterAppWindow
    : public std::enable_shared_from_this<BinaryConverterAppWindow> {
public:
  BinaryConverterAppWindow(const std::string &name);

  std::shared_ptr<Cherry::AppWindow> &GetAppWindow();
  static std::shared_ptr<BinaryConverterAppWindow>
  Create(const std::string &name);
  void SetupRenderCallback();

  void render();
  void left_menubar();
  void left_bottombar();

private:
  static constexpr int kFieldCount = 5; // bin, oct, dec, hex, custom
  static constexpr size_t kBufSize = 160;

  void render_fields();
  void render_bits();
  void render_operations();
  void render_side_panel();
  void render_details_tab();
  void render_history_tab();

  int base_of(int field) const;
  void refresh_all();
  void refresh_one(int field);

  MisterBin::BitConverter m_conv;

  char m_buf[kFieldCount][kBufSize] = {};
  std::string m_field_error[kFieldCount];
  int m_custom_base = 3;
  bool m_group = true;

  char m_operand[20] = {0};
  std::string m_op_error;

  std::shared_ptr<Cherry::AppWindow> m_AppWindow;
};
}; // namespace ModuleUI

#endif // BINARY_CONVERTER_HPP
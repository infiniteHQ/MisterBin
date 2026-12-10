#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace MisterBin {

struct ConvRow {
  std::string name;
  std::string value;
};

enum class ConvOp {
  Not,
  Neg,
  Shl,
  Shr,
  Sar,
  Rol,
  Ror,
  ByteSwap,
  Clear,
  SetAll,
  And,
  Or,
  Xor,
  Add,
  Sub,
};

struct ConvHistoryEntry {
  uint64_t value = 0;
  int width = 32;
};

class BitConverter {
public:
  static constexpr int kMinBase = 2;
  static constexpr int kMaxBase = 36;
  static constexpr size_t kMaxHistory = 32;

  static const std::vector<int> &width_options();

  static bool parse(const std::string &text, int base, int width,
                    uint64_t &out, std::string &error);

  uint64_t value() const { return m_value; }
  int width() const { return m_width; }
  uint64_t mask() const;

  void set_width(int width);
  void set_value(uint64_t value);
  bool set_from_text(const std::string &text, int base,
                     std::string *error = nullptr);

  std::string format(int base, bool group) const;
  int64_t as_signed() const;
  bool bit(int index) const;
  void flip_bit(int index);
  std::vector<ConvRow> details() const;

  void apply(ConvOp op, uint64_t operand = 0);

  const std::vector<ConvHistoryEntry> &history() const { return m_history; }
  void push_history();
  void restore_history(size_t index);
  void clear_history() { m_history.clear(); }

private:
  uint64_t m_value = 0;
  int m_width = 32;
  std::vector<ConvHistoryEntry> m_history;
};

} // namespace MisterBin
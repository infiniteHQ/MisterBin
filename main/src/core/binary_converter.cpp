#include "binary_converter.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace MisterBin {

namespace {

const char *kDigits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

uint64_t mask_for(int width) {
  return width >= 64 ? ~0ull : ((1ull << width) - 1ull);
}

int digit_value(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if (c >= 'a' && c <= 'z') {
    return 10 + (c - 'a');
  }
  return -1;
}

std::string to_base(uint64_t v, int base, size_t min_digits) {
  std::string s;
  if (v == 0) {
    s = "0";
  }
  while (v != 0) {
    s.push_back(kDigits[v % static_cast<uint64_t>(base)]);
    v /= static_cast<uint64_t>(base);
  }
  while (s.size() < min_digits) {
    s.push_back('0');
  }
  std::reverse(s.begin(), s.end());
  return s;
}

std::string group_right(const std::string &s, size_t n, char sep) {
  std::string out;
  size_t count = 0;
  for (size_t i = s.size(); i-- > 0;) {
    if (count != 0 && count % n == 0) {
      out.push_back(sep);
    }
    out.push_back(s[i]);
    ++count;
  }
  std::reverse(out.begin(), out.end());
  return out;
}

} // namespace

const std::vector<int> &BitConverter::width_options() {
  static const std::vector<int> options = {8, 16, 32, 64};
  return options;
}

bool BitConverter::parse(const std::string &text, int base, int width,
                         uint64_t &out, std::string &error) {
  if (base < kMinBase || base > kMaxBase) {
    error = "Unsupported base";
    return false;
  }

  std::string s;
  for (char c : text) {
    if (std::isspace(static_cast<unsigned char>(c)) || c == '_' || c == '\'') {
      continue;
    }
    s.push_back(c);
  }
  if (s.empty()) {
    error = "Empty input";
    return false;
  }

  size_t i = 0;
  bool negative = false;
  if (s[i] == '-' || s[i] == '+') {
    negative = (s[i] == '-');
    ++i;
  }

  if (i + 2 < s.size() && s[i] == '0') {
    const char p = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i + 1])));
    const int prefix_base = p == 'x' ? 16 : p == 'b' ? 2 : p == 'o' ? 8 : 0;
    if (prefix_base == base) {
      i += 2;
    }
  }

  if (i >= s.size()) {
    error = "Missing digits";
    return false;
  }

  uint64_t v = 0;
  const uint64_t b = static_cast<uint64_t>(base);
  for (; i < s.size(); ++i) {
    const int d = digit_value(s[i]);
    if (d < 0 || d >= base) {
      error = std::string("Invalid digit '") + s[i] + "' for base " +
              std::to_string(base);
      return false;
    }
    if (v > (~0ull - static_cast<uint64_t>(d)) / b) {
      error = "Value exceeds 64 bits";
      return false;
    }
    v = v * b + static_cast<uint64_t>(d);
  }

  const uint64_t m = mask_for(width);
  if (negative) {
    const uint64_t limit = 1ull << (width - 1);
    if (v > limit) {
      error = "Out of range for a signed " + std::to_string(width) + "-bit value";
      return false;
    }
    out = (~v + 1ull) & m;
  } else {
    if (v > m) {
      error = "Does not fit in " + std::to_string(width) + " bits";
      return false;
    }
    out = v;
  }
  return true;
}

uint64_t BitConverter::mask() const { return mask_for(m_width); }

void BitConverter::set_width(int width) {
  const auto &opts = width_options();
  if (std::find(opts.begin(), opts.end(), width) == opts.end()) {
    return;
  }
  m_width = width;
  m_value &= mask();
}

void BitConverter::set_value(uint64_t value) { m_value = value & mask(); }

bool BitConverter::set_from_text(const std::string &text, int base,
                                 std::string *error) {
  uint64_t parsed = 0;
  std::string err;
  if (!parse(text, base, m_width, parsed, err)) {
    if (error) {
      *error = err;
    }
    return false;
  }
  m_value = parsed;
  if (error) {
    error->clear();
  }
  return true;
}

std::string BitConverter::format(int base, bool group) const {
  size_t pad = 0;
  switch (base) {
  case 2:
    pad = static_cast<size_t>(m_width);
    break;
  case 8:
    pad = static_cast<size_t>((m_width + 2) / 3);
    break;
  case 16:
    pad = static_cast<size_t>(m_width / 4);
    break;
  default:
    break;
  }

  const std::string s = to_base(m_value, base, pad);
  if (group) {
    if (base == 2) {
      return group_right(s, 4, ' ');
    }
    if (base == 16) {
      return group_right(s, 2, ' ');
    }
    if (base == 10) {
      return group_right(s, 3, '\'');
    }
  }
  return s;
}

int64_t BitConverter::as_signed() const {
  uint64_t v = m_value;
  if (m_width < 64 && (v & (1ull << (m_width - 1)))) {
    v |= ~mask();
  }
  return static_cast<int64_t>(v);
}

bool BitConverter::bit(int index) const {
  return index >= 0 && index < m_width && ((m_value >> index) & 1ull);
}

void BitConverter::flip_bit(int index) {
  if (index < 0 || index >= m_width) {
    return;
  }
  m_value ^= (1ull << index);
}

std::vector<ConvRow> BitConverter::details() const {
  std::vector<ConvRow> rows;
  const uint64_t v = m_value;
  const int w = m_width;
  char buf[96];

  rows.push_back({"Unsigned", std::to_string(v)});
  rows.push_back({"Signed (two's complement)", std::to_string(as_signed())});

  int ones = 0;
  for (int i = 0; i < w; ++i) {
    ones += static_cast<int>((v >> i) & 1ull);
  }
  rows.push_back({"Set bits (popcount)", std::to_string(ones)});

  int lz = 0;
  while (lz < w && !((v >> (w - 1 - lz)) & 1ull)) {
    ++lz;
  }
  rows.push_back({"Leading zeros", std::to_string(lz)});

  int tz = 0;
  while (tz < w && !((v >> tz) & 1ull)) {
    ++tz;
  }
  rows.push_back({"Trailing zeros", std::to_string(tz)});

  const bool pow2 = v != 0 && (v & (v - 1)) == 0;
  rows.push_back({"Power of two", pow2 ? "yes (2^" + std::to_string(tz) + ")" : "no"});

  {
    BitConverter swapped = *this;
    swapped.m_history.clear();
    swapped.apply(ConvOp::ByteSwap);
    rows.push_back({"Byte-swapped (hex)", "0x" + swapped.format(16, false)});
  }

  if (w == 32) {
    const uint32_t u = static_cast<uint32_t>(v);
    float f;
    std::memcpy(&f, &u, sizeof(f));
    std::snprintf(buf, sizeof(buf), "%.9g", static_cast<double>(f));
    rows.push_back({"Float32 (IEEE 754)", buf});
  } else if (w == 64) {
    double d;
    std::memcpy(&d, &v, sizeof(d));
    std::snprintf(buf, sizeof(buf), "%.17g", d);
    rows.push_back({"Float64 (IEEE 754)", buf});
  }

  std::string ascii;
  for (int i = w / 8 - 1; i >= 0; --i) {
    const unsigned c = static_cast<unsigned>((v >> (8 * i)) & 0xFFu);
    ascii.push_back(c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '.');
  }
  rows.push_back({"ASCII (MSB first)", ascii});

  return rows;
}

void BitConverter::apply(ConvOp op, uint64_t operand) {
  push_history();

  const int w = m_width;
  const uint64_t m = mask();
  uint64_t v = m_value;

  switch (op) {
  case ConvOp::Not:
    v = ~v;
    break;
  case ConvOp::Neg:
    v = ~v + 1ull;
    break;
  case ConvOp::Shl:
    v <<= 1;
    break;
  case ConvOp::Shr:
    v >>= 1;
    break;
  case ConvOp::Sar:
    v = static_cast<uint64_t>(as_signed() >> 1);
    break;
  case ConvOp::Rol:
    v = (v << 1) | (v >> (w - 1));
    break;
  case ConvOp::Ror:
    v = (v >> 1) | (v << (w - 1));
    break;
  case ConvOp::ByteSwap: {
    const int n = w / 8;
    uint64_t r = 0;
    for (int i = 0; i < n; ++i) {
      r |= ((v >> (8 * i)) & 0xFFull) << (8 * (n - 1 - i));
    }
    v = r;
    break;
  }
  case ConvOp::Clear:
    v = 0;
    break;
  case ConvOp::SetAll:
    v = m;
    break;
  case ConvOp::And:
    v &= operand;
    break;
  case ConvOp::Or:
    v |= operand;
    break;
  case ConvOp::Xor:
    v ^= operand;
    break;
  case ConvOp::Add:
    v += operand;
    break;
  case ConvOp::Sub:
    v -= operand;
    break;
  }

  m_value = v & m;
}

void BitConverter::push_history() {
  if (!m_history.empty() && m_history.back().value == m_value &&
      m_history.back().width == m_width) {
    return;
  }
  m_history.push_back({m_value, m_width});
  if (m_history.size() > kMaxHistory) {
    m_history.erase(m_history.begin());
  }
}

void BitConverter::restore_history(size_t index) {
  if (index >= m_history.size()) {
    return;
  }
  const ConvHistoryEntry e = m_history[index];
  set_width(e.width);
  m_value = e.value & mask();
}

} // namespace MisterBin
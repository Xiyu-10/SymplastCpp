#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace symplast::base64 {

namespace detail {

inline const char *encodeTable() {
  static const char k[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  return k;
}

inline int decodeChar(unsigned char c) {
  if (c >= 'A' && c <= 'Z')
    return c - 'A';
  if (c >= 'a' && c <= 'z')
    return c - 'a' + 26;
  if (c >= '0' && c <= '9')
    return c - '0' + 52;
  if (c == '+')
    return 62;
  if (c == '/')
    return 63;
  return -1;
}

template <typename CharT>
std::basic_string<CharT> encodeImpl(const uint8_t *data, size_t len) {
  const char *tbl = encodeTable();
  std::basic_string<CharT> out;
  out.reserve(((len + 2) / 3) * 4);

  size_t i = 0;
  for (; i + 3 <= len; i += 3) {
    uint32_t n = (uint32_t(data[i]) << 16) | (uint32_t(data[i + 1]) << 8) |
                 uint32_t(data[i + 2]);
    out.push_back(static_cast<CharT>(tbl[(n >> 18) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[(n >> 12) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[(n >> 6) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[n & 0x3F]));
  }

  const size_t rem = len - i;
  if (rem == 1) {
    uint32_t n = uint32_t(data[i]) << 16;
    out.push_back(static_cast<CharT>(tbl[(n >> 18) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[(n >> 12) & 0x3F]));
    out.push_back(static_cast<CharT>('='));
    out.push_back(static_cast<CharT>('='));
  } else if (rem == 2) {
    uint32_t n = (uint32_t(data[i]) << 16) | (uint32_t(data[i + 1]) << 8);
    out.push_back(static_cast<CharT>(tbl[(n >> 18) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[(n >> 12) & 0x3F]));
    out.push_back(static_cast<CharT>(tbl[(n >> 6) & 0x3F]));
    out.push_back(static_cast<CharT>('='));
  }
  return out;
}

template <typename CharT>
std::vector<uint8_t> decodeImpl(const CharT *s, size_t len, bool &ok) {
  ok = true;
  std::vector<uint8_t> out;
  out.reserve(len * 3 / 4);

  uint32_t buffer = 0;
  int bits = 0;

  using UCharT = typename std::make_unsigned<CharT>::type;

  for (size_t i = 0; i < len; ++i) {
    const CharT ch = s[i];

    if (ch == static_cast<CharT>('='))
      break;

    if (ch == static_cast<CharT>(' ') || ch == static_cast<CharT>('\t') ||
        ch == static_cast<CharT>('\r') || ch == static_cast<CharT>('\n'))
      continue;

    UCharT uc = static_cast<UCharT>(ch);
    int v = (uc < 256) ? decodeChar(static_cast<unsigned char>(uc)) : -1;
    if (v < 0) {
      ok = false;
      return {};
    }

    buffer = (buffer << 6) | static_cast<uint32_t>(v);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out.push_back(static_cast<uint8_t>((buffer >> bits) & 0xFF));
    }
  }
  return out;
}

} // namespace detail

inline std::string encode(const uint8_t *data, size_t len) {
  return detail::encodeImpl<char>(data, len);
}
inline std::string encode(const std::vector<uint8_t> &v) {
  return detail::encodeImpl<char>(v.data(), v.size());
}
inline std::string encode(const std::string &v) { // 便利重载
  return detail::encodeImpl<char>(reinterpret_cast<const uint8_t *>(v.data()),
                                  v.size());
}

inline std::vector<uint8_t> decode(const std::string &s) {
  bool ok = true;
  auto r = detail::decodeImpl<char>(s.data(), s.size(), ok);
  if (!ok)
    throw std::invalid_argument("invalid base64 string");
  return r;
}

inline std::wstring encode_w(const uint8_t *data, size_t len) {
  return detail::encodeImpl<wchar_t>(data, len);
}
inline std::wstring encode_w(const std::vector<uint8_t> &v) {
  return detail::encodeImpl<wchar_t>(v.data(), v.size());
}

inline std::vector<uint8_t> decode_w(const std::wstring &s) {
  bool ok = true;
  auto r = detail::decodeImpl<wchar_t>(s.data(), s.size(), ok);
  if (!ok)
    throw std::invalid_argument("invalid base64 wstring");
  return r;
}

} // namespace symplast::base64
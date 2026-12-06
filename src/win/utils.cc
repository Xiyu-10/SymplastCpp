#include <string>
#include <symplast/utils.hpp>

#ifdef WIN32
std::wstring symplast::utils::utf8ToWide(const std::string &utf8) {
  if (utf8.empty())
    return {};
  int len = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(),
                                nullptr, 0);
  if (len <= 0)
    return {};
  std::wstring result(len, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), result.data(),
                      len);
  return result;
}

std::string symplast::utils::wideToUtf8(const std::wstring &wide) {
  if (wide.empty()) {
    return std::string();
  }

  if (wide.size() > static_cast<std::size_t>(INT_MAX)) {
    throw std::length_error("wideToUtf8: input too long");
  }

  const int wideLen = static_cast<int>(wide.size());

  const int utf8Len =
      ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), wideLen,
                            nullptr, 0, nullptr, nullptr);

  if (utf8Len == 0) {
    throw std::runtime_error("wideToUtf8: invalid UTF-16 input");
  }

  std::string out(static_cast<std::size_t>(utf8Len), '\0');

  const int written =
      ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), wideLen,
                            &out[0], utf8Len, nullptr, nullptr);

  if (written != utf8Len) {
    throw std::runtime_error("wideToUtf8: WideCharToMultiByte failed");
  }

  return out;
}

std::filesystem::path symplast::utils::getExecutablePath() {
  std::vector<wchar_t> buffer(MAX_PATH);
  DWORD len = GetModuleFileNameW(nullptr, buffer.data(), (DWORD)buffer.size());
  while (len == buffer.size()) {
    buffer.resize(buffer.size() * 2);
    len = GetModuleFileNameW(nullptr, buffer.data(), (DWORD)buffer.size());
  }
  if (len == 0)
    return {};
  return std::filesystem::path(std::wstring(buffer.data(), len));
}
#endif
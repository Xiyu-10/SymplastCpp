#pragma once

#include "export.hpp"
#include "symplast/export.hpp"
#include <filesystem>
#include <string>
#include <windows.h>

namespace symplast::utils {
#ifdef _WIN32
SYMPLAST_EXPORT std::wstring utf8ToWide(const std::string &utf8);
SYMPLAST_EXPORT std::string wideToUtf8(const std::wstring &wide);
#endif
std::filesystem::path getExecutablePath();
} // namespace symplast::utils
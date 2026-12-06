#pragma once

#include "export.hpp"
#include <string>
namespace symplast {
class SYMPLAST_EXPORT URL {
public:
  std::string scheme;
  std::string host;
  std::string port;
  std::string path;
  std::string query;
  std::string fragment;
  SYMPLAST_EXPORT std::string toString();
  SYMPLAST_EXPORT URL(std::string);
};
} // namespace symplast
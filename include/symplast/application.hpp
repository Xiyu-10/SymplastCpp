#pragma once

#include "export.hpp"
#include <memory>
#include <optional>
#include <string>
#include <symplast/event.hpp>

namespace symplast {
struct ApplicationOptions {
  std::string name;
  std::string version = "0.0.0";
  std::optional<std::string> icon = std::nullopt;
  bool win32_redirectStdio = true;
  struct {
    bool frameless = false;
  } desktopOptions;
};

struct ApplicationPlatformData;

class SYMPLAST_EXPORT Application {
private:
  std::shared_ptr<ApplicationPlatformData> platformData;
  ApplicationOptions options;

public:
  Event<> ready;
  Event<> quit;
  Event<> beforeQuit;
  SYMPLAST_EXPORT void exit(int code);
  SYMPLAST_EXPORT int exec();
  SYMPLAST_EXPORT void navigate(std::string url);
  static SYMPLAST_EXPORT Application *getInstance();
  SYMPLAST_EXPORT std::shared_ptr<ApplicationPlatformData> getPlatformData();
  SYMPLAST_EXPORT Application(ApplicationOptions options);
  SYMPLAST_EXPORT ~Application();
};

}; // namespace symplast
#include "symplast/symplast.hpp"
#include <iostream>
#include <ostream>

int main(int argc, char **argv) {
  symplast::Application app({.name = "Symplast Example"});
  app.ready.subscribe([&]() {
    std::cout << "Ready!" << std::endl;
    app.navigate(
        "file:///" +
        (symplast::utils::getExecutablePath().parent_path() / "hello.html")
            .string());
  });
  return app.exec();
}
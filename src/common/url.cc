#include <symplast/url.hpp>

namespace symplast {
URL::URL(std::string url) {
  const std::size_t n = url.size();
  std::size_t i = 0;

  if (n > 0 && std::isalpha(static_cast<unsigned char>(url[0]))) {
    std::size_t j = 1;
    while (j < n && (std::isalnum(static_cast<unsigned char>(url[j])) ||
                     url[j] == '+' || url[j] == '-' || url[j] == '.'))
      ++j;
    if (j < n && url[j] == ':') {
      scheme = url.substr(0, j);
      i = j + 1;
    }
  }

  if (i + 1 < n && url[i] == '/' && url[i + 1] == '/') {
    i += 2;
    std::size_t end = url.find_first_of("/?#", i);
    if (end == std::string::npos)
      end = n;

    const std::string authority = url.substr(i, end - i);
    if (!authority.empty() && authority.front() == '[') {
      std::size_t rb = authority.find(']');
      if (rb != std::string::npos) {
        host = authority.substr(0, rb + 1);
        if (rb + 1 < authority.size() && authority[rb + 1] == ':')
          port = authority.substr(rb + 2);
      } else {
        host = authority;
      }
    } else {
      std::size_t colon = authority.rfind(':');
      if (colon == std::string::npos) {
        host = authority;
      } else {
        host = authority.substr(0, colon);
        port = authority.substr(colon + 1);
      }
    }
    i = end;
  }

  const std::size_t qpos = url.find('?', i);
  const std::size_t hpos = url.find('#', i);

  std::size_t path_end = n;
  if (qpos != std::string::npos)
    path_end = std::min(path_end, qpos);
  if (hpos != std::string::npos)
    path_end = std::min(path_end, hpos);
  path = url.substr(i, path_end - i);

  if (qpos != std::string::npos && (hpos == std::string::npos || qpos < hpos)) {
    const std::size_t qend = (hpos == std::string::npos) ? n : hpos;
    query = url.substr(qpos + 1, qend - qpos - 1);
  }
  if (hpos != std::string::npos) {
    fragment = url.substr(hpos + 1);
  }
}

std::string URL::toString() {
  std::string s;
  if (!scheme.empty()) {
    s += scheme;
    s += ':';
  }
  if (!host.empty() || !port.empty()) {
    s += "//";
    s += host;
    if (!port.empty()) {
      s += ':';
      s += port;
    }
  }
  s += path;
  if (!query.empty()) {
    s += '?';
    s += query;
  }
  if (!fragment.empty()) {
    s += '#';
    s += fragment;
  }
  return s;
}
}; // namespace symplast
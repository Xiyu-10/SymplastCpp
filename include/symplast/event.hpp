#pragma once

#include <functional>
#include <unordered_map>


namespace symplast {

template <class... Args> class Event {
  std::unordered_map<int, std::function<void(Args...)>> listeners;
  int id = 0;

public:
  int subscribe(std::function<void(Args...)> f) {
    id++;
    listeners[id] = f;
    return id;
  }
  void unsubscribe(int id) { listeners.erase(id); }
  void emit(Args... args) const {
    for (const auto &pair : listeners) {
      pair.second(args...);
    }
  }
};
}; // namespace symplast
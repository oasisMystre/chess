#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

template <typename T> class Event {
public:
  using Listener = std::function<void(const T &)>;
  using ListenerId = uint64_t;

private:
  struct Entry {
    ListenerId id;
    Listener callback;

    explicit Entry(ListenerId id, Listener callback)
        : id(id), callback(std::move(callback)) {}
  };

  ListenerId nextId = 1;
  std::vector<std::shared_ptr<Entry>> listeners;

public:
  void emit(const T &event) const noexcept;

  void clear() noexcept;
  bool removeListener(ListenerId id);
  [[nodiscard]] ListenerId addListener(Listener listener);

  [[nodiscard]] size_t count() const;
};

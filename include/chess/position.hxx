#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

struct Position {
  int8_t file = 0;
  int8_t rank = 0;

  constexpr Position() noexcept = default;
  constexpr explicit Position(int8_t file, int8_t rank) noexcept
      : file(file), rank(rank) {}

  [[nodiscard]]
  constexpr bool operator==(const Position &) const noexcept = default;

  [[nodiscard]] constexpr bool isValid() const noexcept {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
  }

  [[nodiscard]] std::string toAlgebraic() const {
    if (isValid()) {
      return std::string{static_cast<char>('a' + file),
                         static_cast<char>('1' + rank)};
    }

    throw std::runtime_error("position is invalid expect value range 0..7");
  }

  [[nodiscard]] static constexpr std::optional<Position>
  fromAlgebraic(std::pair<char, char> pair) noexcept {
    char file = pair.first;
    char rank = pair.second;

    if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
      return std::nullopt;

    return Position(static_cast<int8_t>(file - 'a'),
                    static_cast<int8_t>(rank - '1'));
  }
};

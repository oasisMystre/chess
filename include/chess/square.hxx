#pragma once

#include <memory>

#include "chess/position.hxx"
#include "chess/types.hxx"

class Piece;

class Square {
private:
  Position position;
  Color::Value color;
  std::unique_ptr<Piece> piece;

public:
  Square() = default;
  explicit Square(Position position, Color::Value color) noexcept;
  ~Square();

  Square(const Square &) = delete;
  Square &operator=(const Square &) = delete;

  Square(Square &&) noexcept = default;
  Square &operator=(Square &&) noexcept = default;

  [[nodiscard]] Position getPosition() const noexcept { return position; }
  [[nodiscard]] Color::Value getColor() const noexcept { return color; }
  [[nodiscard]] bool isEmpty() const noexcept { return piece == nullptr; }

  [[nodiscard]] Piece *getPiece() noexcept { return piece.get(); }
  [[nodiscard]] const Piece *getPiece() const noexcept { return piece.get(); }

  void setPiece(std::unique_ptr<Piece> piece) noexcept;
  [[nodiscard]] std::unique_ptr<Piece> takePiece() noexcept;

  void clear() noexcept;

  [[nodiscard]] static constexpr Color::Value
  squareColor(Position position) noexcept {
    return ((position.file + position.rank) % 2 == 0) ? Color::Value::Black
                                                      : Color::Value::White;
  }
};

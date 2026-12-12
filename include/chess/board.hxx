#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>

#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/square.hxx"
#include "chess/types.hxx"

struct MoveEntry {
  Move move{};
  std::unique_ptr<Piece> capturedPiece;
  std::optional<Position> capturedSquare;
  std::unique_ptr<Piece> unpromotedPawn;
  std::optional<Position> previousEnPassant;

  uint16_t previousHalfMoveClock = 0;
};

class Board {
public:
private:
  std::array<std::array<Square, 8>, 8> cells{};
  std::optional<Position> enPassantTarget{};

  void initializeSquares();

public:
  explicit Board();
  ~Board() = default;

  Board(const Board &) = delete;
  Board &operator=(const Board &) = delete;

  Board(const Board &&) = delete;
  Board &operator=(const Board &&) = delete;

  void clear();
  void reset();

  void placePiece(Position position, std::unique_ptr<Piece>);
  [[nodiscard]] std::unique_ptr<Piece> removePiece(Position position);

  [[nodiscard]] Square &square(Position position);
  [[nodiscard]] const Square &square(Position position) const;

  [[nodiscard]] Piece *pieceAt(Position position);
  [[nodiscard]] const Piece *pieceAt(Position position) const;

  [[nodiscard]] bool isEmpty(Position position) const noexcept;
  [[nodiscard]] bool hasPieceOfColor(Position position,
                                     Color::Value color) const noexcept;

  [[nodiscard]] std::optional<Position> getEnPassantTarget() const noexcept {
    return enPassantTarget;
  }
  void setEnPassantTarget(std::optional<Position> target) noexcept {
    enPassantTarget = target;
  }

  [[nodiscard]] bool isInCheck(Color::Value color) const;
  [[nodiscard]] bool isSquareAttacked(Position target,
                                      Color::Value color) const;
  [[nodiscard]] std::optional<Position>
  findKing(Color::Value color) const noexcept;

  bool applyMoveUnchecked(const Move &move, MoveEntry &record);
  bool undoMoveUnchecked(MoveEntry &record);

  [[nodiscard]] std::string positionKey(Color::Value color) const;
  [[nodiscard]] bool isInsufficientMaterial() const;
};

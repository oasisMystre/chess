#include <cstdint>
#include <memory>
#include <stdexcept>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/bishop.hxx"
#include "chess/pieces/king.hxx"
#include "chess/pieces/knight.hxx"
#include "chess/pieces/pawn.hxx"
#include "chess/pieces/queen.hxx"
#include "chess/pieces/rook.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

Piece::Piece(Color::Value color, PieceType type) noexcept
    : type(type), color(color) {}

void Piece::collectSlidingMoves(const Board &board, Position from,
                                Color::Value ownColor,
                                std::span<const Direction> directions,
                                std::vector<Move> &moves) {
  for (const Direction &direction : directions) {
    int file = static_cast<int>(from.file) + direction.first;
    int rank = static_cast<int>(from.rank) + direction.second;

    while (file >= 0 && file < 8 && rank >= 0 && rank < 8) {
      Position target(static_cast<int8_t>(file), static_cast<int8_t>(rank));
      const Piece *occupant = board.pieceAt(target);
      if (occupant == nullptr)
        moves.push_back(Move{from, target});
      else {
        if (occupant->getColor() != ownColor)
          moves.push_back(Move{from, target});

        break;
      }

      file += direction.first;
      rank += direction.second;
    }
  }
}

bool Piece::isSlidingAttack(const Board &board, Position from, Position target,
                            std::span<const Direction> directions) {
  for (const Direction &direction : directions) {
    int file = static_cast<int>(from.file) + direction.first;
    int rank = static_cast<int>(from.rank) + direction.second;

    while (file >= 0 && file < 8 && rank >= 0 && rank < 8) {
      Position current(static_cast<int8_t>(file), static_cast<int8_t>(rank));
      if (current == target)
        return true;

      if (!board.isEmpty(current))
        break;

      file += direction.first;
      rank += direction.second;
    }
  }

  return false;
}

std::unique_ptr<Piece> Piece::create(PieceType type, Color::Value color) {
  switch (type) {
  case PieceType::Pawn:
    return std::make_unique<Pawn>(color);
  case PieceType::Knight:
    return std::make_unique<Knight>(color);
  case PieceType::Bishop:
    return std::make_unique<Bishop>(color);
  case PieceType::Rook:
    return std::make_unique<Rook>(color);
  case PieceType::Queen:
    return std::make_unique<Queen>(color);
  case PieceType::King:
    return std::make_unique<King>(color);
  }

  throw std::invalid_argument("Invalid PieceType");
}

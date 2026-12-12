#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/king.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

constexpr std::array<Piece::Direction, 8> kKingOffets = {
    {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};

std::unique_ptr<Piece> King::clone() const {
  return std::make_unique<King>(getColor());
}

std::vector<Move> King::pseudoLegalMoves(const Board &board,
                                         Position from) const {
  std::vector<Move> moves;
  moves.reserve(10);

  for (const Piece::Direction direction : kKingOffets) {
    int8_t file = from.file + direction.first;
    int8_t rank = from.file + direction.second;

    Position target{
        static_cast<uint8_t>(file),
        static_cast<uint8_t>(rank),
    };

    if (not target.isValid())
      continue;

    if (not board.hasPieceOfColor(target, getColor()))
      moves.push_back(Move{from, target});
  }

  const uint8_t homeRank = (getColor() == Color::Value::White ? 0 : 7);
  const Color::Value enemy = Color::opposite(getColor());

  if (not hasMoved() && from.file == 4 && from.rank == homeRank &&
      not board.isSquareAttacked(from, enemy)) {
    const Piece *kingSideRook = board.pieceAt(Position{7, homeRank});

    if (kingSideRook != nullptr && kingSideRook->getType() == PieceType::Rook &&
        kingSideRook->getColor() == getColor() &&
        not kingSideRook->hasMoved() && board.isEmpty(Position{5, homeRank}) &&
        board.isEmpty(Position{6, homeRank}) &&
        not board.isSquareAttacked(Position{5, homeRank}, enemy) &&
        not board.isSquareAttacked(Position{6, homeRank}, getColor())) {
      moves.push_back(Move{from, Position{6, homeRank},
                           MoveFlag::CastleKingSide, std::nullopt});
    }

    const Piece *queenSideRook = board.pieceAt(Position{7, homeRank});
    if (queenSideRook != nullptr &&
        queenSideRook->getType() == PieceType::Rook &&
        queenSideRook->getColor() == getColor() &&
        not queenSideRook->hasMoved() && board.isEmpty(Position{1, homeRank}) &&
        board.isEmpty(Position{2, homeRank}) &&
        board.isEmpty(Position{3, homeRank}) &&
        not board.isSquareAttacked(Position{3, homeRank}, enemy) &&
        not board.isSquareAttacked(Position{2, homeRank}, getColor())) {
      moves.push_back(Move{from, Position{2, homeRank},
                           MoveFlag::CastleQueenside, std::nullopt});
    }
  }

  return moves;
}

bool King::attacksSquare(const Board &, Position from, Position target) const {
  const int dFile = std::abs(target.file - from.file);
  const int dRank = std::abs(target.rank - from.rank);

  return (dFile <= 1 && dRank <= 1) && (dFile != 0 or dRank != 0);
}

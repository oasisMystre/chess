#include <array>
#include <memory>
#include <vector>

#include "chess/piece.hxx"
#include "chess/pieces/bishop.hxx"
#include "chess/types.hxx"

constexpr std::array<Piece::Direction, 4> kDiagonalDirections = {
    {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};

std::unique_ptr<Piece> Bishop::clone() const {
  return std::make_unique<Bishop>(getColor());
}

std::vector<Move> Bishop::pseudoLegalMoves(const Board &board,
                                           Position from) const {
  std::vector<Move> moves;
  moves.reserve(13);

  collectSlidingMoves(board, from, getColor(), kDiagonalDirections, moves);

  return moves;
}

bool Bishop::attacksSquare(const Board &board, Position from,
                           Position target) const {
  return isSlidingAttack(board, from, target, kDiagonalDirections);
}

#include <array>
#include <memory>
#include <vector>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/rook.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

constexpr std::array<Piece::Direction, 4> kOrthogonalDirections = {{
    {1, 0},
    {-1, 0},
    {0, 1},
    {0, -1},
}};

std::unique_ptr<Piece> Rook::clone() const {
  return std::make_unique<Rook>(getColor());
}

std::vector<Move> Rook::pseudoLegalMoves(const Board &board,
                                         Position from) const {
  std::vector<Move> moves;
  moves.reserve(14);
  collectSlidingMoves(board, from, getColor(), kOrthogonalDirections, moves);
  return moves;
}

bool Rook::attacksSquare(const Board &board, Position from,
                         Position target) const {
  return isSlidingAttack(board, from, target, kOrthogonalDirections);
}

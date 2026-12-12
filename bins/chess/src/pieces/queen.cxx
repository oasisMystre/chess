#include <array>
#include <memory>
#include <vector>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/queen.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

constexpr std::array<Piece::Direction, 8> kAllDirections = {{
    {1, 0},
    {-1, 0},
    {0, 1},
    {0, -1},
    {1, 1},
    {1, -1},
    {-1, 1},
    {-1, -1},
}};

std::unique_ptr<Piece> Queen::clone() const {
  return std::make_unique<Queen>(getColor());
}

std::vector<Move> Queen::pseudoLegalMoves(const Board &board,
                                          Position from) const {
  std::vector<Move> moves;
  moves.reserve(27);

  collectSlidingMoves(board, from, getColor(), kAllDirections, moves);

  return moves;
}

bool Queen::attacksSquare(const Board &board, Position from,
                          Position target) const {
  return isSlidingAttack(board, from, target, kAllDirections);
}

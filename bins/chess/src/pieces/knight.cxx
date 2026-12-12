#include <array>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/knight.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

constexpr std::array<Piece::Direction, 8> kKnightOffsets = {{
    {1, 2},
    {2, 1},
    {2, -1},
    {1, -2},
    {-1, -2},
    {-2, -1},
    {-2, 1},
    {-1, 2},
}};

std::unique_ptr<Piece> Knight::clone() const {
  return std::make_unique<Knight>(getColor());
}

std::vector<Move> Knight::pseudoLegalMoves(const Board &board,
                                           Position from) const {
  std::vector<Move> moves;
  moves.reserve(8);

  for (const Piece::Direction direction : kKnightOffsets) {
    Position target{static_cast<int8_t>(from.file + direction.first),
                    static_cast<int8_t>(from.rank + direction.second)};
    if (not board.hasPieceOfColor(target, getColor()))
      moves.push_back(Move{from, target});
  }

  return moves;
}

bool Knight::attacksSquare(const Board &, Position from,
                           Position target) const {
  const int df = std::abs(target.file - from.file);
  const int dr = std::abs(target.rank - from.rank);
  return (df == 1 && dr == 2) or (df == 2 && dr == 1);
}

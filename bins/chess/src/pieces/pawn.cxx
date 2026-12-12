#include <array>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <optional>
#include <vector>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/pieces/pawn.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

constexpr std::array<PieceType, 4> kPromotionChoices = {
    PieceType::Queen,
    PieceType::Rook,
    PieceType::Bishop,
    PieceType::Knight,
};

void addPawnAdvance(Position from, Position to, int8_t promotionRank,
                    std::vector<Move> &moves) {
  if (to.rank == promotionRank) {
    for (PieceType promotion : kPromotionChoices)
      moves.push_back(Move{from, to, MoveFlag::Promotion, promotion});
  } else {
    moves.push_back(Move{from, to, MoveFlag::None, std::nullopt});
  }
}

std::unique_ptr<Piece> Pawn::clone() const {
  return std::make_unique<Pawn>(getColor());
}

std::vector<Move> Pawn::pseudoLegalMoves(const Board &board,
                                         Position from) const {
  std::vector<Move> moves;

  const int8_t forward = (getColor() == Color::Value::White ? 1 : -1);
  const int8_t startRank = (getColor() == Color::Value::White ? 1 : 6);
  const int8_t promotionRank = (getColor() == Color::Value::White ? 7 : 0);

  Position oneStep(from.file, static_cast<int8_t>(from.rank + forward));
  if (oneStep.isValid() && board.isEmpty(oneStep)) {
    addPawnAdvance(from, oneStep, promotionRank, moves);

    if (from.rank == startRank) {
      Position twoStep{from.file, static_cast<int8_t>(from.rank + 2 * forward)};

      if (twoStep.isValid() && board.isEmpty(twoStep))
        moves.push_back(
            Move{from, twoStep, MoveFlag::DoublePawnPush, std::nullopt});
    }
  }

  for (int8_t dFile : {int8_t{-1}, int8_t{1}}) {
    Position diagonal{static_cast<int8_t>(from.file + dFile),
                      static_cast<int8_t>(from.rank + forward)};

    if (not diagonal.isValid())
      continue;

    if (board.hasPieceOfColor(diagonal, Color::opposite(getColor())))
      addPawnAdvance(from, diagonal, promotionRank, moves);
    else if (board.getEnPassantTarget().has_value() &&
             board.getEnPassantTarget().value() == diagonal) {
      Position capturedPosition{diagonal.file, from.rank};
      const Piece *adjacentPiece = board.pieceAt(capturedPosition);
      if (adjacentPiece != nullptr &&
          adjacentPiece->getColor() == Color::opposite(getColor()) &&
          adjacentPiece->getType() == PieceType::Pawn) {
        moves.push_back(
            Move{from, diagonal, MoveFlag::EnPassant, std::nullopt});
      }
    }
  }

  return moves;
}

bool Pawn::attacksSquare(const Board &, Position from, Position target) const {
  const int8_t forward = (getColor() == Color::Value::White ? 1 : -1);
  return (target.rank - from.rank) == forward &&
         std::abs(target.file - from.file) == 1;
}

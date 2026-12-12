#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/square.hxx"
#include "chess/types.hxx"

constexpr std::array<PieceType, 8> kBackRankOrder{
    PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
    PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook};

Board::Board() {
  initializeSquares();
  reset();
}

void Board::initializeSquares() {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      cells[file][rank] = Square(position, Square::squareColor(position));
    }
  }
}

void Board::clear() {
  for (std::array<Square, 8> &columns : cells) {
    for (Square &square : columns)
      square.clear();
  }

  enPassantTarget.reset();
}

void Board::reset() {
  clear();

  for (uint8_t file = 0; file < 8; ++file) {
    placePiece(Position{file, 0},
               Piece::create(kBackRankOrder[file], Color::Value::White));
    placePiece(Position{file, 1},
               Piece::create(PieceType::Pawn, Color::Value::White));

    placePiece(Position{file, 6},
               Piece::create(PieceType::Pawn, Color::Value::Black));
    placePiece(Position{file, 7},
               Piece::create(kBackRankOrder[file], Color::Value::Black));
  }
}

void Board::placePiece(Position position, std::unique_ptr<Piece> piece) {
  square(position).setPiece(std::move(piece));
}

std::unique_ptr<Piece> Board::removePiece(Position position) {
  return square(position).takePiece();
}

Square &Board::square(Position position) {
  if (not position.isValid())
    throw std::out_of_range("Board:square position out of range");

  return cells[position.file][position.rank];
}

const Square &Board::square(Position position) const {
  if (not position.isValid())
    throw std::out_of_range("Board:square position out of range");

  return cells[position.file][position.rank];
}

Piece *Board::pieceAt(Position position) {
  if (not position.isValid())
    return nullptr;

  return cells[position.file][position.rank].getPiece();
}

bool Board::isEmpty(Position position) const noexcept {
  return position.isValid() && pieceAt(position) == nullptr;
}

bool Board::hasPieceOfColor(Position position,
                            Color::Value color) const noexcept {
  const Piece *piece = pieceAt(position);
  return piece != nullptr && piece->getColor() == color;
}

std::optional<Position> Board::findKing(Color::Value color) const noexcept {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      const Piece *piece = pieceAt(position);
      if (piece != nullptr && piece->getType() == PieceType::King)
        return position;
    }
  }

  return std::nullopt;
}

bool Board::isSquareAttacked(Position target, Color::Value color) const {
  for (uint8_t file = 0; file < 8; ++file) {
    for (uint8_t rank = 0; rank < 8; ++rank) {
      Position from{file, rank};
      const Piece *piece = pieceAt(from);
      if (piece != nullptr && piece->getColor() == color) {
        if (piece->attacksSquare(*this, from, target))
          return true;
      }
    }
  }

  return false;
}

bool Board::isInCheck(Color::Value color) const {
  const std::optional<Position> position = findKing(color);
  if (not position.has_value())
    return false;

  return isSquareAttacked(position.value(), color);
}

bool Board::applyMoveUnchecked(const Move &move, MoveEntry &entry) {
  if (not move.from.isValid() or not move.to.isValid())
    return false;

  std::unique_ptr<Piece> moving = removePiece(move.from);

  if (moving == nullptr)
    return false;

  entry = MoveEntry{.move = move, .previousEnPassant = enPassantTarget};

  if (move.flag == MoveFlag::EnPassant) {
    Position capturedPosition{move.to.file, move.from.rank};
    entry.capturedSquare = move.to;
    entry.capturedPiece = removePiece(capturedPosition);
  } else if (not isEmpty(move.to)) {
    entry.capturedSquare = move.to;
    entry.capturedPiece = removePiece(move.to);
  }

  if (move.flag == MoveFlag::DoublePawnPush) {
    enPassantTarget =
        Position{move.from.file,
                 static_cast<uint8_t>((move.from.rank + move.to.rank) / 2)};
  } else
    enPassantTarget.reset();

  if (move.flag == MoveFlag::CastleKingSide) {
    const uint8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{7, rank});
    if (rook != nullptr) {
      rook->recordMove();
      placePiece(Position{5, rank}, std::move(rook));
    }
  } else if (move.flag == MoveFlag::CastleQueenside) {
    const uint8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{7, rank});
    if (rook != nullptr) {
      rook->recordMove();
      placePiece(Position{3, rank}, std::move(rook));
    }
  }

  if (move.flag == MoveFlag::Promotion) {
    const PieceType promotionType = move.promotion.value_or(PieceType::Queen);
    const Color::Value pieceColor = moving->getColor();
    moving->recordMove();
    entry.unpromotedPawn = std::move(moving);

    std::unique_ptr<Piece> promoted = Piece::create(promotionType, pieceColor);
    promoted->recordMove();
    placePiece(move.to, std::move(promoted));
  } else {
    moving->recordMove();
    placePiece(move.to, std::move(moving));
  }

  return true;
};

bool Board::undoMoveUnchecked(MoveEntry &record) { return false; }

std::string Board::positionKey(Color::Value color) const {
  std::string key;
  key.reserve(80);

  for (uint8_t rank = 7; rank >= 0; --rank) {
    uint8_t emptyRun = 0;
    for (uint8_t file = 0; file < 8; ++file) {
      const Piece *piece = pieceAt(Position{file, rank});
      if (piece == nullptr)
        ++emptyRun;
      else {
        if (emptyRun > 0) {
          key.push_back(static_cast<char>('0' + emptyRun));
          emptyRun = 0;
        }

        char letter = piece->algebraicLetter();
        if (piece->getColor() == Color::Value::Black)
          letter = static_cast<char>(letter - 'A' + 'a');

        key.push_back(letter);
      }

      if (emptyRun > 0)
        key.push_back(static_cast<char>('0' + emptyRun));

      if (rank > 0)
        key.push_back('/');
    }
  }

  key.push_back(' ');
  key.push_back(color == Color::Value::White ? 'w' : 'b');
  key.push_back(' ');

  return key;
}

bool Board::isInsufficientMaterial() const { return false; }

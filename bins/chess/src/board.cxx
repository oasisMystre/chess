#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "chess/board.hxx"
#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/square.hxx"
#include "chess/types.hxx"

namespace {
constexpr std::array<PieceType, 8> kBackRankOrder{
    PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
    PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook};
} // namespace

Board::Board() {
  initializeSquares();
  reset();
}

void Board::initializeSquares() {
  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      cells[static_cast<size_t>(file)][static_cast<size_t>(rank)] =
          Square(position, Square::squareColor(position));
    }
  }
}

void Board::clear() {
  for (std::array<Square, 8> &columns : cells) {
    for (Square &sq : columns)
      sq.clear();
  }

  enPassantTarget.reset();
}

void Board::reset() {
  clear();

  for (int8_t file = 0; file < 8; ++file) {
    placePiece(Position{file, 0},
               Piece::create(kBackRankOrder[static_cast<size_t>(file)],
                             Color::Value::White));
    placePiece(Position{file, 1},
               Piece::create(PieceType::Pawn, Color::Value::White));

    placePiece(Position{file, 6},
               Piece::create(PieceType::Pawn, Color::Value::Black));
    placePiece(Position{file, 7},
               Piece::create(kBackRankOrder[static_cast<size_t>(file)],
                             Color::Value::Black));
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
    throw std::out_of_range("Board::square position out of range");

  return cells[static_cast<size_t>(position.file)]
              [static_cast<size_t>(position.rank)];
}

const Square &Board::square(Position position) const {
  if (not position.isValid())
    throw std::out_of_range("Board::square position out of range");

  return cells[static_cast<size_t>(position.file)]
              [static_cast<size_t>(position.rank)];
}

Piece *Board::pieceAt(Position position) {
  if (not position.isValid())
    return nullptr;

  return cells[static_cast<size_t>(position.file)]
              [static_cast<size_t>(position.rank)]
                  .getPiece();
}

const Piece *Board::pieceAt(Position position) const {
  if (not position.isValid())
    return nullptr;

  return cells[static_cast<size_t>(position.file)]
              [static_cast<size_t>(position.rank)]
                  .getPiece();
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
  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      const Piece *piece = pieceAt(position);
      if (piece != nullptr && piece->getColor() == color &&
          piece->getType() == PieceType::King)
        return position;
    }
  }

  return std::nullopt;
}

bool Board::isSquareAttacked(Position target, Color::Value color) const {
  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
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

  return isSquareAttacked(position.value(), Color::opposite(color));
}

bool Board::applyMoveUnchecked(const Move &move, MoveEntry &entry) {
  if (not move.from.isValid() || not move.to.isValid())
    return false;

  std::unique_ptr<Piece> moving = removePiece(move.from);
  if (moving == nullptr)
    return false;

  entry = MoveEntry{};
  entry.move = move;
  entry.previousEnPassant = enPassantTarget;

  if (move.flag == MoveFlag::EnPassant) {
    Position capturedPosition{move.to.file, move.from.rank};
    entry.capturedSquare = capturedPosition;
    entry.capturedPiece = removePiece(capturedPosition);
  } else if (not isEmpty(move.to)) {
    entry.capturedSquare = move.to;
    entry.capturedPiece = removePiece(move.to);
  }

  if (move.flag == MoveFlag::DoublePawnPush) {
    enPassantTarget = Position{
        move.from.file,
        static_cast<int8_t>((move.from.rank + move.to.rank) / 2),
    };
  } else {
    enPassantTarget.reset();
  }

  if (move.flag == MoveFlag::CastleKingSide) {
    const int8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{7, rank});
    if (rook != nullptr) {
      rook->recordMove();
      placePiece(Position{5, rank}, std::move(rook));
    }
  } else if (move.flag == MoveFlag::CastleQueenside) {
    const int8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{0, rank});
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
}

void Board::undoMoveUnchecked(MoveEntry &entry) {
  const Move &move = entry.move;

  if (move.flag == MoveFlag::Promotion) {
    (void)removePiece(move.to);
    if (entry.unpromotedPawn != nullptr) {
      entry.unpromotedPawn->undoMoveRecord();
      placePiece(move.from, std::move(entry.unpromotedPawn));
    }
  } else {
    std::unique_ptr<Piece> moved = removePiece(move.to);
    if (moved != nullptr) {
      moved->undoMoveRecord();
      placePiece(move.from, std::move(moved));
    }
  }

  if (move.flag == MoveFlag::CastleKingSide) {
    const int8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{5, rank});
    if (rook != nullptr) {
      rook->undoMoveRecord();
      placePiece(Position{7, rank}, std::move(rook));
    }
  } else if (move.flag == MoveFlag::CastleQueenside) {
    const int8_t rank = move.from.rank;
    std::unique_ptr<Piece> rook = removePiece(Position{3, rank});
    if (rook != nullptr) {
      rook->undoMoveRecord();
      placePiece(Position{0, rank}, std::move(rook));
    }
  }

  if (entry.capturedPiece != nullptr && entry.capturedSquare.has_value())
    placePiece(entry.capturedSquare.value(), std::move(entry.capturedPiece));

  enPassantTarget = entry.previousEnPassant;
}

std::string Board::positionKey(Color::Value color) const {
  std::string key;
  key.reserve(80);

  for (int8_t rank = 7; rank >= 0; --rank) {
    int emptyRun = 0;
    for (int8_t file = 0; file < 8; ++file) {
      const Piece *piece = pieceAt(Position{file, rank});
      if (piece == nullptr) {
        ++emptyRun;
      } else {
        if (emptyRun > 0) {
          key.push_back(static_cast<char>('0' + emptyRun));
          emptyRun = 0;
        }

        char letter = piece->algebraicLetter();
        if (piece->getColor() == Color::Value::Black)
          letter = static_cast<char>(letter - 'A' + 'a');

        key.push_back(letter);
      }
    }

    if (emptyRun > 0)
      key.push_back(static_cast<char>('0' + emptyRun));

    if (rank > 0)
      key.push_back('/');
  }

  key.push_back(' ');
  key.push_back(color == Color::Value::White ? 'w' : 'b');
  key.push_back(' ');

  std::string castling;
  const Piece *whiteKing = pieceAt(Position{4, 0});
  if (whiteKing && whiteKing->getType() == PieceType::King &&
      whiteKing->getColor() == Color::Value::White &&
      not whiteKing->hasMoved()) {
    const Piece *whiteKingSideRook = pieceAt(Position{7, 0});
    if (whiteKingSideRook && whiteKingSideRook->getType() == PieceType::Rook &&
        whiteKingSideRook->getColor() == Color::Value::White &&
        not whiteKingSideRook->hasMoved()) {
      castling.push_back('K');
    }

    const Piece *whiteQueenSideRook = pieceAt(Position{0, 0});
    if (whiteQueenSideRook &&
        whiteQueenSideRook->getType() == PieceType::Rook &&
        whiteQueenSideRook->getColor() == Color::Value::White &&
        not whiteQueenSideRook->hasMoved()) {
      castling.push_back('Q');
    }
  }

  const Piece *blackKing = pieceAt(Position{4, 7});
  if (blackKing && blackKing->getType() == PieceType::King &&
      blackKing->getColor() == Color::Value::Black &&
      not blackKing->hasMoved()) {
    const Piece *blackKingSideRook = pieceAt(Position{7, 7});
    if (blackKingSideRook && blackKingSideRook->getType() == PieceType::Rook &&
        blackKingSideRook->getColor() == Color::Value::Black &&
        not blackKingSideRook->hasMoved()) {
      castling.push_back('k');
    }

    const Piece *blackQueenSideRook = pieceAt(Position{0, 7});
    if (blackQueenSideRook &&
        blackQueenSideRook->getType() == PieceType::Rook &&
        blackQueenSideRook->getColor() == Color::Value::Black &&
        not blackQueenSideRook->hasMoved()) {
      castling.push_back('q');
    }
  }

  key.append(castling.empty() ? "-" : castling);
  key.push_back(' ');

  if (enPassantTarget.has_value()) {
    const Position enPassantPosition = enPassantTarget.value();
    const int8_t pawnRank = (color == Color::Value::White) ? 4 : 3;
    bool canCapturePiece = false;
    if (enPassantPosition.rank == (color == Color::Value::White ? 5 : 2)) {
      for (int8_t dFile : {int8_t{-1}, int8_t{1}}) {
        Position adjacent{static_cast<int8_t>(enPassantPosition.file + dFile),
                          pawnRank};
        const Piece *piece = pieceAt(adjacent);
        if (piece != nullptr && piece->getColor() == color &&
            piece->getType() == PieceType::Pawn) {
          canCapturePiece = true;
          break;
        }
      }
    }

    key.append(canCapturePiece ? enPassantPosition.toAlgebraic() : "-");
  } else {
    key.push_back('-');
  }

  return key;
}

bool Board::isInsufficientMaterial() const {
  int whiteBishops = 0;
  int blackBishops = 0;
  int whiteKnights = 0;
  int blackKnights = 0;

  std::optional<Color::Value> whiteBishopSquareColor;
  std::optional<Color::Value> blackBishopSquareColor;

  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position position{file, rank};
      const Piece *piece = pieceAt(position);
      if (piece == nullptr || piece->getType() == PieceType::King)
        continue;

      switch (piece->getType()) {
      case PieceType::Pawn:
      case PieceType::Rook:
      case PieceType::Queen:
        return false;
      case PieceType::Knight:
        if (piece->getColor() == Color::Value::White)
          ++whiteKnights;
        else
          ++blackKnights;
        break;
      case PieceType::Bishop:
        if (piece->getColor() == Color::Value::White) {
          ++whiteBishops;
          whiteBishopSquareColor = Square::squareColor(position);
        } else {
          ++blackBishops;
          blackBishopSquareColor = Square::squareColor(position);
        }
        break;
      case PieceType::King:
        break;
      }
    }
  }

  const int whiteMinors = whiteBishops + whiteKnights;
  const int blackMinors = blackBishops + blackKnights;

  if (whiteMinors == 0 && blackMinors == 0)
    return true;

  if ((whiteMinors == 1 && blackMinors == 0) ||
      (blackMinors == 1 && whiteMinors == 0))
    return true;

  if (whiteBishops == 1 && whiteKnights == 0 && blackBishops == 1 &&
      blackKnights == 0 && whiteBishopSquareColor == blackBishopSquareColor)
    return true;

  return false;
}

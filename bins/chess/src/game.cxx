#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "chess/board.hxx"
#include "chess/game.hxx"
#include "chess/piece.hxx"
#include "chess/position.hxx"
#include "chess/types.hxx"

Game::Game() { reset(); }

void Game::reset() noexcept {
  board.reset();
  currentTurn = Color::Value::White;
  status = GameStatus::Value::Playing;

  halfMoveClock = 0;
  fullMoveClock = 1;

  history.clear();
  positionCounts.clear();
  positionCounts[board.positionKey(currentTurn)] = 1;
}

void Game::syncAfterManualSetup(Color::Value turn) noexcept {
  currentTurn = turn;
  halfMoveClock = 0;
  fullMoveClock = 1;

  history.clear();
  positionCounts.clear();
  positionCounts[board.positionKey(currentTurn)] = 1;

  refresh();
}

bool Game::isMoveLegal(const Move &candidate) {
  const Piece *moving = board.pieceAt(candidate.from);

  if (moving == nullptr or moving->getColor() != currentTurn)
    return false;

  MoveEntry entry;
  if (not board.applyMoveUnchecked(candidate, entry))
    return false;

  const bool leavesKingInCheck = board.isInCheck(currentTurn);
  board.undoMoveUnchecked(entry);

  return not leavesKingInCheck;
}

std::vector<Move> Game::legalMovesFrom(Position from) {
  std::vector<Move> legalMoves;

  if (isGameOver())
    return legalMoves;

  const Piece *piece = board.pieceAt(from);

  if (piece == nullptr or piece->getColor() != currentTurn)
    return legalMoves;

  std::vector<Move> pseudo = piece->pseudoLegalMoves(board, from);
  legalMoves.reserve(pseudo.size());

  for (const Move &move : pseudo) {
    if (isMoveLegal(move))
      legalMoves.push_back(move);
  }

  return legalMoves;
}

std::vector<Move> Game::allLegalMoves() {
  std::vector<Move> allMoves;

  if (isGameOver())
    return allMoves;

  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      Position position(file, rank);
      const Piece *piece = board.pieceAt(position);
      if (piece != nullptr && piece->getColor() == currentTurn) {
        std::vector<Move> moves = legalMovesFrom(position);
        allMoves.insert(allMoves.end(), moves.begin(), moves.end());
      }
    }
  }

  return allMoves;
}

bool Game::isPromotionMove(Position from, Position to) {
  const std::vector<Move> moves = legalMovesFrom(from);
  return std::any_of(moves.begin(), moves.end(), [to](const Move &move) {
    return move.to == to && move.flag == MoveFlag::Promotion;
  });
}

bool Game::makeMove(Position from, Position to,
                    std::optional<PieceType> promotion) {
  const std::vector<Move> moves = legalMovesFrom(from);
  for (const Move &move : moves) {
    if (move.to != to)
      continue;

    if (move.flag == MoveFlag::Promotion) {
      const PieceType desired = promotion.value_or(PieceType::Queen);
      if (move.promotion == desired)
        return makeMove(move);
    } else if (not promotion.has_value()) {
      return makeMove(move);
    }
  }

  return false;
}

bool Game::makeMove(const Move &move) {
  if (isGameOver())
    return false;

  const std::vector<Move> moves = legalMovesFrom(move.from);
  if (std::find(moves.begin(), moves.end(), move) == moves.end())
    return false;

  const Piece *movingPiece = board.pieceAt(move.from);
  const bool isPawnMove =
      movingPiece != nullptr && movingPiece->getType() == PieceType::Pawn;

  MoveEntry entry;
  if (not board.applyMoveUnchecked(move, entry))
    return false;

  entry.previousHalfMoveClock = halfMoveClock;
  if (isPawnMove or entry.capturedPiece != nullptr)
    halfMoveClock = 0;
  else
    ++halfMoveClock;

  if (currentTurn == Color::Value::Black)
    ++fullMoveClock;

  history.push_back(std::move(entry));
  currentTurn = Color::opposite(currentTurn);
  ++positionCounts[board.positionKey(currentTurn)];

  refresh();

  return true;
}

bool Game::undoLastMove() {
  if (history.empty())
    return false;

  const std::string key = board.positionKey(currentTurn);
  if (auto iterator = positionCounts.find(key);
      iterator != positionCounts.end()) {
    if (iterator->second <= 1)
      positionCounts.erase(iterator);
    else
      --(iterator->second);
  }

  currentTurn = Color::opposite(currentTurn);
  if (currentTurn == Color::Value::Black && fullMoveClock > 1)
    --fullMoveClock;

  MoveEntry entry = std::move(history.back());
  history.pop_back();

  halfMoveClock = entry.previousHalfMoveClock;
  board.undoMoveUnchecked(entry);

  status = GameStatus::Value::Playing;
  refresh();

  return true;
}

void Game::refresh() {
  const bool inCheck = board.isInCheck(currentTurn);

  status = GameStatus::Value::Playing;
  const bool hasLegalMove = not allLegalMoves().empty();

  if (not hasLegalMove) {
    status =
        inCheck ? GameStatus::Value::Checkmate : GameStatus::Value::Stalemate;
    return;
  }

  if (board.isInsufficientMaterial()) {
    status = GameStatus::Value::DrawInsufficientMaterial;
    return;
  }

  if (halfMoveClock >= 100) {
    status = GameStatus::Value::DrawFiftyMoveRule;
    return;
  }

  const std::string key = board.positionKey(currentTurn);
  if (auto it = positionCounts.find(key);
      it != positionCounts.end() && it->second >= 3) {
    status = GameStatus::Value::DrawThreefoldRepetition;
    return;
  }

  status = inCheck ? GameStatus::Value::Check : GameStatus::Value::Playing;
}

std::optional<Color::Value> Game::winner() const noexcept {
  if (status == GameStatus::Value::Checkmate)
    return Color::opposite(currentTurn);

  return std::nullopt;
}

std::optional<Move> Game::lastMove() const noexcept {
  if (history.empty())
    return std::nullopt;

  return history.back().move;
}

std::vector<PieceType> Game::capturedPieces(Color::Value color) const noexcept {
  std::vector<PieceType> result;
  for (const MoveEntry &entry : history) {
    if (entry.capturedPiece != nullptr &&
        entry.capturedPiece->getColor() == color)
      result.push_back(entry.capturedPiece->getType());
  }

  std::sort(result.begin(), result.end(),
            [](const PieceType &a, const PieceType &b) {
              return static_cast<uint8_t>(a) > static_cast<uint8_t>(b);
            });

  return result;
}

int Game::materialAdvantage(Color::Value perspective) const noexcept {
  int score = 0;

  for (int8_t file = 0; file < 8; ++file) {
    for (int8_t rank = 0; rank < 8; ++rank) {
      const Piece *piece = board.pieceAt(Position(file, rank));
      if (piece == nullptr)
        continue;
      if (piece->getColor() == perspective)
        score += piece->materialValue();
      else
        score -= piece->materialValue();
    }
  }
  return score;
}

std::string Game::statusText() const {
  switch (status) {
  case GameStatus::Value::Playing:
    return std::string(Color::name(currentTurn)) + " to move";
  case GameStatus::Value::Check:
    return std::string(Color::name(currentTurn)) + " is in check!";
  case GameStatus::Value::Checkmate:
    return std::string("Checkmate! ") +
           Color::name(Color::opposite(currentTurn)) + " wins!";
  case GameStatus::Value::Stalemate:
    return "Draw by stalemate";
  case GameStatus::Value::DrawInsufficientMaterial:
    return "Draw by insufficient material";
  case GameStatus::Value::DrawFiftyMoveRule:
    return "Draw by 50-move rule";
  case GameStatus::Value::DrawThreefoldRepetition:
    return "Draw by threefold repetition";
  }
  return "";
}

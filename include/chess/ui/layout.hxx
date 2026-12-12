#pragma once

#include <SDL3/SDL.h>

struct Layout {
  float boardX{0.0f};
  float boardY{0.0f};
  float squareSize{0.0f};
  float boardSize{0.0f};

  SDL_FRect buttonNewGame{};
  SDL_FRect buttonUndo{};
  SDL_FRect buttonFlip{};
};

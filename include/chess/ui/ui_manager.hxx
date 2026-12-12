#pragma once

#include "chess/sdl/manager.hxx"
#include "chess/ui/draw_piece.hxx"
#include "chess/ui/layout.hxx"

class UiManager : public RendererManager {
private:
  DrawPiece drawPiece;

public:
  explicit UiManager(Renderer &renderer);

  [[nodiscard]] bool draw() noexcept override;
  void handle_event(const SDL_Event &event) noexcept override;
};

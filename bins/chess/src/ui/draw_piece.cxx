#include <string>

#include "chess/sdl/renderer.hxx"
#include "chess/sdl/sprite.hxx"
#include "chess/ui/draw_piece.hxx"

DrawPiece::DrawPiece(Renderer &renderer)
    : sprite2d(std::string(RESOURCE_DIR) + "/pieces.png", 320.0f / 6.0f,
               107.0f / 2.0f),
      renderer(renderer) {}

bool DrawPiece::draw() noexcept {
  SDL_FRect rect{100.0f, 100.0f, 56.0f, 56.0f};

  return renderer.get().draw_sprite(sprite2d, 0, &rect);
}

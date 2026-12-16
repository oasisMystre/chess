#include <SDL3/SDL.h>
#include <iostream>

#include "chess/sdl/renderer.hxx"
#include "chess/ui/draw_piece.hxx"
#include "chess/ui/ui_manager.hxx"

UiManager::UiManager(Renderer &renderer) : drawPiece(renderer) {}

bool UiManager::draw() noexcept {
  if (!drawPiece.draw()) {
    std::cerr << "drawing piece failed\n";
    return false;
  }

  return true;
}

void UiManager::handle_event(const SDL_Event &event) noexcept { 
   if(event.type == SDL_EVENT_MOUSE_BUTTON_DOWN){}
}

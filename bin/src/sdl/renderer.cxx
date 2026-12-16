#include <SDL3/SDL.h>
#include <iostream>

#include "chess/sdl/manager.hxx"
#include "chess/sdl/renderer.hxx"
#include "chess/sdl/sprite.hxx"

constexpr int kInitialWindowWidth = 760;
constexpr int kInitialWindowHeight = 560;
constexpr int kMinimumWindowWidth = 760;
constexpr int kMinimumWindowHeight = 560;

const char *CHESS_APP_TITLE = "Chess";

Renderer::~Renderer() {
  if (initialized) {
    renderer.reset();
    window.reset();

    SDL_Quit();
    initialized = false;
    running = false;
  }
}

bool Renderer::init() {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
    return false;
  }

  initialized = true;

  window.reset(SDL_CreateWindow(
      CHESS_APP_TITLE, kInitialWindowWidth, kInitialWindowHeight,
      SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));

  if (window == nullptr) {
    std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
    return false;
  }

  SDL_SetWindowMinimumSize(window.get(), kMinimumWindowWidth,
                           kMinimumWindowHeight);

  renderer.reset(SDL_CreateRenderer(window.get(), nullptr));

  if (renderer == nullptr) {
    std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << '\n';
    return false;
  }

  SDL_SetRenderVSync(renderer.get(), 1);
  SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);

  running = true;

  return true;
}

int Renderer::run(RendererManager &manager) {
  if (!initialized || window == nullptr || renderer == nullptr) {
    return -1;
  }

  SDL_Event event;

  while (running) {
    while (SDL_PollEvent(&event)) {
      handle_event(event);
      manager.handle_event(event);
    }

    render(manager);
  }

  return 0;
}

void Renderer::render(RendererManager &manager) noexcept {
  int windowWidth = kInitialWindowWidth;
  int windowHeight = kInitialWindowHeight;
  int currentRendererOutputWidth = kInitialWindowWidth;
  int currentRendererOutputHeight = kInitialWindowHeight;

  SDL_GetWindowSize(window.get(), &windowWidth, &windowHeight);
  SDL_GetCurrentRenderOutputSize(renderer.get(), &currentRendererOutputWidth,
                                 &currentRendererOutputHeight);

  const float scaleX = (windowWidth > 0)
                           ? static_cast<float>(currentRendererOutputWidth) /
                                 static_cast<float>(windowWidth)
                           : 1.0f;
  const float scaleY = (windowHeight > 0)
                           ? static_cast<float>(currentRendererOutputHeight) /
                                 static_cast<float>(windowHeight)
                           : 1.0f;

  SDL_SetRenderScale(renderer.get(), scaleX, scaleY);
  SDL_SetRenderDrawColor(renderer.get(), 36, 40, 48, 255);
  SDL_RenderClear(renderer.get());

  if (!manager.draw()) {
    std::cerr << "UI rendering failed \n";
  }

  SDL_RenderPresent(renderer.get());
}

bool Renderer::draw_sprite(Sprite2D &sprite2d, uint8_t index,
                           SDL_FRect *destination) noexcept {
  return sprite2d.draw(renderer.get(), index, destination);
}

void Renderer::handle_event(const SDL_Event &event) noexcept {
  switch (event.type) {
  case SDL_EVENT_QUIT:
    running = false;
    break;
  case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    running = false;
    break;
  }
}

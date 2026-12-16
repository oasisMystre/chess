#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <cmath>
#include <cstdint>
#include <iostream>

#include "chess/sdl/sprite.hxx"

Sprite2D::Sprite2D(const std::string &path, float boxWidth, float boxHeight)
    : path(path), boxWidth(boxWidth), boxHeight(boxHeight) {}

Sprite2D::~Sprite2D() {
  if (loaded) {
    spriteTexture.reset();
    spriteSurface.reset();
    cachedRenderer = nullptr;
    loaded = false;
  }
}

bool Sprite2D::init() noexcept {
  if (loaded)
    return true;

  if (boxWidth <= 0.0f || boxHeight <= 0.0f) {
    std::cerr << "Invalid sprite box dimensions\n";
    return false;
  }

  spriteSurface.reset(IMG_Load(path.c_str()));
  if (spriteSurface == nullptr) {
    std::cerr << "IMG_Load failed: " << SDL_GetError() << "\n";
    return false;
  }

  width = spriteSurface->w;
  height = spriteSurface->h;

  loaded = true;

  return true;
}

bool Sprite2D::draw(SDL_Renderer *renderer, uint8_t index,
                    SDL_FRect *destination) noexcept {
  if (!init()) {
    std::cerr << "init failed\n";
    return false;
  }

  if (renderer == nullptr) {
    std::cerr << "renderer is null\n";
    return false;
  }

  if (spriteTexture == nullptr || cachedRenderer != renderer) {
    spriteTexture.reset(
        SDL_CreateTextureFromSurface(renderer, spriteSurface.get()));
    if (spriteTexture == nullptr) {
      std::cerr << "SDL_CreateTextureFromSurface failed: " << SDL_GetError()
                << "\n";
      return false;
    }
    SDL_SetTextureScaleMode(spriteTexture.get(), SDL_SCALEMODE_LINEAR);
    cachedRenderer = renderer;
  }

  const uint16_t columns = static_cast<uint16_t>(
      std::floor((static_cast<float>(width) + 0.5f) / boxWidth));
  if (columns == 0) {
    std::cerr << "Sprite boxWidth exceeds texture width\n";
    return false;
  }

  const uint16_t column = index % columns;
  const uint16_t row = index / columns;

  const float srcX = static_cast<float>(column) * boxWidth;
  const float srcY = static_cast<float>(row) * boxHeight;
  if (srcY + boxHeight > static_cast<float>(height) + 0.5f) {
    std::cerr << "Sprite index " << static_cast<unsigned>(index)
              << " out of bounds\n";
    return false;
  }

  SDL_FRect source = {srcX, srcY, boxWidth, boxHeight};

  return SDL_RenderTexture(renderer, spriteTexture.get(), &source, destination);
}

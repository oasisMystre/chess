#include <iostream>

#include "chess/sdl/renderer.hxx"
#include "chess/ui/ui_manager.hxx"

int main(void) {
  Renderer renderer;
  UiManager manager(renderer);

  if (!renderer.init()) {
    std::cerr << "renderer init failed \n";
    return 1;
  }

  if (renderer.run(manager) == -1) {
    std::cerr << "renderer run failed \n";
    return 1;
  }

  return 0;
}

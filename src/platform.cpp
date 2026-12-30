#include <SDL2/SDL.h>

class Platform {
  public:
    Platform(char const* title, int windowWidth, int windowHeight, int texture, int textureHeight) {
      SDL_Init(SDL_INIT_VIDEO);
    }
};
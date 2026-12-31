#pragma once

#include <SDL.h>

struct AudioState {
  bool isPause = true;
  uint32_t sampleIndex = 0;
};

class Platform {
  public:
    Platform(char const* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight);
    ~Platform();
    
    void UpdateDisplay(void const* buffer, int pitch);

    bool ProcessInput(uint8_t* keys);  

    static void playAudio(bool isPause);

  private:
    SDL_Window* window{};
    SDL_Renderer* renderer{};
    SDL_Texture* texture{};
    uint32_t sampleIndex{};
    inline static SDL_AudioDeviceID audioDev = 0;

    static void audioCallback(void* userdata, Uint8* stream, int len);
};
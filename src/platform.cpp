#include "platform.hpp"
#include <SDL.h>
#include <array>

constexpr std::array<SDL_Scancode, 16> KEYMAP = {
  SDL_SCANCODE_X,  // 0
  SDL_SCANCODE_1,  // 1
  SDL_SCANCODE_2,  // 2
  SDL_SCANCODE_3,  // 3
  SDL_SCANCODE_Q,  // 4
  SDL_SCANCODE_W,  // 5
  SDL_SCANCODE_E,  // 6
  SDL_SCANCODE_A,  // 7
  SDL_SCANCODE_S,  // 8
  SDL_SCANCODE_D,  // 9
  SDL_SCANCODE_Z, // A
  SDL_SCANCODE_C, // B
  SDL_SCANCODE_4, // C
  SDL_SCANCODE_R, // D
  SDL_SCANCODE_F, // E
  SDL_SCANCODE_V  // F
  
};


Platform::Platform(char const* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight) {
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

  window = SDL_CreateWindow(
    title, 0, 0, windowWidth, windowHeight, SDL_WINDOW_SHOWN);

  renderer = SDL_CreateRenderer(
    window, -1, SDL_RENDERER_ACCELERATED);

  texture = SDL_CreateTexture(
    renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, textureWidth, textureHeight);

    SDL_AudioSpec desired{
      .freq = 44100, 
      .format = AUDIO_S16SYS, 
      .channels = 1, 
      .samples = 1024, 
      .callback = &audioCallback, 
      .userdata = this};

    audioDev = SDL_OpenAudioDevice(nullptr, 0, &desired, nullptr, 0);
}

Platform::~Platform() {
  SDL_CloseAudioDevice(audioDev);
  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

void Platform::UpdateDisplay(void const* buffer, int pitch) {
  SDL_UpdateTexture(texture, nullptr, buffer, pitch);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, nullptr, nullptr);
  SDL_RenderPresent(renderer);
}

bool Platform::ProcessInput(uint8_t* keys) {
  bool quit = false;
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT ||
        (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) {
          quit = true;
        }
  }

  const uint8_t* state = SDL_GetKeyboardState(nullptr);
  for (size_t i = 0; i < KEYMAP.size(); ++i) {
    keys[i] = state[KEYMAP[i]]; 
  }

  return quit;
}

void Platform::setAudio(bool isPause) {
  SDL_PauseAudioDevice(audioDev, isPause ? 1 : 0);
}

void Platform::audioCallback(void* userdata, uint8_t* stream, int len) {
  auto* platform = static_cast<Platform*>(userdata);
  auto* buffer = reinterpret_cast<int16_t*>(stream);

  int sampleCount = len / sizeof(int16_t);
  
  const int sampleRate = 44100; // 44.1kHz
  const int toneHz = 440; // A4 note
  const int16_t amplitude = 3000;
  const int period = sampleRate / toneHz;
  const int halfPeriod = period / 2;
  

  for (int i = 0; i < sampleCount; ++i) {
    // Square wave generation
    buffer[i] = ((platform->sampleIndex / halfPeriod) % 2 == 0) ? amplitude : -amplitude;
    
    // Mod internal counter to prevent sound glitch and overflow
    platform->sampleIndex = (platform->sampleIndex + 1) % period;
  }
}
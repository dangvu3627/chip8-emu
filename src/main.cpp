#include "chip8.hpp"
#include "platform.hpp"
#include <chrono>
#include <iostream>
#include <ratio>

int main(int argc, char **argv) {
  if (argc != 4) {
    std::cerr << "Usage " << argv[0] << " <Scale> <Delay> <ROM>\n";
    std::exit(EXIT_FAILURE);
  }

  int videoScale = std::stoi(argv[1]);
  int cycleDelay = std::stoi(argv[2]);
  char const* filename = argv[3];

  const float TIMER_DELAY_MS = 1000.0f / 60.0f; // 60Hz

  // Setup graphic interface
  Platform platform("CHIP-8 Emulator", VIDEO_WIDTH * videoScale, VIDEO_HEIGHT * videoScale, VIDEO_WIDTH, VIDEO_HEIGHT);

  // Setup Chip8
  Chip8 chip8;

  // Setup game file
  chip8.loadROM(filename);
  
  int videoPitch = sizeof(chip8.video[0]) * VIDEO_WIDTH;

  auto lastCycleTime = std::chrono::high_resolution_clock::now();
  auto lastTimerTime = lastCycleTime;
  bool quit = false;
  
  // Emulation loop
  while (!quit) {
    auto currentTime = std::chrono::high_resolution_clock::now();

      float timerDt = std::chrono::duration<float, std::milli>
      (currentTime - lastTimerTime).count();
      if (timerDt > TIMER_DELAY_MS) {
        lastTimerTime = currentTime;
        quit = platform.ProcessInput(chip8.keypad);
        chip8.UpdateTimers();  
        platform.Update(chip8.video, videoPitch);
      }

    float dt = std::chrono::duration<float, std::milli>
    (currentTime - lastCycleTime).count();
		if (dt > cycleDelay)
		{
			lastCycleTime = currentTime;

			chip8.Cycle();
		}
	}

	return 0;
}

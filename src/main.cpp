#include "chip8.hpp"
#include "platform.hpp"
#include <chrono>
#include <functional>
#include <iostream>
#include <ratio>

int main(int argc, char **argv) {
  if (argc != 4) {
    std::cerr << "Usage " << argv[0] << " <Scale> <Delay> <ROM>\n";
    return EXIT_FAILURE;
  }

  int videoScale = std::stoi(argv[1]);
  float cycleDelay = std::stoi(argv[2]);
  char const* filename = argv[3];

  const float TIMER_DELAY_MS = 1000.0f / 60.0f; // 60Hz

  if (cycleDelay > 3 || cycleDelay <= 0) {
    std::cout << "CPU Delay range [0.1, 2.0], emulator will now run at 2.0ms delay\n";
    cycleDelay = 2.0f;
  } // 500Hz fallback

  // Setup graphic interface
  Platform platform("CHIP-8 Emulator", VIDEO_WIDTH * videoScale, VIDEO_HEIGHT * videoScale, VIDEO_WIDTH, VIDEO_HEIGHT);

  // Setup Chip8
  Chip8 chip8;

  // Setup game file
  try {
    chip8.loadROM(filename);
  } catch (const std::runtime_error& e) {
    std::cerr << "Fatal error: " << e.what() <<'\n';
    return EXIT_FAILURE;
  }
  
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
      quit = platform.ProcessInput(chip8.keypad);
      
      // Update internal state
      chip8.setVBlankFalse();
      chip8.updateDelayTimer();
      chip8.updateSound(&platform.playAudio);
      
      platform.UpdateDisplay(chip8.video, videoPitch);

      lastTimerTime = currentTime;
    }

    float cycleDt = std::chrono::duration<float, std::milli>
    (currentTime - lastCycleTime).count();
		if (cycleDt > cycleDelay) {   
			try {
        chip8.Cycle();
      } catch (const std::runtime_error& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return EXIT_FAILURE;
      }
      
      lastCycleTime = currentTime;
		}
	}

	return 0;
}

# Classic CHIP-8 Emulator

A C++ implementation of the 1977 COSMAC VIP CHIP-8.


## Demo
[![Pong and Tetris demo on the emulator](media/chip8-demo.gif)](https://github.com/user-attachments/assets/826cd5ca-3776-42fe-be26-37a43695e5fb)

## Features
Display is in simple black & white, I haven't experimented with other color palette yet.

Keyboard input is configured as:
```bash
1234/
QWER/
ASDF/
ZXCV
```

Some games seem to have different keybinds and won't work with current configuration, I will have a look into it soon.

This implementation had 34 opcodes (omitted 0nnn) and modified to match original CHIP-8 quirks as shown in the test below:
- Reset Register VF        (opcode: 8xy1/8xy2/8xy3)
- Increment index memory  (opcode: Fx55/Fx65)
- Cap display rate at 60Hz (modified game timer)
- Screen clipping          (opcode: Dxyn)
- Shifting                 (opcode: 8xy6/8xyE)
- Jumping                  (opcode: Bnnn/Bxnn)

Audio is implemented with a beep tone A4.

## Test result
This test ensures core logic and specify quirks match Classic Chip-8
(run with a 1.0 ms delay):

![Flags test](media/test-flags.png)
![Quirks test](media/test-quirks.png)

## What I found
I followed [Morlan's guide](#acknowledgements) to implement the core logic. However, for the sake of simplicity of the guide, there were bugs.

I found these with [Timendus's test suite](#acknowledgements) and by reviewing code. I added: 
- Write and read from memory safeguard
- Carry register (VF) overwrite bug fix
- File open safeguard
- Invalid opcode fallback safeguard
- Bitmask keypad input

Overall, my implementation added safer guardrail on top of a well-documented and well-built core implementation.

### Prerequisites
- CMake 3.16+, C++ 20
- [SDL2](https://github.com/libsdl-org/SDL.git) is optional. If it isn't installed, CMake will download it. (first build will take longer)

## Building & Installation
```bash
git clone https://github.com/dangvu3627/chip8-emu.git
cd chip8-emu
cmake -B build
cmake --build build
```

Tested on MacOS and Linux.

## Usage
```bash
./build/chip8 [Scale] [Delay] [ROM]
```
- Scale: Sizing display window. I found 10-20 is a good value.
- Delay: CPU cycle time in ms (how fast your game will run). You can choose any values from 0.1 to 3.
- ROM: Your game file. Some tested games are [here](#tested-games).

Hit Esc to exit the game 

## Tested Games
Games: [kripod/chip8-roms](https://github.com/kripod/chip8-roms/).

I tested with Pong and Tetris.

| Game | Controls |
|---|---|
| Pong | Left paddle: `1` up, `Q` down. Right paddle: `4` up, `R` down |
| Tetris (Fran Dachille, 1991) | `W` left, `E` right, `Q` rotate, `A` drop |

## Acknowledgements
- Tutorials: [Muller's post](https://multigesture.net/articles/how-to-write-an-emulator-chip-8-interpreter/) and [Austin Morlan's blog post](https://austinmorlan.com/posts/chip8_emulator/#how-does-a-cpu-work). Thanks Austin Morlan for a very detailed explanation on low-level programming concepts!
- Test suite: [A comprehensive test suite from Timendus](https://github.com/Timendus/chip8-test-suite).

## License
MIT, see [LICENSE](LICENSE).

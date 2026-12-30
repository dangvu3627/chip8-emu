# Classic CHIP-8 Emulator

An C++ implementation of the 1970 COSMAC VIP CHIP-8.

## Demo
[Demo will be added later]

## Features
This implementation had all 35 opcodes and modified to match original CHIP-8 quirks:
- Reset Register VF        (opcode: 8xy1/8xy2/8xy3)
- Incremennt index memory  (opcode: Fx55/Fx65)
- Cap display rate at 60Hz (modified game timer)
- Screen clipping          (opcode: Dxyn)
- Shifting                 (opcode: 8xy6/8xyE)
- Jumping                  (opcode: Bnnn/Bxnn)

### Prerequisites
- CMake 3.16+, C++ 17
- [SDL2](https://github.com/libsdl-org/SDL.git)

## Usage
```bash
cmake -B build
cmake --build build
./build/chip8 [Scale] [Delay] [ROM]
```
- Scale: Sizing display window. I found 10-20 is a good value.
- Delay: CPU cycle time in ms (how fast your game will run). You can choose any values from 0 to 3.
- ROM: Your game file. Some tested games are included below.

## Acknowledgements
- Tutorials: [this one] (https://multigesture.net/articles/how-to-write-an-emulator-chip-8-interpreter/) and [this one](https://austinmorlan.com/posts/chip8_emulator/#how-does-a-cpu-work). Thanks Austin Morlan for a very detailed explanation on low-level programming concepts!
- Test suite: [A comprehensive suite from Timendus] (https://github.com/Timendus/chip8-test-suite).





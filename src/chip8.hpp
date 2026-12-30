#pragma once

#include <cstdint>
#include <random>


const unsigned int MEM_SZ = 4096U;
const unsigned int REGISTER_COUNT = 16U;
const unsigned int STACK_COUNT = 16U;
const unsigned int KEYPAD_COUNT = 16U;
const unsigned int VIDEO_WIDTH = 64U;
const unsigned int VIDEO_HEIGHT = 32U;


class Chip8 {
  public:
    Chip8();
    void loadROM(char const* filename);
    void Cycle();

    uint8_t keypad[KEYPAD_COUNT] {};
    uint32_t video[VIDEO_WIDTH * VIDEO_HEIGHT];
    
  private:
    uint16_t opcode {}; // 35 16-bit instructions
    uint8_t reg[REGISTER_COUNT] {}; 
    uint8_t mem[MEM_SZ] {}; // 4KiB memory w 8-bit location
    uint16_t index {}; 
    uint16_t pc {}; 
    uint16_t stack[STACK_COUNT] {}; 
    uint8_t sp {}; 
    uint8_t delayTimer {};
    uint8_t soundTimer {};

    std::default_random_engine randGen;
    std::uniform_int_distribution<uint8_t> randByte;

    // opcode
    void OP_00E0(); void OP_00EE(); 
    
    void OP_1nnn(); void OP_2nnn(); void OP_3xkk(); void OP_4xkk(); 
    void OP_5xy0(); void OP_6xkk(); void OP_7xkk(); void OP_9xy0(); 
    void OP_Annn(); void OP_Bnnn(); void OP_Cxkk(); void OP_Dxyn();
    
    void OP_8xy0(); void OP_8xy1(); void OP_8xy2(); void OP_8xy3(); 
    void OP_8xy4(); void OP_8xy5(); void OP_8xy6(); void OP_8xy7(); 
    void OP_8xyE();  
    
    void OP_Ex9E(); void OP_ExA1(); 
    
    void OP_Fx07(); void OP_Fx0A(); void OP_Fx15(); void OP_Fx18(); 
    void OP_Fx1E(); void OP_Fx29(); void OP_Fx33(); void OP_Fx55(); 
    void OP_Fx65(); 
    
    void OP_NULL(); // Fallback that do nothing

    // Fcn ptr sub-table caller
    void Table0();
    void Table8();
    void TableE();
    void TableF();

    using Chip8Func = void (Chip8::*) ();
    Chip8Func table[0xF + 1];
    Chip8Func table0[0xE + 1];
    Chip8Func table8[0xE + 1];
    Chip8Func tableE[0xE + 1];
    Chip8Func tableF[0x65 + 1];

    void Table0() {
      // Basically call the right opcode function
      // (*this) is Chip8
      // *table0[...] is the OP_0.. func
      // rightmost () calls the function
      // E.g: (Chip8.OP_00E0) () -> Function call 
      ( (*this).*(table0[opcode & 0x000Fu]) ) ();
    }

    void Table8 () {
      ( (*this).*(table8[opcode & 0x000Fu]) ) ();
    }

    void TableE () {
      ( (*this).*(tableE[opcode & 0x000Fu]) ) ();
    }

    void TableF () {
      ( (*this).*(tableF[opcode & 0x00FFu]) ) ();
    }

    void OP_NULL() {}

};

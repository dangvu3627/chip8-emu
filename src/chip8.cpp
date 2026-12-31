#include "chip8.hpp"
#include "platform.hpp"
#include <fstream>
#include <chrono>
#include <iostream>
#include <stdexcept>

const unsigned int START_ADDRESS = 0x200u;

const unsigned int MAX_ROM_SZ = MEM_SZ - START_ADDRESS;

const unsigned int FONTSET_START_ADDRESS = 0x50u;
const unsigned int FONTSET_SZ = 16u * 5u;

unsigned char chip8_fontset[FONTSET_SZ] =
{ 
  0xF0, 0x90, 0x90, 0x90, 0xF0,      // 0
  0x20, 0x60, 0x20, 0x20, 0x70,      // 1
  0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
  0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
  0x90, 0x90, 0xF0, 0x10, 0x10, // 4
  0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
  0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
  0xF0, 0x10, 0x20, 0x40, 0x40, // 7
  0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
  0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
  0xF0, 0x90, 0xF0, 0x90, 0x90, // A
  0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
  0xF0, 0x80, 0x80, 0x80, 0xF0, // C
  0xE0, 0x90, 0x90, 0x90, 0xE0, // D
  0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
  0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

Chip8::Chip8() 
      : pc{START_ADDRESS},
        randGen(std::chrono::system_clock::now().time_since_epoch().count()),
        randByte(0, 255U)
        
{
  for (long i = 0; i < FONTSET_SZ; ++i) {
    mem[FONTSET_START_ADDRESS + i] = chip8_fontset[i];
  }

  // Set up distinct opcode
  table[0x0] = &Chip8::Table0;
  table[0x1] = &Chip8::OP_1nnn;
  table[0x2] = &Chip8::OP_2nnn;
  table[0x3] = &Chip8::OP_3xkk;
  table[0x4] = &Chip8::OP_4xkk;
  table[0x5] = &Chip8::OP_5xy0;
  table[0x6] = &Chip8::OP_6xkk;
  table[0x7] = &Chip8::OP_7xkk;
  table[0x8] = &Chip8::Table8;
  table[0x9] = &Chip8::OP_9xy0;
  table[0xA] = &Chip8::OP_Annn;
  table[0xB] = &Chip8::OP_Bnnn;
  table[0xC] = &Chip8::OP_Cxkk;
  table[0xD] = &Chip8::OP_Dxyn;
  table[0xE] = &Chip8::TableE;
  table[0xF] = &Chip8::TableF;

  // Initialize sub-table to fallback
  for (size_t i = 0; i <= SMALL_SUBTABLE_SZ; ++i) {
    table0[i] = &Chip8::OP_NULL;
    table8[i] = &Chip8::OP_NULL;
    tableE[i] = &Chip8::OP_NULL;
  }

  for (size_t i = 0; i <= LARGE_SUBTABLE_SZ; ++i) {
    tableF[i] = &Chip8::OP_NULL;
  }

  // Fill sub-tables with indexable opcode
  table0[0x0] = &Chip8::OP_00E0;
  table0[0xE] = &Chip8::OP_00EE;

  table8[0x0] = &Chip8::OP_8xy0;
  table8[0x1] = &Chip8::OP_8xy1;
  table8[0x2] = &Chip8::OP_8xy2;
  table8[0x3] = &Chip8::OP_8xy3;
  table8[0x4] = &Chip8::OP_8xy4;
  table8[0x5] = &Chip8::OP_8xy5;
  table8[0x6] = &Chip8::OP_8xy6;
  table8[0x7] = &Chip8::OP_8xy7;
  table8[0xE] = &Chip8::OP_8xyE;

  tableE[0x1] = &Chip8::OP_ExA1;
  tableE[0xE] = &Chip8::OP_Ex9E;

  tableF[0x07] = &Chip8::OP_Fx07;
  tableF[0x0A] = &Chip8::OP_Fx0A;
  tableF[0x15] = &Chip8::OP_Fx15;
  tableF[0x18] = &Chip8::OP_Fx18;
  tableF[0x1E] = &Chip8::OP_Fx1E;
  tableF[0x29] = &Chip8::OP_Fx29;
  tableF[0x33] = &Chip8::OP_Fx33;
  tableF[0x55] = &Chip8::OP_Fx55;
  tableF[0x65] = &Chip8::OP_Fx65;
}

void Chip8::loadROM(char const* filename) {
  // Open file a binary stream and move ptr to the end
  std::ifstream file(filename, std::ios::binary | std::ios::ate);

  if (file.is_open()) {
    // Get size and allocate buffer
    std::streampos size = file.tellg();

    if (size > MAX_ROM_SZ) {
      throw std::runtime_error("ROM file too big");
    }

    char* buffer = new char[size];

    // Read from beginning of file
    file.seekg(0, std::ios::beg);
    file.read(buffer,size);
    file.close();

    // Load into Chip8 from start address
    for (long i = 0; i < size; ++i) {
      mem[START_ADDRESS + i] = buffer[i];
    }

    // Free buffer
    delete[] buffer;
  } else {
    throw std::runtime_error("Cannot open ROM");
  }
}

uint8_t Chip8::readMem(uint16_t loc) {
  if (loc >= MEM_SZ) {
    throw std::runtime_error("Read outside allocated memory");
  }

  return mem[loc];
}

void Chip8::writeMem(uint16_t loc, uint8_t content) {
  if (loc >= MEM_SZ) {
    throw std::runtime_error("Write outside allocated memory");
  }

  mem[loc] = content;
}

void Chip8::Table0() {
  // Basically call the right opcode function
  // (*this) is Chip8
  // *table0[...] is the OP_0.. func
  // rightmost () calls the function
  // E.g: (Chip8.OP_00E0) () -> Function call 

  uint8_t index = opcode & 0x000Fu;
  
  if (index > SMALL_SUBTABLE_SZ) {
    OP_NULL();
  }

  ( (*this).*(table0[opcode & 0x000Fu]) ) ();
}

void Chip8::Table8() {
 uint8_t index = opcode & 0x000Fu;
  
  if (index > SMALL_SUBTABLE_SZ) {
    OP_NULL();
  }
  
  ( (*this).*(table8[opcode & 0x000Fu]) ) ();
}

void Chip8::TableE() {
   uint8_t index = opcode & 0x000Fu;
  
  if (index > SMALL_SUBTABLE_SZ) {
    OP_NULL();
  }
  
  ( (*this).*(tableE[opcode & 0x000Fu]) ) ();
}

void Chip8::TableF () {
  uint8_t index = opcode & 0x00FFu;

  if (index > LARGE_SUBTABLE_SZ) {
    OP_NULL();
  }
  
  ( (*this).*(tableF[opcode & 0x00FFu]) ) (); 
}

void Chip8::OP_NULL() {
  throw std::runtime_error("ROM opcode does not exist");
}

// CLS
void Chip8::OP_00E0() {
  memset(video, 0, sizeof(video));
}

// RET
void Chip8::OP_00EE() {
  --sp;

  if (16 <= sp) { 
    throw std::runtime_error("Invalid ROM instruction");
  }

  pc = stack[sp];
}

// JP addr
void Chip8::OP_1nnn() {
  uint16_t addr = opcode & 0x0FFFu; 

  pc = addr;
}

// CALL addr
void Chip8::OP_2nnn() {
   if (16 <= sp) { 
    throw std::runtime_error("Invalid ROM instruction");
  }

  uint16_t addr = opcode & 0x0FFFu;

  stack[sp] = pc;
  ++sp;
  pc = addr;
}

// Skip next instruction if Vx = kk
void Chip8::OP_3xkk() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;

  if (reg[Vx] == byte) {
    pc += 2;
  }
}

// Skip next instruction if Vx != kk
void Chip8::OP_4xkk() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x00FFu;
  
  if (reg[Vx] != byte) {
    pc += 2;
  }
}

// Skip next instruction if Vx = Vy
void Chip8::OP_5xy0() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  if (reg[Vx] == reg[Vy]) {
    pc += 2;
  }
}

// Set Vx = kk
void Chip8::OP_6xkk() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x0FFu;

  reg[Vx] = byte;
}

// Set Vx += kk
void Chip8::OP_7xkk() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t byte = opcode & 0x0FFu;

  reg[Vx] += byte;
}

// Set Vx = Vy
void Chip8::OP_8xy0() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] = reg[Vy];
}

// Set Vx = Vx OR Vy
void Chip8::OP_8xy1() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] |= reg[Vy];

  reg[0xF] = 0;
}

// Set Vx = Vx AND Vy
void Chip8::OP_8xy2() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] &= reg[Vy];

  reg[0xF] = 0;
}

// Set Vx = Vx XOR Vy
void Chip8::OP_8xy3() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] ^= reg[Vy];

  reg[0xF] = 0;
}

// Set Vx = Vx + Vy, sef VF = carry
// Only the lowest 8 bits are kept 
void Chip8::OP_8xy4() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint16_t sum = reg[Vx] + reg[Vy];

  reg[Vx] = sum & 0xFFu;

  // Assign VF last to avoid overwrite
  reg[0xF] = (sum > 255U) ? 1 : 0;
}

// Set Vx = Vx - Vy, set VF = NOT borrow
void Chip8::OP_8xy5() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t notBorrow = (reg[Vx] >= reg[Vy]) ? 1 : 0;

  reg[Vx] -= reg[Vy]; // underflow if Vx < Vy

  // Assign VF last to avoid overwrite
  reg[0xF] = notBorrow;
}

// Set Vx = Vy SHR 1, VF = LSB of Vy
void Chip8::OP_8xy6() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t LSB = (reg[Vy] & 0x01u); // Take LSB

  reg[Vx] = reg[Vy] >> 1u;

  reg[0xF] = LSB;
}

// Set Vx = Vy - Vx, VF = NOT borrow
void Chip8::OP_8xy7() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t notBorrow = (reg[Vy] >= reg[Vx]) ? 1 : 0;

  reg[Vx] = reg[Vy] - reg[Vx]; 

  // Assign VF last to avoid overwrite
  reg[0xF] = notBorrow;
}

// Set Vx = Vy SHL 1, VF = MSB of Vy
void Chip8::OP_8xyE() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint8_t MSB = (reg[Vy] & 0x80) >> 7u; // Take MSB

  reg[Vx] = reg[Vy] << 1u;

  reg[0xF] = MSB;
}

// Skip next instruction if Vx != Vy
void Chip8::OP_9xy0() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  if (reg[Vx] != reg[Vy]) {
    pc += 2;
  }
}

// Set I = nnn
void Chip8::OP_Annn() {
  uint16_t addr = opcode & 0x0FFFu;

  index = addr;
}

// JMP to location nnn + V0
void Chip8::OP_Bnnn() {
  uint16_t addr = opcode & 0x0FFFu;

  pc = reg[0x0] + addr;
}

// Set Vx = randByte AND kk
void Chip8::OP_Cxkk() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint16_t byte = opcode & 0x0FFu;

  reg[Vx] = randByte(randGen) & byte;
}

// Display n-byte sprite starting at mem location I
// at (Vx, Vy), VF = collision
void Chip8::OP_Dxyn() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;
  uint8_t height = opcode & 0x000Fu;

  // Wrap if going overbound
  uint8_t xPos = reg[Vx] % VIDEO_WIDTH;
  uint8_t yPos = reg[Vy] % VIDEO_HEIGHT;

  // No collision initially
  reg[0xF] = 0;

  for (unsigned int row = 0; row < height; ++row) {
    if (yPos + row >= VIDEO_HEIGHT) break;

    uint8_t spriteByte = readMem(index + row);

    for (unsigned int col = 0; col < 8; ++col) {
      if (xPos + col >= VIDEO_WIDTH) break;

      uint8_t spritePixel = spriteByte & (0x80 >> col); // Extract each bit
      uint32_t* screenPixel = &video[(yPos + row) * VIDEO_WIDTH + (xPos + col)];

      // Sprite pixel is on
      if (spritePixel) {
        // Screen pixel on -> Collision
        if (*screenPixel == 0xFFFFFFFF) {
          reg[0xF] = 1;
        }

        // Essentially XOR sprite pixel
        *screenPixel ^= 0xFFFFFFFF;
        waitForVblank = true;
      }
    }
  }
}

// Skip next instruction if key w value of Vx is pressed
void Chip8::OP_Ex9E() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  // Only look at the 4 low bit
  uint8_t key = reg[Vx] & 0x0Fu;

  if (keypad[key]) {
    pc += 2;
  }
}

// Skip next instruction if key w value of Vx is not pressed
void Chip8::OP_ExA1() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  uint8_t key = reg[Vx] & 0x0Fu;

  if (!keypad[key]) {
    pc += 2;
  }
}

// Set Vx = delay timer value
void Chip8::OP_Fx07() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  reg[Vx] = delayTimer;
}

// Wait for key press & release, store value of key in Vx
void Chip8::OP_Fx0A() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  if (keyWait != 0xFFu) {
    if (!keypad[keyWait]) {
      reg[Vx] = keyWait;
      keyWait = 0xFFu;
      return;
    }

    // Pressed & not release
    pc -= 2;
    return;
  }

  for (uint8_t i = 0; i < 16; ++i) {
    if (keypad[i]) {
      // Track pressed key
      keyWait = i;
      break;
    }
  }

  // Halt instruction until pressed & released
  pc -= 2; 
}

// Set delay timer = Vx
void Chip8::OP_Fx15() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  delayTimer = reg[Vx];
}

// Set sound timer = Vx
void Chip8::OP_Fx18() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  soundTimer = reg[Vx];
}

// Set I = I + Vx
void Chip8::OP_Fx1E() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  index += reg[Vx];
}

// Set I = location of sprite for digit Vx
void Chip8::OP_Fx29() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t digit = reg[Vx];
  
  // Multiply by 5 because each sprite is 5 byte
  index = FONTSET_START_ADDRESS + (5 * digit);
}

// Store BCD (binary-coded decimal)  of Vx in memory at I, I+1, I+2
void Chip8::OP_Fx33() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t value = reg[Vx];

  for (int i = 2; i >= 0; --i) {
    writeMem(index + i, value % 10);    
    value /= 10;
  }
}

// Store V0 -> Vx in mem start at location I (inclusive)
// increment I afterward
void Chip8::OP_Fx55() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (int i = 0; i <= Vx; ++i) {
    writeMem(index + i, reg[i]);
  }

  index += Vx + 1;
}

// Read V0 -> Vx from mem start at location I (inclusive)
// increment I afterward
void Chip8::OP_Fx65() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (int i = 0; i <= Vx; ++i) {
    reg[i] = readMem(index + i);
  }

  index += Vx + 1;
}

void Chip8::Cycle() {
  if (waitForVblank) return;
  
  // Fetch
  opcode = (readMem(pc) << 8u) | readMem(pc + 1);

  // Increment pc by 2 (move to next instruction)
  pc += 2;

  // Decode & Execute
  ( (*this).*(table[(opcode & 0xF000u) >> 12u]) ) ();
}

void Chip8::updateSound(void (*playAudio)(bool)) {
  if (soundTimer > 0) {
    playAudio(true);
    --soundTimer;    
  } else {
    playAudio(false);
  }
}

void Chip8::updateDelayTimer() {
  if (delayTimer > 0) {
    --delayTimer;
  }
}

void Chip8::setVBlankFalse() {
  waitForVblank = false;
}
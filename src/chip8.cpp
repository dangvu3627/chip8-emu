#include <cstdint>
#include <fstream>
#include <chrono>
#include <random>

const unsigned int START_ADDRESS = 0x200u;

const unsigned int VIDEO_WIDTH = 64U;
const unsigned int VIDEO_HEIGHT = 32U;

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

class Chip8 {
public:
    uint16_t opcode {}; // 35 16-bit instructions
    uint8_t reg[16] {}; 
    uint8_t mem[4096] {}; // 4KiB memory w 8-bit location
    uint16_t index {}; 
    uint16_t pc {}; 
    uint16_t stack[16] {}; 
    uint8_t sp {}; 
    uint8_t delayTimer {};
    uint8_t soundTimer {};
    uint8_t keypad[16] {};
    uint32_t video[VIDEO_WIDTH * VIDEO_HEIGHT];

    std::default_random_engine randGen;
    std::uniform_int_distribution<uint8_t> randByte;

    Chip8();
    void loadROM(char const* filename);

    // opcode
    void OP_00E0(); void OP_00EE(); void OP_1nnn(); void OP_2nnn();
    void OP_3xkk(); void OP_4xkk(); void OP_5xy0(); void OP_6xkk();
    void OP_7xkk(); void OP_8xy0(); void OP_8xy1(); void OP_8xy2(); 
    void OP_8xy3(); void OP_8xy4(); void OP_8xy5(); void OP_8xy6();
    void OP_8xy7(); void OP_8xyE(); void OP_9xy0(); void OP_Annn();
    void OP_Bnnn(); void OP_Cxkk(); void OP_Dxyn(); void OP_Ex9E();
    void OP_ExA1(); void OP_Fx07(); void OP_Fx0A(); void OP_Fx15();
    void OP_Fx18(); void OP_Fx1E(); void OP_Fx29(); void OP_Fx33();
    void OP_Fx55(); void OP_Fx65();

    //using Chip8Func = void (Chip8::*) ();
    typedef void (Chip8::*Chip8Func)();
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

Chip8::Chip8() 
      : randGen(std::chrono::system_clock::now().time_since_epoch().count()),
        randByte(0, 255U),
        pc{START_ADDRESS}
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
  for (size_t i = 0; i <= 0xE; ++i) {
    table0[i] = &Chip8::OP_NULL;
    table8[i] = &Chip8::OP_NULL;
    tableE[i] = &Chip8::OP_NULL;
  }

  for (size_t i = 0; i <= 0x65; ++i) {
    tableF[i] = &Chip8::OP_NULL;
  }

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
  }
}

// CLS
void Chip8::OP_00E0() {
  memset(video, 0, sizeof(video));
}

// RET
void Chip8::OP_00EE() {
  --sp;
  pc = stack[sp];
}

// JP addr
void Chip8::OP_1nnn() {
  uint16_t addr = opcode & 0x0FFFu; 

  pc = addr;
}

// CALL addr
void Chip8::OP_2nnn() {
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
}

// Set Vx = Vx AND Vy
void Chip8::OP_8xy2() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] &= reg[Vy];
}

// Set Vx = Vx XOR Vy
void Chip8::OP_8xy2() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[Vx] ^= reg[Vy];
}

// Set Vx = Vx + Vy, sef VF = carry
// Only the lowest 8 bits are kept 
void Chip8::OP_8xy4() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  uint16_t sum = reg[Vx] + reg[Vy];

  reg[0xF] = (sum > 255U) ? 1 : 0;

  reg[Vx] = sum & 0xFFu;
}

// Set Vx = Vx - Vy, set VF = NOT borrow
void Chip8::OP_8xy5() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[0xF] = (reg[Vx] > reg[Vy]) ? 1 : 0;

  reg[Vx] -= reg[Vy]; // underflow if Vx < Vy
}

// Set Vx = Vx SHR 1
void Chip8::OP_8xy6() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  reg[0xF] = (reg[Vx] & 0x01u); // Take LSB

  reg[Vx] >>= 1;
}

// Set Vx = Vy - Vx, VF = NOT borrow
void Chip8::OP_8xy7() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  reg[0xF] = (reg[Vy] > reg[Vx]) ? 1 : 0;

  reg[Vx] = reg[Vy] - reg[Vx]; 
}

// Set Vx = Vx SHL 1
void Chip8::OP_8xyE() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  reg[0xF] = (reg[Vx] & 0x80) >> 7u; // Take MSB

  reg[Vx] <<= 1;
}

// Skip next instruction if Vx != Vy
void Chip8::OP_9xy0() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;
  uint8_t Vy = (opcode & 0x00F0u) >> 4u;

  if (Vx != Vy) {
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

  for (int row = 0; row < height; ++row) {
    uint8_t spriteByte = mem[index + row];

    for (int col = 0; col < 8; ++col) {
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
      }
    }
  }
}

// Skip next instruction if key w value of Vx is pressed
void Chip8::OP_Ex9E() {
  uint8_t Vx = (opcode & 0x0F00) >> 8u;

  uint8_t key = reg[Vx];

  if (keypad[key]) {
    pc += 2;
  }
}

// Skip next instruction if key w value of Vx is not pressed
void Chip8::OP_ExA1() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  uint8_t key = reg[Vx];

  if (!keypad[key]) {
    pc += 2;
  }
}

// Set Vx = delay timer value
void Chip8::OP_Fx07() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  reg[Vx] = delayTimer;
}

// Wait for key press, store value of key in Vx
void Chip8::OP_Fx0A() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  bool keyPressed = false;

  for (uint8_t i = 0; i < 16; ++i) {
    if (keypad[i]) {
      reg[Vx] = i;
      keyPressed = true;
      break;
    }
  }

  // Repeat this instruction if key not pressed
  // to avoid freeze in emulator cycle
  if (!keyPressed) {
    pc -= 2;
  }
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
    mem[index + i] = value % 10;
    value /= 10;
  }
}

// Store V0 -> Vx in mem start at location I (inclusive)
void Chip8::OP_Fx55() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (int i = 0; i <= Vx; ++i) {
    mem[index + i] = reg[i];
  }
}

// Read V0 -> Vx from mem start at location I (inclusive)
void Chip8::OP_Fx65() {
  uint8_t Vx = (opcode & 0x0F00u) >> 8u;

  for (int i = 0; i <= Vx; ++i) {
    reg[i] = mem[index + i];
  }
}

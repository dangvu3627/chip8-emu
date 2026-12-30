

// unsigned short opcode;
// unsigned char memory[4096];
// unsigned char V[16];
// unsigned short I;
// unsigned short pc;

chip8 myChip8;

int main(int argc, char **argv) {
  // Set up render sys and register input callback

  setupGraphics();
  setupInput();

  // Initialize Chip8 sys and load game in memory
  myChip8.initialize();
  myChip8.loadgame("pong");

  // Emulation loop
  for (;;) {
    // Emulate 1 cycle
    myChip8.emulateCycle();

    // If the draw flag is set, update the screen
    if ( myChip8.drawFlag ) {
      drawGraphics();
    }

    myChip8.setKeys();
  }

  return 0;
}



